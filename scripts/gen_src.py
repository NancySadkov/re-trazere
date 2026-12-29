#!/usr/bin/env python3
"""Creates the C headers and data files of a program from the Ghidra maps (one-time step; src/ is the source of truth afterwards).
usage: gen_src.py KEY outdir     writes types.h consts.h globals.h protos.h handlers.h data*.c abi.json
Corrections, all optional, in scripts/: segs_KEY.txt (segments; "104a:code" is code, "107f:46" has a size), abi_KEY.txt (prototypes),
extra_KEY.names (names like ghidra/maps/*.names; "x address" drops a name. LEGGO: the maps win, other programs: this file wins)."""
import re, glob, os, sys, json
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); M = ROOT + '/ghidra/maps/'
KEY, OUT = sys.argv[1], sys.argv[2]; LEGGO = KEY == 'LEGGO'; HEADER = 'leg.h' if LEGGO else 'program.h'; os.makedirs(OUT, exist_ok=True)
BASE = {'b':'byte','byte':'byte','sb':'sbyte','sbyte':'sbyte','w':'word','word':'word','uint':'word','ushort':'word','sw':'int16','int':'int16','short':'int16','d':'dword','ulong':'dword','long':'int32','c':'char','char':'char','bool':'bool8','void':'void','cp':'handler','code':'handler','fp':'void far *','s':'char'}
SIZE = {'byte':1,'sbyte':1,'char':1,'bool8':1,'word':2,'int16':2,'dword':4,'int32':4,'handler':2,'void far *':4,'void':1}
prog = [l.split() for l in open(M+'programs.txt') if l.strip() and l[0] != '#' and l.split()[1] == KEY][0]
CS, DS = int(prog[2],16), int(prog[4],16)
num = lambda v: int(v,16) if v.lower().startswith('0x') else int(v)
def rd(f): return [l.rstrip('\r\n') for l in open(f, encoding='utf-8') if l.strip() and l[0] != '#']
def short(n): return n if len(n) < 32 else n.replace('compute_','calc_').replace('no_leading_zero','no_zero').replace('_animation_background','_background')
# ---------------------------------------------------------------- types
T = {}; loose = {}; enum_of = {}
for f in sorted(glob.glob(M+'types/COMMON*.types')) + sorted(glob.glob(M+f'types/{KEY}*.types')):
    cur = None
    for l in rd(f):
        t = l.split('\t')
        if t[0] == 'enum': cur = {}; T[t[1]] = ('enum', int(t[2]), cur, t[4] if len(t) > 4 else '')
        elif t[0] == 'c': (cur if cur is not None else loose)[t[1]] = (num(t[2]), t[3] if len(t) > 3 else '')
        elif t[0] == 't': T[t[1]] = ('t', 0, t[2], t[3] if len(t) > 3 else '')
        elif t[0] == 's': b = t[4] if len(t) > 4 else t[3]; T[t[2]] = ('s', num(t[1]), b.split('|')[1:], b.split('|')[0].strip())
        elif t[0] == 'u': T[t[1]] = ('u', 0, t[3].split('|'), '')
def split(t):
    """-> base, pointer ('', 'near', 'far'), dims"""
    t = t.replace('~',' ').strip(); m = re.match(r'(.*?)((?:\[\w*\])*)$', t); b, arr = m[1].strip(), [num(x) if x else 0 for x in re.findall(r'\[(\w*)\]', m[2])]
    p = 0
    while b.endswith('*'): b = b[:-1].strip(); p += 1
    far = b.endswith(' far'); b = b[:-4].strip() if far else b
    b = BASE.get(b, b)
    return b, p, far, arr
def tsize(t):
    b, p, far, arr = split(t)
    n = (4 if far else 2) if p else bsize(b)
    for x in arr: n *= x
    return n
def bsize(b):
    if b in SIZE: return SIZE[b]
    k, s, body, c = T[b]
    if k == 'enum': return s
    if k == 't': return tsize(body)
    if k == 's': return s
    return max(tsize(m.split()[0]) for m in body)
def decl(t, n, far=None):
    b, p, f, arr = split(t); f = far if far is not None else f
    return f"{b} {'far ' if f and p else ''}{'*'*p}{n}{''.join('[%s]' % ((hex(x) if x > 32767 else x) or '') for x in arr)}"
def fields(n):
    """list of (offset, type, name, comment) without gaps"""
    k, s, body, c = T[n]; r = []
    for m in body:
        q = m.split(None, 3 if k == 's' else 2)
        if k == 's': r.append((int(q[0].lstrip('+'),16), q[1], q[2], q[3] if len(q) > 3 else ''))
        else: r.append((0, q[0], q[1], q[2] if len(q) > 2 else ''))
    return r
def full(n):
    """fields with gaps filled"""
    r = []; pos = 0
    for o, t, m, c in fields(n):
        if o > pos: r.append((pos, f'b[{o-pos}]', f'gap_{pos:02x}', ''))
        r.append((o, t, m, c)); pos = o + tsize(t)
    if pos < T[n][1]: r.append((pos, f'b[{T[n][1]-pos}]', f'gap_{pos:02x}', ''))
    return r
cm = lambda c: f'  /* {c} */' if c else ''
clean = lambda c: c.replace('*/', '* /').strip()
val = lambda v: hex(v) if v > 9 else str(v)
def write(name, lines): open(f'{OUT}/{name}', 'w', encoding='cp437', errors='replace', newline='\n').write('\n'.join(lines) + '\n')
def guard(n, L): g = re.sub(r'\W', '_', n).upper(); return [f'#ifndef {g}', f'#define {g}', ''] + L + ['', '#endif']
def deps(L, seen):
    for n in list(T):
        def go(n):
            if n in seen or T[n][0] == 'enum': return
            seen.add(n); k = T[n][0]
            ms = [T[n][2]] if k == 't' else [f[1] for f in fields(n)]
            for m in ms:
                b, p, far, arr = split(m)
                if b in T and not p: go(b)
            if k == 't': L.append(f'typedef {decl(T[n][2], n)};{cm(clean(T[n][3]))}'); return
            if k == 's':
                L.append(f'/* {clean(T[n][3])} */' if T[n][3] else ''); L.append(f'struct {n} {{' + f'  /* {T[n][1]:#x} bytes */')
                L.extend(f'    {decl(t, m)};'.ljust(38) + f'/* +{o:02x} {clean(c)} */' for o, t, m, c in full(n))
            else:
                L.append(''); L.append(f'union {n} {{'); L.extend(f'    {decl(t, m)};{cm(clean(c))}' for o, t, m, c in fields(n))
            L.append('};')
        go(n)
L = ['typedef unsigned char byte;', 'typedef signed char sbyte;', 'typedef unsigned int word;', 'typedef int int16;', 'typedef unsigned long dword;', 'typedef long int32;',
     'typedef unsigned char bool8;', 'typedef word handler;            /* routine number in a table, see handlers.h */', '#define true 1', '#define false 0', '']
for n, v in T.items():
    if v[0] == 'enum': L.append(f'typedef {"byte" if v[1] == 1 else "word"} {n};'.ljust(40) + (f'/* {clean(v[3])} */' if v[3] else ''))
L.append(''); L += [f'typedef {"struct" if v[0] == "s" else "union"} {n} {n};' for n, v in T.items() if v[0] in 'su']; L.append('')
deps(L, set()); write('types.h', guard('types.h', L))
# ---------------------------------------------------------------- constants
C = ['/* ---- single constants */'] + [f'#define {n:<34} {val(v)}{cm(clean(c))}' for n, (v, c) in loose.items()]
for n, v in T.items():
    if v[0] == 'enum': C += ['', f'/* ---- {n}: {clean(v[3])} */'] + [f'#define {a:<34} {val(x)}{cm(clean(c))}' for a, (x, c) in v[2].items()]
SEGFIRST = {0x1ca3: '&combat', 0x1d47: 'fixed_icon_colours', 0x29f4: 'object_frames', 0x34bf: 'heroes', 0x4176: '&loaded_magic_low', 0x4a56: 'hero_sprites', 0x5957: 'iret_stub', 0x1000: '&saved_int9_segment'} if LEGGO else None
def relocatable(l):      # segment constants of the program itself follow the load address
    m = re.match(r'#define (SEG_\w+|IRET_STUB_SEGMENT)(\s+)(0x[0-9a-f]+)\b(.*)', l)
    return f'#define {m[1]}{m[2]}FP_SEG((void far *){SEGFIRST[int(m[3], 16)]}){m[4]}' if m and int(m[3], 16) in SEGFIRST else l
# ---------------------------------------------------------------- globals and data
D = {}; F = {}
EXTRA = [ROOT+f'/scripts/extra_{KEY}.names']; PARTS = sorted(glob.glob(M+f'parts/{KEY}*.names'))
for f in [M+f'{KEY}.names'] + (EXTRA + PARTS if LEGGO else PARTS + EXTRA):
    if not os.path.exists(f): continue
    for l in rd(f):
        t = l.split('\t') + ['','','']; a = t[1].strip().lower()
        if t[0] == 'd':
            s, o = (a.split(':') if ':' in a else (prog[4], a)); D[(int(s,16), int(o,16))] = (short(t[2]), t[3].strip(), clean(t[4]))
        if t[0] == 'x': s, o = a.split(':'); D.pop((int(s,16), int(o,16)), None)
        if t[0] == 'f': F[a.split(':')[-1] if LEGGO or a.startswith(prog[2]) else a] = (short(t[2]), clean(t[4]))
def exe(p):
    d = open(p,'rb').read(); w = lambda o: d[o] | d[o+1] << 8
    n = w(4)*512 - (512 - w(2) if w(2) else 0); img = bytearray(d[w(8)*16:n])
    for i in range(w(6)):
        o = w(w(0x18)+i*4) + w(w(0x18)+i*4+2)*16; v = (img[o] | img[o+1] << 8) + (0x1000 if LEGGO else 0); img[o:o+2] = bytes([v & 255, v >> 8])
    return img
import subprocess
def find(n):
    for r, d, fs in os.walk(ROOT+'/ghidra'):
        if n in fs and 'slot' not in r: return os.path.join(r, n)
IMG = exe(find(prog[0]))
segs = {}
if LEGGO: D.setdefault((0x5957, 0), ('iret_stub', 'b[]', 'an IRET for interrupt 80h, then bytes nothing refers to'))
for (s, o) in D: segs.setdefault(s, []).append(o)
SEGLIST = [x.split(':') for x in open(ROOT+f'/scripts/segs_{KEY}.txt').read().split()] if os.path.exists(ROOT+f'/scripts/segs_{KEY}.txt') else []
SEGS = [int(x[0],16) for x in SEGLIST] if os.path.exists(ROOT+f'/scripts/segs_{KEY}.txt') else sorted(s for s in segs if CS <= s < CS + len(IMG)//16 + 1)
end_of = {s: (SEGS[i+1]-s)*16 if i+1 < len(SEGS) else len(IMG)-(s-CS)*16 for i, s in enumerate(SEGS)}
end_of.update({int(x[0],16): int(x[1],16) for x in SEGLIST if len(x) > 1 and x[1] != 'code'}); CODESEGS = [int(x[0],16) for x in SEGLIST if x[1:] == ['code']]
if not LEGGO: SEGFIRST = {s: ('' if '[' in D[(s, min(segs[s]))][1] else '&') + D[(s, min(segs[s]))][0] for s in SEGS if s in segs}
C = [relocatable(l) for l in C]
write('consts.h', guard('consts.h', C))
G = []; files = {}; symbols = {}
def octal(bs):
    out = []; line = ''
    for i, c in enumerate(bs):
        ch = chr(c) if 32 <= c < 127 and c not in (34, 92, 63) else '\\%03o' % c
        line += ch
        if len(line) >= 96: out.append(line); line = ''
    if line or not out: out.append(line)
    return '\n    '.join(f'"{x}"' for x in out)
def const(b, v):
    if b in T and T[b][0] == 'enum':
        for a, (x, c) in T[b][2].items():
            if x == v: return a
    return val(v)
startof = {}
def init(t, bs, depth=0):
    b, p, far, arr = split(t)
    if arr:
        n = arr[0]; rest = arr[1:]; es = len(bs)//n
        if not any(bs): return '{0}'
        if b == 'char' and not p and not rest: return octal(bs[:-1] if bs[-1] == 0 and n > 1 else bs) if n > 1 else '{%d}' % bs[0]
        inner = re.match(r'(.*?)(\[.*)$', t.replace('~',' ')); sub = inner[1] + re.sub(r'^\[\w*\]', '', inner[2])
        xs = [init(sub, bs[i*es:(i+1)*es], depth+1) for i in range(n)]
        simple = not xs[0].startswith('{') and max(map(len, xs)) < 9
        per = 16 if simple else 8 if max(map(len, xs)) < 14 else 4 if max(map(len, xs)) < 26 else 1
        rows = [', '.join(xs[i:i+per]) for i in range(0, n, per)]
        return '{' + rows[0] + '}' if len(rows) == 1 else '{\n    ' + ',\n    '.join(rows) + '}'
    v = int.from_bytes(bs, 'little')
    if p:
        if v == 0: return '0'
        if not far and v in startof and startof[v] : return f'({decl(t, "").strip()})&{startof[v]}' if False else f'({decl(t,"").strip()}){val(v)}  /* {startof[v]} */'.replace('  /*', ' /*')
        return f'({decl(t,"").strip()}){val(v)}{"L" if far else ""}'
    if b in SIZE:
        if b in ('int16','sbyte','int32','char') and v >> (len(bs)*8-1): return str(v - (1 << len(bs)*8))
        if b == 'void far *' and v >> 16 in SEGS:
            h = max(o for o in segs[v >> 16] if o <= v & 0xffff); n = D[(v >> 16, h)][0]; d = (v & 0xffff) - h
            return f'(byte far *){n}' + (f' + {val(d)}' if d else '')
        if b == 'void far *': return f'(void far *){val(v)}L'
        return val(v) + ('L' if len(bs) == 4 else '')
    k = T[b][0]
    if k == 'enum': return const(b, v)
    if k == 't': return init(T[b][2], bs, depth)
    if k == 'u':
        o, t2, m, c = fields(b)[0]
        if tsize(t2) != len(bs): print('union first member too small', b)
        return '{' + init(t2, bs[:tsize(t2)], depth+1) + '}'
    return '{' + ', '.join(init(t2, bs[o:o+tsize(t2)], depth+1) for o, t2, m, c in full(b)) + '}'
VOL = {}
if os.path.exists(M+f'{KEY}.volatile'):
    for l in rd(M+f'{KEY}.volatile'): VOL[int(l.split()[0],16)] = 1
for s in sorted(segs):
    syms = sorted(segs[s]); far = s != DS
    G += ['', f'/* ---- segment {s:04x}' + (' (low memory, not part of the program)' if s < CS else ' (inside the code)' if s == CS else ' (data segment)' if s == DS else ' (screen memory)' if s >= 0xa000 else '') + ' */']
    isfar = s < CS or s >= 0xa000
    rows = []; pos = 0; end = end_of.get(s, 0x10000)
    if s == DS: startof = {o: D[(s,o)][0] for o in syms}
    for i, o in enumerate(syms):
        n, t, c = D[(s, o)]; t = t or 'b[]'; nxt = syms[i+1] if i+1 < len(syms) else end
        b, p, f, arr = split(t)
        t = re.sub(r'\[\]', lambda m: '[%d]' % max(1, (max(nxt, o+1) - o)//max(1, tsize(re.sub(r'\[\]', '', t)))), t) if 0 in arr else t
        sz = tsize(t); symbols[n] = (s, o, t, sz)
        if isfar:
            b, p, f, arr = split(t); ptr = f'({b} {"far *"*max(p,1) if not p else ("far " if f else "")+"*"*p+" far *"})0x{s:04x}{o:04x}L'
            G.append(f'#define {n:<30} ({"" if arr else "*"}{ptr if LEGGO else ptr.replace("(", "(volatile ", 1)}){cm(c)}'); continue
        if o < pos:   # name inside another variable
            host = [r for r in rows if r[1] <= o][-1]; b, p, f, arr = split(t)
            cast = f'({b} {"far " if f else ""}{"*"*p}{"far " if far else ""}*)'
            G.append(f'#define {n:<30} ({"" if arr else "*"}{cast}((byte {"far " if far else ""}*)&{host[0]} + {val(o-host[1])})){cm(c)}'); continue
        if s != CS and o > pos: rows.append((f'gap_{s:04x}_{pos:04x}', pos, f'b[{o-pos}]', '', True))
        rows.append((n, o, t, c, False)); pos = max(pos, o + sz)
        v = 'volatile ' if s == CS and o in VOL else ''
        G.append(f'extern {v}{decl2(t, n, far) if False else ""}' if False else 'extern ' + v + (lambda d: d)(re.sub(r'^(\S+(?: far \*)?) ', lambda m: m[0], decl(t, n))) .replace(' ' + n, (' far ' if far else ' ') + n, 1).replace('*' + n, ('* far ' if far else '*') + n, 1) + ';' + cm((f'{o:04x} ' + c).strip()))
    if isfar: continue
    if s != CS and pos < end: rows.append((f'gap_{s:04x}_{pos:04x}', pos, f'b[{end-pos}]', '', True))
    if s != CS and pos > end: print(f'segment {s:04x} overflows: {pos:x} > {end:x}')
    lin = (s-CS)*16; out = []; cur = []; size = 0; part = 0; base = 0
    for n, o, t, c, gap in rows:
        sz = tsize(t); bs = bytes(IMG[lin+o:lin+o+sz]); bs += bytes(sz-len(bs))
        d = decl(t, n); d = d.replace(' ' + n, (' far ' if far else ' ') + n, 1).replace('*' + n, ('* far ' if far else '*') + n, 1)
        v = 'volatile ' if s == CS and o in VOL else ''
        i = init(t, bs); txt = f'{v}{d} = {i};' + (f'  /* {o:04x} {c} */' if '\n' not in i else ''); txt = (f'/* {o:04x} {c} */\n' if '\n' in i else '') + txt
        if s == DS and o % 2 == 0 and size > 60000: files[(s, part)] = cur; cur = []; size = 0; part += 1
        cur.append(txt); size += len(txt)
    files[(s, part)] = cur
    if s == CS:
        pos = 0; sp = ['/* Same variables as codevars.c at their original offsets; only used by the function checker (scripts/check.py). */', f'#include "{HEADER}"', '']
        for (n, o, t, c, gap), x in zip(rows, cur):
            if o > pos: sp.append(f'byte far gap_1000_{pos:04x}[{val(o-pos)}] = {{0}};')
            sp.append(x); pos = o + tsize(t)
        files[(s, 25)] = sp[2:]
write('globals.h', guard('globals.h', ['#include "types.h"'] + G))
for (s, p), L in files.items():
    write(f'd{s:04x}{chr(97+p)}.c', [f'/* {KEY}: initial contents of segment {s:04x}, part {p+1}. The order and sizes give every variable its original offset. */', f'#include "{HEADER}"', ''] + L)
# ---------------------------------------------------------------- prototypes
S = {}
for f in sorted(glob.glob(M+f'sigs/{KEY}*.sig')):
    cur = None
    for l in rd(f):
        t = l.split('\t') + ['','']
        if t[0] == 'F': cur = t[1].strip().lower().split(':')[-1]; S[cur] = ['void', '', []]
        elif t[0] == 'r' and cur: S[cur][0], S[cur][1] = t[1], t[2].strip()
        elif t[0] == 'p' and cur: S[cur][2].append([t[1], t[2], t[3], None])
OV = {}
p = ROOT + f'/scripts/abi_{KEY}.txt'
if os.path.exists(p):
    for l in rd(p): q = l.split(); OV.setdefault(q[0], []).append(q[1:])
P = []; ABI = {}; structs = []; RT = {}
for a, (n, c) in sorted(F.items()):
    r, rr, ps = S.get(a, ['void', '', []])
    for o in OV.get(a, []):
        if o[0] == 'proto': continue
        if o[0] == 'ret': r, rr = o[1], o[2]; continue
        q = [x for x in ps if x[2] == o[1]]
        if not q: print('abi override: no parameter', a, o); continue
        q = q[0]
        if o[0] == 'drop': ps.remove(q)
        elif o[0] == 'word': q[0] = 'word'
        else:
            b, pp, f, arr = split(q[0]); q[0] = (b if pp else 'byte') + ' far *'; q[1] = f'{o[2]}:{q[1]}'
    if ':' in rr and not re.fullmatch(r'\w\w:\w\w', rr):   # several registers: r is a struct declared here
        L = []; ls = []
        for x in rr.split(','):
            reg, fn, ft = x.split(':'); L.append(f'    {decl(ft, fn)};'.ljust(38) + f'/* {reg} */'); ls.append([reg, fn, tsize(ft)])
        if r not in T and r not in RT: structs += ['', f'typedef struct {r} {{'] + L + [f'}} {r};']; RT[r] = 1
        ret = ls
    else: ret = [[rr, '', tsize(r)]] if rr and r != 'void' else []
    if r != 'void' and not ret: print('no return register', a, n, r)
    pr = [' '.join(o[1:]) for o in OV.get(a, []) if o[0] == 'proto']
    if pr: P.append(f'{pr[0]};'.ljust(70) + f'  /* {a} */'); ABI[a] = {'name': n, 'ret': [], 'args': []}; continue
    P.append(f'{decl(r, n)}({", ".join(decl(x[0], x[2]) for x in ps) or "void"});'.ljust(70) + f'  /* {a} */')
    ABI[a] = {'name': n, 'ret': ret, 'args': [[x[1], x[2], tsize(x[0]), decl(x[0], x[2])] for x in ps]}
structs += ([''] if 'struct' in OV else []) + [' '.join(o) for o in OV.get('struct', [])]
write('protos.h', guard('protos.h', ['#include "types.h"'] + structs + [''] + P))
if os.path.exists(M+f'{KEY}.tables'):
    LB = {}
    for f in [M+f'{KEY}.names'] + PARTS:
        for l in rd(f) if os.path.exists(f) else ():
            t = l.split('\t')
            if t[0] in 'fl': LB[t[1].strip().lower().split(':')[-1]] = short(t[2])
    H = ['/* Numbers of the routines in the handler tables: the offsets of the original program, kept because the tables are part of the data. */']; seen = set()
    for l in rd(M+f'{KEY}.tables'):
        site, kind, tab, n = l.split()[:4]; o = (DS-CS)*16 + int(tab, 16); tn = [n2 for (s2, o2), (n2, t2, c2) in D.items() if s2 == DS and o2 == int(tab, 16)]
        H += ['', f'/* {tn[0] if tn else tab} */']
        for i in range(int(n)):
            v = '%04x' % (IMG[o+i*2] | IMG[o+i*2+1] << 8)
            if v not in seen: seen.add(v); H.append(f'#define {"H_" + LB.get(v, "AT_" + v).upper():<40} 0x{v}')
    write('handlers.h', guard('handlers.h', H))
json.dump({'funcs': ABI, 'symbols': symbols, 'segs': {f'{s:04x}': end_of[s] for s in SEGS if s not in CODESEGS}}, open(f'{OUT}/abi.json', 'w'), indent=0)
print(KEY, 'types', len(T), 'globals', len(D), 'functions', len(F), 'files', [(f'{s:04x}{p}', sum(map(len, L))) for (s, p), L in files.items()], {f'{s:04x}': hex(e) for s, e in end_of.items()})
