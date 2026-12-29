#!/usr/bin/env python3
"""Builds a program of src/ with Borland C++ 2.0 (headless DOSBox-X).

  python scripts/build.py leggo            changed modules only, then link -> build/leggo/LEGGO.EXE + LEGGO.MAP; also select, legpic, intro, lboot
  python scripts/build.py leggo -c mod...  compile only these modules and show their messages
  python scripts/build.py leggo -t         also link TEST.EXE for scripts/check.py (program variables of segment 1000 at original offsets)
  python scripts/build.py s00, r42         sound drivers: build/s00/S00.BIN, build/r42/R42.BIN, R41.PAC, R42.PAC (scripts/build_driver.py)
  python scripts/build.py setup            SETUP.EXE (scripts/setup_build.py; also -c, -o, --full)
  -o DIR           separate output directory (several builds at the same time); scripts/check.py -o DIR uses it
  -m mod,mod...    only these code modules plus all data modules; everything else becomes a stub
Functions with a prototype but no body yet become stubs (INT 3) and are listed in build/<prog>/stubs.txt."""
import sys, os, re, glob, shutil, hashlib, json, threading, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import run, ROOT
COMMON = os.path.join(ROOT, 'src', 'common')                   # modules used by several programs; they include "program.h" of the program they are built for
def exe_header(p):
    d = open(p, 'rb').read(64); w = lambda o: d[o] | d[o+1] << 8
    return w(8)*16, w(4)*512 - (512-w(2) if w(2) else 0)

def objsyms(p):
    """public and external names of an OMF object file"""
    d = open(p, 'rb').read(); i = 0; pub = set(); ext = set(); segs = {}; names = ['']; sd = [None]
    while i < len(d):
        t = d[i]; n = d[i+1] | d[i+2] << 8; r = d[i+3:i+2+n]; i += 3+n; j = 0
        if t == 0x96:
            while j < len(r): names.append(r[j+1:j+1+r[j]].decode('latin1')); j += 1+r[j]
        elif t == 0x98:
            j = 1 + (3 if r[0] >> 5 == 0 else 0); ln = r[j] | r[j+1] << 8; sd.append((names[r[j+2]], names[r[j+3]], ln))
        elif t == 0x90:
            g, s = r[0], r[1]; j = 2 + (2 if s == 0 else 0)
            while j < len(r): pub.add(r[j+1:j+1+r[j]].decode('latin1')); j += 1+r[j]+2+1
        elif t == 0x8c:
            while j < len(r): ext.add(r[j+1:j+1+r[j]].decode('latin1')); j += 1+r[j]+1
    return pub, ext, [x for x in sd if x]

class Build:
    def __init__(s, prog, src=None, out=None):
        s.prog = prog; s.src = src or os.path.join(ROOT, 'src', prog); s.out = out or os.path.join(ROOT, 'build', prog); os.makedirs(s.out, exist_ok=True)
        s.mods = [l.split() for l in open(s.src + '/modules.txt') if l.strip() and l[0] != '#']   # name, class: A front code, B back code, or a segment name
        s.abi = json.load(open(s.src + '/abi.json')); s.leggo = prog == 'leggo'; first = min(int(x, 16) for x in s.abi['segs'] if int(x, 16) > 0x1000)
        s.limit = (first - 0x1000)*16; s.first = '_DATA' if s.data_segment() == first else f'S{first:04X}'                 # end of the front code = first data segment
    def data_segment(s): return next(int(l.split()[4], 16) for l in open(ROOT + '/ghidra/maps/programs.txt') if l[0] != '#' and l.split()[1:2] == [s.prog.upper()])
    def file(s, name): p = os.path.join(s.src, name); q = os.path.join(COMMON, name); return q if not os.path.exists(p) and os.path.exists(q) else p
    def flags(s, cls):
        f = '-mm! -c -G -O- -Z- -d- -w -w-par -w-aus -w-pin -w-sus -N- -k -I. -ID:\\INCLUDE'
        if cls == 'A': return f + ' -zACODE'
        if cls == 'B': return f + ' -zACODEB'
        if cls == 'DATA': return f
        return f + f' -zE{cls} -zF{cls}'
    def stage(s):
        for f in glob.glob(s.src + '/*.[chCH]') + glob.glob(s.src + '/*.asm') + glob.glob(s.src + '/*.inc') + ([COMMON + '/stdint.h', COMMON + '/address.h', COMMON + '/platform.h'] if s.leggo else glob.glob(COMMON + '/*.*')):
            t = os.path.join(s.out, os.path.basename(f)); d = open(f, 'rb').read().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
            if not os.path.exists(t) or open(t, 'rb').read() != d: open(t, 'wb').write(d)
    def stamp(s, m, cls):
        h = hashlib.md5(s.flags(cls).encode())
        src = open(s.file(m + '.c'), encoding='latin1').read()
        for f in ['stdint.h', 'address.h', 'platform.h', 'leg.h', 'types.h', 'consts.h', 'globals.h', 'protos.h', 'handlers.h', m + '.c'] + sorted(h for h in os.listdir(s.src) if h.endswith('.h') and h in src) + ([] if s.leggo else ['common.h', 'program.h']):
            p = s.file(f)
            if os.path.exists(p): h.update(open(p, 'rb').read())
        return h.hexdigest()
    def compile(s, only=None):
        todo = []
        for m, cls in s.mods:
            if only and m not in only: continue
            st = os.path.join(s.out, m + '.md5'); k = s.stamp(m, cls)
            if only or not os.path.exists(st) or open(st).read() != k or not os.path.exists(f'{s.out}/{m}.obj'): todo.append((m, cls, k, st))
        bad = []; lock = threading.Lock()
        def work(tag):
            while True:
                with lock:
                    if not todo: return
                    batch = [todo.pop(0) for _ in range(min(3, len(todo)))]
                for m, cls, k, st in batch:
                    for e in ('.obj', '.log', '.OBJ'):
                        if os.path.exists(f'{s.out}/{m}{e}'): os.remove(f'{s.out}/{m}{e}')
                run(s.out, [f'bcc {s.flags(cls)} {m}.c > {m}.log' for m, cls, k, st in batch], 400, tag)
                for m, cls, k, st in batch:
                    log = open(f'{s.out}/{m}.log', encoding='latin1').read() if os.path.exists(f'{s.out}/{m}.log') else 'no log'
                    msgs = [l for l in log.split('\n') if re.search('Error|Warning|Fatal|no log', l)]
                    if os.path.exists(f'{s.out}/{m}.obj') and not any('Error' in x or 'Fatal' in x for x in msgs): open(st, 'w').write(k)
                    else: bad.append(m)
                    if msgs: print('\n'.join(f'{m}: {x.strip()}' for x in msgs[:40]))
        th = [threading.Thread(target=work, args=(f'JOB{i}{os.getpid() % 1000}',)) for i in range(min(8 if s.leggo else 2, (len(todo)+2)//3))]
        [t.start() for t in th]; [t.join() for t in th]
        return bad
    def link(s, test=False):
        name = 'TEST' if test else s.prog.upper()
        mods = [(('codevart' if test and m == 'codevars' else m), c) for m, c in s.mods if m != 'codevart']
        pub = set(); ext = set(); size = {}
        for m, c in mods:
            p, e, sg = objsyms(f'{s.out}/{m}.obj'); pub |= p; ext |= e
            for n, cl, ln in sg:
                if cl in ('CODE', 'S1000'): size[cl] = (size.get(cl, 0) + 15 & ~15) + ln
                if c != 'DATA' and cl == 'DATA' and ln: print(f'WARNING {m}: puts {ln} bytes into the data segment (string literal or static variable)')
                if cl == 'BSS' and ln: print(f'WARNING {m}: {ln} bytes of uninitialised data')
        if not s.leggo: pub |= set(re.findall(r'^(_\w+) +PROC', open(s.src + '/start.asm').read(), re.M))
        protos = {x for x in re.findall(r'(\w+)\([^;]*\);', open(s.src + '/protos.h').read())}
        stubs = sorted('_' + p for p in protos | ({'program_start', 'program_loop'} if s.leggo else set()) if '_' + p not in pub)
        tag = 'T' if test else 'L'
        with open(f'{s.out}/STUBS{tag}.ASM', 'w', newline='\r\n') as f:
            f.write("STUBS SEGMENT BYTE PUBLIC 'CODEB'\n ASSUME CS:STUBS\n" + ''.join(f' PUBLIC {x}\n{x}: INT 3\n RETF\n' for x in stubs) + 'STUBS ENDS\n END\n')
        open(s.out + '/stubs.txt', 'w').write('\n'.join(x[1:] for x in stubs))
        pad = 16
        for step in range(3):
            with open(f'{s.out}/PAD.INC', 'w', newline='\r\n') as f: f.write(f'PAD_BYTES EQU {pad}\n')
            objs = ['start'] + ([] if s.leggo else ['calls']) + [m for m, c in mods] + ['stubs' + tag]
            with open(f'{s.out}/{name}.RSP', 'w', newline='\r\n') as f:
                f.write(' +\n'.join('+'.join(objs[i:i+8]) for i in range(0, len(objs), 8)) + f'\n{name}.EXE\n{name}.MAP\nD:\\LIB\\CM.LIB\n')
            for e in ('EXE', 'MAP'):
                if os.path.exists(f'{s.out}/{name}.{e}'): os.remove(f'{s.out}/{name}.{e}')
            run(s.out, [f'tasm /mx start.asm > start.log'] + ([] if s.leggo else ['tasm /mx calls.asm >> start.log']) + [f'tasm /mx STUBS{tag}.ASM > stubs.log', f'tlink /s /c @{name}.RSP > link{tag}.log'], 200, 'LNK' + tag)
            if not os.path.exists(f'{s.out}/{name}.MAP'):
                print(open(f'{s.out}/start.log').read(), open(f'{s.out}/link{tag}.log').read() if os.path.exists(f'{s.out}/link{tag}.log') else ''); return False
            segs = s.map(name); a = segs[s.first][0]
            if test: break
            if a == s.limit: break
            pad += s.limit - a
            if pad < 0: print(f'front code is {-pad} bytes too large: move modules to class B in modules.txt'); return False
        log = open(f'{s.out}/link{tag}.log').read()
        if re.search('Error|Undefined|Fixup', log): print(log)
        print(f'{name}: {len(protos)-len(stubs)} of {len(protos)} functions, stubs {len(stubs)}, free in front code {pad}')
        return True
    def map(s, name):
        r = {}
        for l in open(f'{s.out}/{name}.MAP', encoding='latin1'):
            m = re.match(r'\s*([0-9A-F]{5})H ([0-9A-F]{5})H ([0-9A-F]{5})H (\S+)\s+(\S+)', l)
            if m and m[4] not in r: r[m[4]] = (int(m[1], 16), int(m[3], 16), m[5])
        return r
    def symbols(s, name):
        r = {}
        for l in open(f'{s.out}/{name}.MAP', encoding='latin1'):
            m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle|Abs)?\s*(\S+)\s*$', l)
            if m: r[m[3]] = (int(m[1], 16), int(m[2], 16))
        return r
    def verify(s, name):
        """all data equal to the original image and at the original addresses?"""
        abi = s.abi; sy = s.symbols(name); bad = 0
        for n, (sg, o, t, sz) in abi['symbols'].items():
            if '_' + n in sy and sg != 0x1000 and sy['_' + n] != (sg-0x1000, o) and sy['_'+n][0]*16+sy['_'+n][1] != (sg-0x1000)*16+o: bad += 1; print('moved', n, sy['_' + n], hex(sg), hex(o)) if bad < 9 else 0
        h, n = exe_header(f'{s.out}/{name}.EXE'); img = open(f'{s.out}/{name}.EXE', 'rb').read()[h:n]
        org = next(p for p in (f'{ROOT}/ghidra/bin/{s.prog.upper()}{e}' for e in ('.unp.exe', '.exe')) if os.path.exists(p))
        h, n = exe_header(org); o = open(org, 'rb').read()[h:n]
        rng = [range(0xca30, len(o))] if s.leggo else [range((int(k, 16)-0x1000)*16, min((int(k, 16)-0x1000)*16 + n, len(o))) for k, n in abi['segs'].items() if k != '1000']
        diff = [i for x in rng for i in x if i < len(img) and o[i] != img[i]]
        print(f'{name}: image {len(img):#x}, data differences {len(diff)}', [hex(x) for x in diff[:12]], 'moved', bad)

if __name__ == '__main__':
    if sys.argv[1:2] in (['s00'], ['r42']): import build_driver; sys.exit(build_driver.main(sys.argv[1:]))                 # sound drivers, raw binaries: build_driver.py
    if sys.argv[1:2] == ['setup']: import setup_build; sys.exit(setup_build.main(sys.argv[2:]))                    # small model with Borland's library: setup_build.py
    a = sys.argv[2:]; b = Build(sys.argv[1], out=os.path.join(ROOT, a[a.index('-o')+1]) if '-o' in a else None)
    if '-m' in a: only = a[a.index('-m')+1].split(','); have = {m for m, c in b.mods}; b.mods = [(m, c) for m, c in b.mods if c not in ('A', 'B') or m in only] + [(m, 'B') for m in only if m not in have]
    b.stage()
    if '-c' in a: sys.exit(1 if b.compile([x for x in a[a.index('-c')+1:]]) else 0)
    bad = b.compile()
    if bad: print('not compiled:', bad); sys.exit(1)
    if '-m' in a: sys.exit(0 if b.link(True) else 1)
    ok = b.link(False); ok and b.verify(b.prog.upper())
    if '-t' in a and b.link(True):
        ab = json.load(open(b.src + '/abi.json'))['symbols']; sy = b.symbols('TEST')
        for n, (sg, o, t, sz) in ab.items():
            if sg == 0x1000 and '_' + n in sy and sy['_' + n][1] != o: print('TEST: misplaced', n, hex(o), hex(sy['_' + n][1])); break
