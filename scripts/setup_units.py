#!/usr/bin/env python3
"""Compares functions of SETUP.EXE, original and rebuild, in the Python PC (Unicorn): those whose code is not the same.

  python scripts/setup_check.py --units [NAME..]     names: pkware machine video ports environment"""
import sys, os, random, struct, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import ROOT
from slots import slot
from setup_code import image, map_symbols, original_functions, ORIGINAL
from unicorn import *
from unicorn.x86_const import *
import re
LOAD = 0x1000; WORK = 0x7000; STOP = 0x5000                      # segments: program, work buffers (A000h bytes), return address and callbacks

class Program:
    def __init__(s, rebuilt, out):
        s.rebuilt = rebuilt; exe = out + '/SETUP.EXE' if rebuilt else ORIGINAL; d = open(exe, 'rb').read(); w = lambda o: d[o] | d[o+1] << 8
        s.img = bytearray(image(exe)); n, t = w(6), w(24)
        for i in range(n):
            o = w(t + i*4) + w(t + i*4 + 2)*16; v = (s.img[o] | s.img[o+1] << 8) + LOAD & 0xffff; s.img[o:o+2] = v.to_bytes(2, 'little')
        s.sy = map_symbols(out) if rebuilt else None; s.org = original_functions()
        s.ds = LOAD + (int(re.search(r'^ ([0-9A-F]{5})H .* _DATA ', open(out + '/SETUP.MAP').read(), re.M)[1], 16) >> 4 if rebuilt else 0xbb0)
        s.u = u = Uc(UC_ARCH_X86, UC_MODE_16); u.mem_map(0, 0x110000); u.hook_add(UC_HOOK_INTR, s.interrupt); u.hook_add(UC_HOOK_CODE, s.stopped, None, STOP*16, STOP*16 + 0x100)
        u.hook_add(UC_HOOK_INSN, s.port_in, None, 1, 0, UC_X86_INS_IN); u.hook_add(UC_HOOK_INSN, s.port_out, None, 1, 0, UC_X86_INS_OUT)
        s.fresh()
    def fresh(s): s.stack = s.ds; s.u.mem_write(LOAD*16, bytes(s.img) + bytes(0x10000 - 0x100)); s.ints = {}; s.ports = None; s.log = []
    def address(s, name, seg=None):
        if s.rebuilt: a, b = s.sy[name.upper()]; return LOAD + a, b
        at = s.org[name.upper() if name.upper() in s.org else 'PKWARE_' + name.upper()][0]; return (0x1a97, at - 0xa970) if at >= 0xa970 else (LOAD, at)
    def reg(s, r, v=None):
        r = globals()['UC_X86_REG_' + r.upper()]
        if v is None: return s.u.reg_read(r)
        s.u.reg_write(r, v & 0xffff if r != UC_X86_REG_EFLAGS else v)
    def call(s, name, words=(), far=False):
        """AX. words: as pushed, the last one first"""
        seg, off = s.address(name); sp = 0xf000
        def push(v): nonlocal sp; sp -= 2; s.u.mem_write(s.stack*16 + sp, struct.pack('<H', v & 0xffff))
        for v in words: push(v)
        s.u.mem_write(STOP*16, b'\xf4'*0x100)
        if far: push(STOP); push(0)
        else: push(0xbb8e if s.rebuilt else 0xbafe); s.u.mem_write(seg*16 + (0xbb8e if s.rebuilt else 0xbafe), b'\xf4')           # in front of the data
        for r, v in dict(ss=s.stack, sp=sp, ds=s.ds, es=0, bp=0, si=0x1111, di=0x2222, ax=0, bx=0, cx=0, dx=0).items(): s.reg(r, v)
        s.reg('eflags', 0x202); s.done = False; s.reg('cs', seg); s.u.emu_start(seg*16 + off, 0x10ffff, 0, 400000000); assert s.reg('ax') is not None
        return s.reg('ax')
    # ---- callbacks: far addresses STOP:10h (read) and STOP:20h (write)
    def stopped(s, u, at, size, x):
        k = at - STOP*16
        if k not in (0x10, 0x20): u.emu_stop(); return
        sp = s.reg('ss')*16 + s.reg('sp'); ret, seg, so, ss, bo, bs = struct.unpack('<6H', bytes(u.mem_read(sp, 12))); size_at = ss*16 + so; n = struct.unpack('<H', bytes(u.mem_read(size_at, 2)))[0]; buf = bs*16 + bo
        if k == 0x10: d = s.input[s.place:s.place + min(n, s.chunk)]; s.place += len(d); u.mem_write(buf, bytes(d)); s.reg('ax', len(d)); s.log.append(('read', n, len(d)))
        else: s.output += u.mem_read(buf, n); s.log.append(('write', n))
        s.reg('sp', s.reg('sp') + 12); s.reg('cs', seg); u.reg_write(UC_X86_REG_IP, ret)
    # ---- interrupts and ports by table
    def interrupt(s, u, n, x):
        f = s.ints.get(n); s.log.append(('int', n, s.reg('ax') >> 8)); assert f, f'int {n:02x}h ax={s.reg("ax"):04x}'; f(s)
    def port_in(s, u, port, size, x): v = s.ports.read(port); s.log.append(('in', port, v)); return v
    def port_out(s, u, port, size, v, x): s.ports.write(port, v); s.log.append(('out', port, v))

def both(out): return Program(False, out), Program(True, out)

def test_pkware(out, bad):
    """implode with both modes and all dictionary sizes, then explode of the packed and of damaged data; reads of different lengths. (The four bytes of an empty text are too few for explode: result 3)"""
    a, b = both(out); rnd = random.Random(1); src = open(ROOT + '/ghidra/out/SETUP.c', 'rb').read(); exe = bytes(a.img); n = 0
    texts = {'empty': b'', 'one': b'x', 'two': b'ab', 'zeros': bytes(20000), 'source': src[5000:37000], 'program': exe[0x4000:0xb000], 'random': rnd.randbytes(9000), 'letters': bytes(rnd.choice(b'ab') for _ in range(12000)),
             'steps': b''.join(bytes([i & 255])*(i % 40 + 1) for i in range(700)), 'period': (b'abcabcabd'*900 + b'q')*2, 'repeats': b''.join((lambda k, l: exe[k:k+l])(rnd.randrange(3000), rnd.randrange(2, 600)) for _ in range(90)), 'block': src[:4096], 'long': src[:4096+516]*2, 'all': bytes(range(256))*20,
             'far': b'ab' + bytes(rnd.choice(b'xyz') for _ in range(300)) + b'ab', **{f'mix{i}': bytes(rnd.choice(b'abcd'[:rnd.randint(1, 4)]) for _ in range(rnd.randint(1, 3000))) + src[rnd.randrange(9000):][:rnd.randint(0, 9000)] for i in range(6)}}
    def pack(p, data, mode, dic, chunk):
        p.fresh(); p.input, p.place, p.output, p.chunk = data, 0, bytearray(), chunk; p.u.mem_write(WORK*16, b'\xee'*0xa000); p.u.mem_write(0x5800*16, struct.pack('<2H', mode, dic))
        return p.call('implode', (STOP, 0x10, STOP, 0x20, WORK, 0, 0x5800, 0, 0x5800, 2), True), bytes(p.output), p.log
    def unpack(p, data, chunk):
        p.fresh(); p.input, p.place, p.output, p.chunk = data, 0, bytearray(), chunk; p.u.mem_write(WORK*16, b'\xee'*0xa000)
        return p.call('explode', (STOP, 0x10, STOP, 0x20, WORK, 0), True), bytes(p.output), p.log
    def same(what, x, y):
        nonlocal n; n += 1
        if x != y: bad.append(f'pkware {what}: result {x[0]}/{y[0]}, {len(x[1])}/{len(y[1])} bytes, first difference {next((i for i, (p, q) in enumerate(zip(x[1], y[1])) if p != q), None)}, calls {"equal" if x[2] == y[2] else "different"}')
        return x
    for mode, dic in ((2, 4096), (0, 512), (1, 0)): same(f'implode mode {mode} dictionary {dic}', pack(a, b'abc', mode, dic, 4096), pack(b, b'abc', mode, dic, 4096))
    for name, data in texts.items():
        for mode in (0, 1):
            for dic in (1024, 2048, 4096):
                chunk = rnd.choice((4096, 4096, 1000, 77)); w = f'{name} mode {mode} dictionary {dic}'
                packed = same('implode ' + w, pack(a, data, mode, dic, chunk), pack(b, data, mode, dic, chunk))[1]; chunk = rnd.choice((2048, 512, 5))
                r = same('explode ' + w, unpack(a, packed, chunk), unpack(b, packed, chunk))
                if data and (r[1] != data or r[0]): bad.append(f'pkware {w}: explode does not give the text back')
                if len(packed) > 8:
                    k = rnd.randrange(4, len(packed)); same('explode, cut ' + w, unpack(a, packed[:k], 2048), unpack(b, packed[:k], 2048))
    for h in (b'', b'\0\4', b'\0\4\0\0\0', b'\0\3abcdef', b'\0\7abcdef', b'\2\6abcdef', b'\xff\6abcdef'): same(f'explode header {h}', unpack(a, h, 2048), unpack(b, h, 2048))
    return n

def test_machine(out, bad):
    """identify_machine with made-up ROMs"""
    a, b = both(out); n = 0; seen = set(); TEXTS = (b'', b'Tandy', b'Tandon', b'1400 LT', b'01.02.00', b'TTandy', b'11400 LT', b'0101.02.00', b'TaTandy')
    for model in (0, 0xff, 0xfe, 0xfd, 0xfc, 0xfb, 0xf8):
        for text in TEXTS:
            for place in (0xfc000, 0xfc004, 0xfc300, 0xfc3f7, 0xfe000, 0xfe0fa, 0xfe0fc, 0xfc0f9):
                for mark, carry, f800 in ((0, 1, 0), (0x21, 1, 0), (0x21, 0, 0), (0x21, 1, 0x2121)):
                    r = []
                    for p in (a, b):
                        p.fresh(); p.u.mem_write(0xf0000, bytes(0x10000)); p.u.mem_write(place, text)
                        if mark: p.u.mem_write(0xfc000, bytes([mark]))
                        p.u.mem_write(0xf8000, struct.pack('<H', f800)); p.u.mem_write(0xffffe, bytes([model])); r15 = lambda q: q.reg('eflags', q.reg('eflags') & ~1 | carry)
                        p.ints = {0x15: r15}; r.append(p.call('identify_machine'))
                    n += 1; seen.add(r[0])
                    if r[0] != r[1]: bad.append(f'identify_machine: model {model:02x} {text} at {place:x} mark {mark:x} carry {carry} f800 {f800:x}: {r}')
    print('   machine types found:', sorted(seen)); return n

class Cards:
    """a 6845 at 3B4h and/or 3D4h, status port 3BAh"""
    def __init__(s, mono, color, status): s.crt = {k: {} for k, on in ((0x3b4, mono), (0x3d4, color)) if on}; s.index = {}; s.status = status; s.n = 0
    def read(s, port):
        if port == 0x3ba: s.n += 1; return s.status(s.n)
        return s.crt[port-1].get(s.index.get(port-1), 0x12) if port - 1 in s.crt else 0xff
    def write(s, port, v):
        if port in s.crt: s.index[port] = v
        elif port - 1 in s.crt: s.crt[port-1][s.index.get(port-1)] = v

def test_video(out, bad):
    """detect_video_system with made-up BIOS answers and cards"""
    a, b = both(out); n = 0; seen = set(); status = [('mda', lambda n: 0x00), ('hgc', lambda n: 0x80 if n > 50 else 0), ('plus', lambda n: 0x90 if n > 50 else 0x10), ('incolor', lambda n: 0xd0 if n > 50 else 0x50), ('70h', lambda n: 0x70 if n > 50 else 0xf0)]
    codes = [None] + [(x, y) for x in (0, 1, 2, 4, 5, 7, 8, 0xa, 0xb, 0xc) for y in (0, 1, 2, 4, 5, 7, 8, 0xa, 0xb, 0xc)]
    for dcc in codes:
        for ega in [None] + ([0, 2, 5, 7, 11] if dcc is None else []):
            for mono, color in ((0, 0), (1, 0), (0, 1), (1, 1)):
                for name, st in (status if mono else status[:1]):
                    for mode in (7, 3) if dcc is None or mono else (3,):
                        r = []
                        for p in (a, b):
                            p.fresh(); p.ports = Cards(mono, color, st)
                            def video(q):
                                f = q.reg('ax') >> 8
                                if f == 0x1a and dcc: q.reg('ax', 0x1a1a); q.reg('bx', dcc[1] << 8 | dcc[0])
                                elif f == 0x12 and ega is not None: q.reg('bx', 3); q.reg('cx', ega)
                                elif f == 0x0f: q.reg('ax', 0x5000 | mode)
                            p.ints = {0x10: video}; p.call('detect_video_system', (0xe000,)); r.append((bytes(p.u.mem_read(p.ds*16 + 0xe000, 4)), [x for x in p.log if x[0] == 'int']))
                        n += 1; seen.add(r[0][0].hex())
                        if r[0] != r[1]: bad.append(f'detect_video_system: display codes {dcc} ega {ega} mono {mono} {name} color {color} mode {mode}: {r[0][0].hex()} {r[1][0].hex()} {r[0][1]} {r[1][1]}')
    print(f'   {len(seen)} different results'); return n

class Fixed:
    def __init__(s, v): s.v = v
    def read(s, port): return s.v if port == 0x25d else 0
    def write(s, port, v): pass
def test_ports(out, bad):
    a, b = both(out); n = 0
    for v in range(256):
        for f in ('read_port_25d_status', 'is_port_25d_absent'):
            r = []
            for p in (a, b): p.fresh(); p.ports = Fixed(v); r.append((p.call(f), p.log))
            n += 1
            if r[0] != r[1]: bad.append(f'{f} port value {v:02x}: {r}')
    return n

def test_environment(out, bad):
    """compute_route_fingerprint with random BIOS data, environments and drives; DOS calls and results"""
    a, b = both(out); n = 0; rnd = random.Random(2); L = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcxyz[\\1;:'; seen = set()
    def drive(): return rnd.choice(L) + rnd.choice((':\\', ':\\', ':', '')) + rnd.choice(('', 'DOS', 'BIN\\X'))
    for i in range(1500):
        env = []
        for v in rnd.sample(('PATH', 'COMSPEC', 'SHELL', 'PROMPT', 'XPATH', 'PATHS', 'SHEL', 'TMP'), rnd.randint(0, 6)): env.append(v + '=' + (';'.join(drive() for _ in range(rnd.randint(0, 5))) if v == 'PATH' else drive()))
        if rnd.random() < .2: env.append('LONG=' + 'z'*rnd.choice((60, 100, 300, 9000)))
        rnd.shuffle(env); e = b''.join(x.encode() + b'\0' for x in env) + b'\0' + b'\1\0' + drive().encode() + b'\0'
        date = rnd.choice(('01/15/88', '12/31/99', '13/01/90', '00/10/91', '05/32/91', '05/07/69', 'abcdefgh', '10/10/%02d' % rnd.randrange(100))).encode()
        config = rnd.choice((None, 5, 6, 8, 20)); table = rnd.randbytes(8); disks = {k: (rnd.choice((0xf8, 0xf8, 0xf0, 0xfa)), rnd.randrange(256), rnd.randrange(65536), rnd.choice((512, 1024)), rnd.choice((None, 0, 1, 0))) for k in range(0, 40)}; r = []
        for p in (a, b):
            p.fresh(); calls = []; p.u.mem_write(0x4000*16, bytes(0x400)); p.u.mem_write(0x4000*16 + 0x2c, struct.pack('<H', 0x4010)); p.u.mem_write(0x40100, bytes(0xa000)); p.u.mem_write(0x40100, e); p.u.mem_write(0xffff5, date); p.u.mem_write(0x4f000, struct.pack('<H', config or 0) + table)
            def carry(q, c): q.reg('eflags', q.reg('eflags') & ~1 | c)
            def system(q):
                if config is None: carry(q, 1); return
                q.reg('es', 0x4f00); q.reg('bx', 0); carry(q, 0)
            def dos(q):
                ax = q.reg('ax'); f = ax >> 8; carry(q, 0)
                if f == 0x35: q.reg('es', 0x1234); q.reg('bx', 0x5678)
                elif f == 0x25: calls.append((ax, (q.reg('ds'), q.reg('dx')) if q.reg('ds') == 0x1234 else 0))
                elif f in (0x62, 0x51): q.reg('bx', 0x4000)
                elif f == 0x1c: d = disks[q.reg('dx') & 0xff]; calls.append((f, q.reg('dx') & 0xff)); q.u.mem_write(0x4f800, bytes([d[0]])); q.reg('ds', 0x4f80); q.reg('bx', 0); q.reg('ax', 0x1c00 | d[1]); q.reg('cx', d[3]); q.reg('dx', d[2])
                elif ax == 0x4408: d = disks[q.reg('bx') & 0xff]; calls.append((ax, q.reg('bx') & 0xff)); d[4] is None and carry(q, 1); q.reg('ax', 15 if d[4] is None else d[4])
                else: raise Exception(f'DOS {ax:04x}')
            p.ints = {0x15: system, 0x21: dos}; r.append((p.call('compute_route_fingerprint'), calls))
        n += 1; seen.add(r[0][0])
        if r[0] != r[1]: bad.append(f'compute_route_fingerprint: {env} {date} config {config} {table.hex()}: {r[0]} / {r[1]}')
    print(f'   {len(seen)} different numbers'); return n

def main(names, out=ROOT + '/build/setup'):
    wrong = 0
    with slot('python'):
        for f in [v for k, v in globals().items() if k.startswith('test_') and (not names or k[5:] in names)]:
            bad = []; n = f(out, bad); wrong += bool(bad); print(f'{f.__name__[5:]}: {n} comparisons, {len(bad)} differences'); [print('   ' + x[:400]) for x in bad[:12]]; sys.stdout.flush()
    return 1 if wrong else 0
if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
