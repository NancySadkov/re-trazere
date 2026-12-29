#!/usr/bin/env python3
"""Compares the machine code of the rebuilt SETUP.EXE with the original, function by function.

  python scripts/setup_code.py [MODULE|FUNCTION ..] [-v]      object files in build/setup; -v: listing of both for each difference
  -o DIR    other output directory
Bytes under a fixup (addresses the linker fills in) do not count here; check_linked, called by `build.py setup`, looks at what is behind them
in the linked programs: a called function has the same name, data the same contents, and one address always becomes the same other one."""
import sys, os, re, difflib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import ROOT
sys.path.insert(0, ROOT + '/ghidra/tools')
from omfmatch import modules
ORIGINAL = ROOT + '/ghidra/bin/SETUP.unp.exe'
CODE_END = 0xa970
PATCHES = [(0x119f, 0x11aa), (0x14f8, 0x1558), (0x1bb9, 0x1bba), (0x34a3, 0x34a6)]          # bytes that were changed in the original after it was compiled


def image(path=ORIGINAL):
    d = open(path, 'rb').read(); w = lambda o: d[o] | d[o+1] << 8
    return d[w(8)*16:w(4)*512 - (512 - w(2) if w(2) else 0)]

def original_functions():
    """{name in capitals: (offset, name)} of the Ghidra project"""
    r = {}
    for m in re.finditer(r'^; ==== (\S+) @(\w+):(\w+)', open(ROOT + '/ghidra/out/SETUP.asm', encoding='latin1').read(), re.M):
        r[m[1].upper().lstrip('_')] = ((int(m[2], 16) - 0x1000)*16 + int(m[3], 16), m[1])
    return r

def md():
    import capstone
    return capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)

def listing(code, mask, at):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16); r = []; i = 0; n = len(code)
    while i < n:
        x = next(md.disasm(bytes(code[i:i+16]), at + i), None); k = x.size if x else 1
        fix = any(mask[i:i+k]); t = f'{x.mnemonic} {x.op_str}' if x else 'db %02x' % code[i]
        if fix: t = re.sub(r'0x[0-9a-f]+|(?<=\[)\d(?=\])', '@', t)
        elif x and (x.mnemonic[0] == 'j' or x.mnemonic == 'call'): t = f'{x.mnemonic} L{int(x.op_str, 16) - at:x}' if x.op_str.startswith('0x') else t
        r.append((i, t)); i += k
    return r

def compare(out, only=(), verbose=False, full=False):
    """names of the differing functions; full: the patched bytes do not count"""
    img = image(); org = original_functions(); mods = [l.split()[0] for l in open(ROOT + '/src/setup/modules.txt') if l.strip() and l[0] != '#']; same = total = 0; bytes_same = 0; differ = []
    for name in mods:
        p = f'{out}/{name}.obj'
        if not os.path.exists(p): continue
        for m in modules(open(p, 'rb').read()):
            seg = [i for i, s in enumerate(m['segs']) if s and s[1].upper() == 'CODE' and i in m['data']]
            for s in seg:
                code, mask = m['data'][s], m['mask'][s]
                pubs = sorted((o, n.lstrip('_')) for x, o, n in m['pubs'] if x == s); ends = [o for o, n in pubs[1:]] + [len(code)]
                code = bytearray(code); starts = {o: n for o, n in pubs}                 # calls inside the module have no fixup: give them the distance in the original
                for (o, n), e in zip(pubs, ends):
                    i = o
                    while i < e and n.upper() in org:
                        x = next(md().disasm(bytes(code[i:min(i+16, e)]), i), None)
                        if x is None: i += 1; continue
                        if x.bytes[0] == 0xe8 and x.size == 3 and not mask[i+1]:
                            t = int(x.op_str, 16) & 0xffff; f = starts.get(t, '').upper()
                            if f in org: r = org[f][0] - (org[n.upper()][0] + i - o + 3); code[i+1:i+3] = bytes((r & 255, r >> 8 & 255))
                        i += x.size
                for (o, n), e in zip(pubs, ends):
                    if only and name not in only and n.lower() not in only: continue
                    total += 1
                    if n.upper() not in org: print(f'{name}: {n} has no original'); continue
                    at = org[n.upper()][0]; a = img[at:at+e-o]; b = code[o:e]; k = mask[o:e]
                    if all(x == y or z or full and any(l <= at + i < h for l, h in PATCHES) for i, (x, y, z) in enumerate(zip(a, b, k))): same += 1; bytes_same += e - o; continue
                    differ.append(n.lower())
                    nxt = min([v[0] for v in org.values() if v[0] > at] + [CODE_END if at < CODE_END else len(img)]); print(f'{name}: {n.lower()} differs, {e-o} bytes, original {nxt-at}' + (', bytes ' + ' '.join(f'{at+i:04x}:{a[i]:02x}/{b[i]:02x}' for i in range(e-o) if not k[i] and a[i] != b[i])[:200] if nxt - at == e - o else ''))
                    if verbose:
                        B = listing(b, k, 0); A = listing(img[at:nxt], bytearray(nxt-at), 0)
                        norm = lambda t: re.sub(r'(?<=, )\d$|(?<=\[)\d(?=\])', '#', re.sub(r'0x[0-9a-f]+|@|\bL[0-9a-f]+|(?<=[+-] )\d\b', '#', t).replace(' + #]', ']').replace(' - #]', ']'))
                        sm = difflib.SequenceMatcher(None, [norm(t) for _, t in A], [norm(t) for _, t in B], False)
                        for op, i, j, x, y in sm.get_opcodes():
                            if op == 'equal':
                                for (p1, t1), (p2, t2) in zip(A[i:j], B[x:y]):
                                    if '@' not in t2 and t1 != t2 and t1[0] != 'j' and t1[:4] != 'call' and not any(k[p2:p2+8][:len(k)] and k[q] for q in range(p2, min(p2+8, len(k))) if q < (B[[z[0] for z in B].index(p2)+1][0] if p2 != B[-1][0] else len(k))): print(f'     ~ {p1+at:04x} {t1:40} | {t2}')
                                continue
                            for p1, t in A[max(0, i-2):i]: print(f'       {p1+at:04x} {t}')
                            for p1, t in A[i:j]: print(f'     - {p1+at:04x} {t}')
                            for p1, t in B[x:y]: print(f'     + {p1:04x} {t}')
    print(f'{same} of {total} functions identical ({bytes_same} bytes)' + (f', different: {" ".join(differ)}' if differ else ''))
    return differ

def map_symbols(out):
    r = {}
    for l in open(out + '/SETUP.MAP', encoding='latin1'):
        m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle|Abs)?\s*(\S+)\s*$', l)
        if m: r[m[3].upper().lstrip('_')] = (int(m[1], 16), int(m[2], 16))
    return r

def check_linked(out, skip):
    """the addresses in the identical functions"""
    img = image(); new = image(out + '/SETUP.EXE'); org = original_functions(); sy = map_symbols(out); D = 0xbb00; ds = next(int(m[1], 16) for m in re.finditer(r'^ ([0-9A-F]{5})H .* _DATA ', open(out + '/SETUP.MAP').read(), re.M)) & ~15
    names = {}; pairs = {}; back = {}; later = []; bad = 0; n = 0
    for l in open(out + '/SETUP.MAP', encoding='latin1'):
        m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle|Abs)?\s*(\S+)\s*$', l)
        if m: names.setdefault(int(m[1], 16)*16 + int(m[2], 16), set()).add(m[3].upper().lstrip('_'))
    where = {}
    for x in re.finditer(r'^; ==== (\S+) @(\w+):(\w+)', open(ROOT + '/ghidra/out/SETUP.asm', encoding='latin1').read(), re.M): where[(int(x[2], 16) - 0x1000)*16 + int(x[3], 16)] = x[1].upper().removeprefix('RTL_').removeprefix('PKWARE_').lstrip('_')
    text = lambda d, b, o: d[b+o:d.index(0, b+o)] if b + o < len(d) else b''
    for name in [l.split()[0] for l in open(ROOT + '/src/setup/modules.txt') if l.strip() and l[0] != '#']:
        for m in modules(open(f'{out}/{name}.obj', 'rb').read()):
            for s in [i for i, x in enumerate(m['segs']) if x and x[1].upper() == 'CODE' and i in m['data']]:
                pubs = sorted((o, x.lstrip('_')) for y, o, x in m['pubs'] if y == s); ends = [o for o, x in pubs[1:]] + [len(m['data'][s])]
                for (o, f), e in zip(pubs, ends):
                    if f.lower() in skip or f.upper() not in org: continue
                    a = org[f.upper()][0]; b = sy[f.upper()][0]*16 + sy[f.upper()][1]; i = o
                    while i < e:
                        if not m['mask'][s][i]: i += 1; continue
                        x = img[a+i-o] | img[a+i-o+1] << 8; y = new[b+i-o] | new[b+i-o+1] << 8; i += 2; n += 1
                        if any(l <= a+i-o-2 < h or l <= a+i-o-1 < h for l, h in PATCHES): continue
                        if img[a+i-o-3] in (0xe8, 0xe9) and (x + a+i-o & 0xffff) in where:                         # near call: names
                            t = where[x + a+i-o & 0xffff]; u = names.get(y + b+i-o & 0xffff, set())
                            if t not in u: bad += 1; print(f'{f.lower()}: calls {t} in the original, here {" ".join(sorted(u)) or hex(y + b+i-o & 0xffff)}')
                        elif 0 <= x - a == y - b < e - o: pass                                                       # table of a switch
                        elif x == 0xa97 and y == 0: pass                                                             # segment of the PKWARE code, now in the one of the program
                        elif img[a+i-o-3] == 0x9a:
                            if where.get(0xa970 + x) not in names.get(y, ()): bad += 1; print(f'{f.lower()}: far call {x:04x}, here {y:04x}')
                        elif pairs.setdefault(x, y) != y or back.setdefault(y, x) != x: later.append((x, y, f'{f.lower()}+{i-o-2:x}: original {x:04x} here {y:04x}, but elsewhere {x:04x} is {pairs[x]:04x} and {y:04x} is {back.get(y, 0):04x}'))
    for x, y, t in later:
        if pairs.get(x + 2) != y + 2: bad += 1; print(t)                                             # else array[i - 1]
    keys = sorted(pairs); data = 0
    for x, nx in zip(keys, keys[1:] + [0xffff]):
        y = pairs[x]; k = min(nx - x, 256); p = img[D+x:D+x+k]; q = new[ds+y:ds+y+k]
        if D + x >= len(img) or x < 0xa9 or x in (0xbb0, 0xa97): continue
        t = p[:p.index(0)] if 0 in p else p
        if x in where and where[x] in names.get(y, ()): continue                                     # function pointer
        if len(p) % 2 == 0 and len(p) == len(q) and p != q and all(text(img, D, p[i] | p[i+1] << 8) == text(new, ds, q[i] | q[i+1] << 8) for i in range(0, min(len(p), 8), 2)): data += 1; continue     # pointers to texts
        if t and q[:len(t)] != t: bad += 1; print(f'data {x:04x} / {y:04x}: {p[:24].hex()} / {q[:24].hex()}')
        else: data += 1
    print(f'{n} addresses in them checked, {len(pairs)} different, {bad} errors')
    return bad

if __name__ == '__main__':
    a = sys.argv[1:]; out = ROOT + '/build/setup'
    if '-o' in a: i = a.index('-o'); out = os.path.join(ROOT, a[i+1]); del a[i:i+2]
    sys.exit(1 if compare(out, [x.lower() for x in a if x != '-v'], '-v' in a) else 0)
