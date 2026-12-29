#!/usr/bin/env python3
"""Builds the sound drivers of src/s00 and src/r42 (raw binaries, loaded at any segment, entry at offset 0). Called by scripts/build.py.

  python scripts/build.py s00        -> build/s00/S00.BIN
  python scripts/build.py r42        -> build/r42/R42.BIN, R42.PAC (the same, packed) and R41.PAC (the other song table)
  -o DIR   separate output directory

All segments lie in one group (tiny model). modules.txt gives their order and the offsets of the data, which are those of the original;
the rest of a gap is filled with zeros."""
import sys, os, re, glob, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import run, ROOT
from build import objsyms, exe_header
FLAGS = '-mt -p -k- -O -Z -r -G- -d -c -w -w-par -w-aus -w-pin -w-sus -w-use -I. -ID:\\INCLUDE -zPDGROUP -zSDGROUP -zADRIVER -zTDRIVER'
SIZE = {'s00': 0x2f8*16, 'r42': 0x18d*16}                       # the callers allocate these fixed sizes (LBOOT, LEGGO)

def byte_align(p):
    """Borland C aligns data segments to words; the data of the drivers lie at odd offsets too"""
    d = bytearray(open(p, 'rb').read()); i = 0
    while i < len(d):
        n = d[i+1] | d[i+2] << 8
        if d[i] == 0x98 and d[i+3] >> 5 == 2: d[i+3] = d[i+3] & 0x1f | 0x20; d[i+2+n] = -sum(d[i:i+2+n]) & 255
        i += 3+n
    open(p, 'wb').write(d)

def unpack(d):
    """.PAC, byte pair encoding: blocks of header, length - 1, codes, second and first parts of the pairs, data. See unpack_pac of src/leggo/loadfile.c"""
    out = bytearray(); p = 0
    while True:
        h, n = d[p] << 8 | d[p+1], (d[p+2] << 8 | d[p+3]) + 1; k = (h & 0x7fff) + 1; p += 4; code, second, first = (d[p+i*k:p+i*k+k] for i in range(3)); p += 3*k
        def expand(c, top):
            i = next((i for i in range(top-1, -1, -1) if code[i] == c), None)
            if i is None: out.append(c)
            else: expand(first[i], i); expand(second[i], i)
        for c in d[p:p+n]: expand(c, k)
        p += n
        if not h & 0x8000: return bytes(out)

def pack_blocks(d, block):
    """the most frequent pair of bytes becomes a byte that does not occur in the block, again and again"""
    out = bytearray(); parts = [d[i:i+block] for i in range(0, len(d), block)]
    for num, b in enumerate(parts):
        b = list(b); pairs = []; free = [x for x in range(256) if x not in b]
        while free:
            count = {}
            for q in zip(b, b[1:]): count[q] = count.get(q, 0) + 1
            q, n = max(count.items(), key=lambda x: x[1]) if count else ((0, 0), 0)
            if n < 4 and pairs: break
            c = free.pop(); pairs.append((c, q)); r = []; i = 0
            while i < len(b):
                if tuple(b[i:i+2]) == q: r.append(c); i += 2
                else: r.append(b[i]); i += 1
            b = r
        if not pairs: return None               # every value occurs
        more = 0x8000 if num < len(parts)-1 else 0
        out += bytes([(len(pairs)-1 | more) >> 8, len(pairs)-1 & 255, len(b)-1 >> 8, len(b)-1 & 255]) + bytes(c for c, q in pairs) + bytes(q[1] for c, q in pairs) + bytes(q[0] for c, q in pairs) + bytes(b)
    assert unpack(out) == bytes(d); return bytes(out)

def pack(d): return min(filter(None, (pack_blocks(d, n) for n in range(512, 6400, 256))), key=len)

def build(prog, out=None):
    src = os.path.join(ROOT, 'src', prog); out = out or os.path.join(ROOT, 'build', prog); os.makedirs(out, exist_ok=True)
    rows = [l.split() for l in open(src + '/modules.txt') if l.strip() and l[0] != '#']
    for f in glob.glob(out + '/*.*'):
        if re.search(r'\.(obj|log|exe|map|md5)$', f, re.I): os.remove(f)
    for f in glob.glob(src + '/*.*') + [ROOT + '/src/common/stdint.h', ROOT + '/src/common/address.h']:
        open(os.path.join(out, os.path.basename(f)), 'wb').write(open(f, 'rb').read().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
    put = lambda n, s: open(os.path.join(out, n), 'w', newline='\r\n').write(s)
    segs = [r[1] for r in rows if r[1] != 'END']; seg = lambda n, body='': f"{n} SEGMENT BYTE PUBLIC 'DRIVER'\n{body}{n} ENDS\n"
    put('order.inc', ''.join(map(seg, segs)) + 'DGROUP GROUP ' + ', '.join(segs) + '\n')
    mods = []; [mods.append((r[2], r[1], len(r) > 3)) for r in rows if len(r) > 2 and r[2] not in [m[0] for m in mods]]
    cmds = []; variants = ['', 'R41'] if prog == 'r42' else ['']
    for m, s, data in mods:
        if os.path.exists(f'{src}/{m}.c'): cmds.append(f'bcc @FLAGS.RSP -z{"R" if data else "C"}{s} {m}.c > {m}.log')
        else: cmds.append(f'tasm /mx {m}.asm > {m}.log')
    put('FLAGS.RSP', FLAGS.replace(' ', '\n') + '\n')                                     # a DOS command line has 127 characters
    if prog == 'r42': cmds.append('tasm /mx /dR41 songs.asm, songs41.obj > songs41.log')
    run(out, cmds, 400, 'DRV')
    ok = True
    for f in sorted(glob.glob(out + '/*.log')):
        for l in open(f, encoding='latin1'):
            if re.search(r'Error|Warning|Fatal', l) and not re.search(r'(Error|Warning) messages: +None', l): print(os.path.basename(f) + ': ' + l.strip()); ok &= 'Warning' in l
    size = {}
    for m, s, data in mods:
        if not os.path.exists(f'{out}/{m}.obj'): print('no object file', m); return False
        byte_align(f'{out}/{m}.obj')
        for n, cl, ln in objsyms(f'{out}/{m}.obj')[2]:
            if n in segs: size[n] = size.get(n, 0) + ln
            elif ln: print(f'{m}: {ln} bytes in segment {n}'); ok = False
    if not ok: return False
    order = ''; at = 0; k = 0; names = []                       # the padding between the blocks
    for r in rows:
        if r[0] != '-':
            free = int(r[0], 16) - at
            if free < 0: print(f'the block before {r[1]} ({r[0]}) is {-free} bytes too large'); ok = False
            elif free: k += 1; order += seg(f'PAD{k}', f' DB {free} DUP (0)\n'); names.append(f'PAD{k}'); print(f'  {free:4} bytes free before {r[1]}')
            at = int(r[0], 16)
        if r[1] != 'END': order += seg(r[1]); names.append(r[1]); at += size.get(r[1], 0)
    if not ok: return False
    put('ORDER.ASM', order + 'DGROUP GROUP ' + ', '.join(names) + '\n END\n')
    cmds = ['tasm /mx ORDER.ASM > ORDER.LOG']
    for v in variants:
        n = v or prog.upper(); o = ['ORDER'] + [m[0] + ('41' if v and m[0] == 'songs' else '') for m in mods]
        put(n + '.RSP', ' +\n'.join('+'.join(o[i:i+6]) for i in range(0, len(o), 6)) + f'\n{n}.EXE\n{n}.MAP\n\n'); cmds.append(f'tlink /s /c @{n}.RSP > {n}.LOG')
    run(out, cmds, 200, 'DRV')
    for v in variants:
        n = v or prog.upper(); log = open(f'{out}/{n}.LOG', encoding='latin1').read()
        if re.search('Error|Undefined|Fixup', log) or not os.path.exists(f'{out}/{n}.EXE'): print(log); return False
        h, e = exe_header(f'{out}/{n}.EXE'); d = open(f'{out}/{n}.EXE', 'rb').read()
        if d[6] | d[7] << 8: print('relocations in the driver'); return False
        if prog == 'r42':
            org = os.path.join(ROOT, 'game', 'PACS', (v or 'R42') + '.PAC'); k = pack(d[h:e]); open(f'{out}/{v or "R42"}.PAC', 'wb').write(k.ljust(os.path.getsize(org), b'\0'))        # with the length of the original for scripts/lockstep.py, which compares how much is read
            print(f'{v or "R42"}.PAC: {len(k)} bytes, original {os.path.getsize(org)}')
        d = d[h:e]; open(f'{out}/{n}.BIN', 'wb').write(d); print(f'{n}.BIN: {len(d)} bytes, limit {SIZE[prog]}'); ok &= len(d) <= SIZE[prog]
    return ok

def main(a): return 0 if build(a[0], os.path.join(ROOT, a[a.index('-o')+1]) if '-o' in a else None) else 1
if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
