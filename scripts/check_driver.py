#!/usr/bin/env python3
"""Compares a rebuilt sound driver (build/s00, build/r42) with the original in Unicorn: the same calls to both, then equal registers, port
accesses (order, width, values read and written), driver variables and writes outside the driver.

  python scripts/check_driver.py r42            R42.BIN and R41.PAC: every song and effect, random requests
  -n N     random calls (default 20000)         -s SEED     -o DIR  directory of the rebuilt driver"""
import sys, os, random
from machine import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_INSN, UC_HOOK_MEM_WRITE, UC_HOOK_INTR, UC_HOOK_CODE, UcError, UC_X86_REG_EFLAGS, UC_X86_INS_IN, UC_X86_INS_OUT, R, Watch, ROOT, GAME
from slots import slot
CODE, STACK, BANK, RET = 0x2000, 0x5000, 0x6000, 0xf100          # segments
REGS = ['AX', 'BX', 'CX', 'DX', 'SI', 'DI', 'BP', 'SP', 'DS', 'ES', 'SS']

def unpack(d):
    """.PAC (byte pair encoding), as load_packed_file of LEGGO"""
    sys.path.insert(0, ROOT + '/scripts'); from build_driver import unpack; return unpack(d)

class Driver:
    """a PC with one driver; devices(pc, port) supplies the values of the input ports"""
    def __init__(s, image, devices, bank=b''):
        s.uc = uc = Uc(UC_ARCH_X86, UC_MODE_16); uc.mem_map(0, 0x110000); uc.mem_write(CODE*16, bytes(image)); uc.mem_write(BANK*16, bytes(bank)); uc.mem_write(RET*16, b'\xf4'*16)
        s.size = len(image); s.dev = devices; s.log = []; s.min_sp = 0xffff; s.fault = None; s.limit = 5_000_000
        uc.hook_add(UC_HOOK_INSN, s.on_in, None, 1, 0, UC_X86_INS_IN); uc.hook_add(UC_HOOK_INSN, s.on_out, None, 1, 0, UC_X86_INS_OUT)
        uc.hook_add(UC_HOOK_INTR, s.on_int)
        uc.hook_add(UC_HOOK_MEM_WRITE, s.on_write, None, 0, CODE*16-1); uc.hook_add(UC_HOOK_MEM_WRITE, s.on_write, None, CODE*16+s.size, 0x10ffff)
    def on_in(s, uc, port, sz, d): v = s.dev.read(port, sz); s.log.append(('in', port, sz, v)); return v
    def on_out(s, uc, port, sz, v, d): s.log.append(('out', port, sz, v & (1 << 8*sz)-1)); s.dev.write(port, v)
    def on_int(s, uc, n, d): s.fault = ('interrupt', n); uc.emu_stop()
    def on_write(s, uc, t, a, sz, v, d):
        if STACK*16 <= a < STACK*16+0x10000: s.min_sp = min(s.min_sp, a - STACK*16)
        else: s.log.append(('write', a, sz, v))
    def call(s, offset, regs):
        """a far call; returns the registers and the carry flag"""
        uc = s.uc; s.log.clear(); s.fault = None
        r = dict(AX=0, BX=0, CX=0, DX=0, SI=0x1111, DI=0x2222, BP=0x3333, DS=0x4444, ES=0x5555); r.update(regs); r.update(SS=STACK, SP=0x8000-4)
        for k, v in r.items(): uc.reg_write(R[k], v)
        uc.mem_write(STACK*16+0x8000-4, bytes([0, 0, RET & 255, RET >> 8])); uc.reg_write(UC_X86_REG_EFLAGS, 0x202); uc.reg_write(R['CS'], CODE); uc.reg_write(R['IP'], offset)
        try: Watch.start(uc, CODE*16+offset, s.limit)
        except UcError as e: s.fault = ('error', str(e), hex(uc.reg_read(R['IP'])))
        if not s.fault and uc.reg_read(R['CS']) != RET: s.fault = ('does not return', hex(uc.reg_read(R['IP'])))
        return {**{k: uc.reg_read(R[k]) & 0xffff for k in REGS}, 'CF': uc.reg_read(UC_X86_REG_EFLAGS) & 1, 'fault': s.fault}
    def mem(s, a, b): return bytes(s.uc.mem_read(CODE*16+a, b-a))
    def poke(s, a, v): s.uc.mem_write(CODE*16+a, bytes([v]))

class Pair:
    """original and rebuilt driver; data: ranges to compare, skip: single offsets left out"""
    def __init__(s, org, new, devices, data, bank=b'', carry=False):
        s.d = [Driver(org, devices(), bank), Driver(new, devices(), bank)]; s.data = data; s.calls = 0; s.ports = 0; s.bad = 0; s.trace = []; s.carry = carry
    def call(s, offset=0, **regs):
        r = [d.call(offset, regs) for d in s.d]; s.calls += 1; s.ports += len(s.d[0].log); s.trace = s.trace[-7:] + [(offset, regs)]; what = []
        what += [f'{k}: {r[0][k]!r} {r[1][k]!r}' for k in r[0] if r[0][k] != r[1][k] and (k != 'CF' or s.carry)]
        a, b = s.d[0].log, s.d[1].log
        if a != b:
            i = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b))); h = lambda x: [(e[0], hex(e[1]), hex(e[3])) for e in x]
            what.append(f'access {i} of {len(a)}/{len(b)}: {h(a[max(0, i-2):i+3])} {h(b[max(0, i-2):i+3])}')
        for lo, hi in s.data:
            x, y = s.d[0].mem(lo, hi), s.d[1].mem(lo, hi)
            if x != y: what += [f'{lo+i:04x}: {x[i]:02x} {y[i]:02x}' for i in range(hi-lo) if x[i] != y[i]][:12]
        s.what = what
        if what:
            s.bad += 1
            if s.bad <= 3: print('DIFFERENCE in call', s.calls, s.trace[-3:]); print('  ' + '\n  '.join(what))
            for lo, hi in s.data: s.d[1].uc.mem_write(CODE*16+lo, s.d[0].mem(lo, hi))        # go on with equal data
        if r[0]['fault']: raise RuntimeError(f'the original fails: {r[0]["fault"]} {s.trace}')
        return r[0]
    def poke(s, a, v): [d.poke(a, v) for d in s.d]

class SpeakerPorts:
    def __init__(s): s.p61 = 0x30; s.n = 0
    def read(s, port, sz): s.n += 1; return s.p61 ^ (s.n * 0x10 & 0x30) if port == 0x61 else 0xff
    def write(s, port, v):
        if port == 0x61: s.p61 = v & 0xff

def speaker(name, org, new, n, seed):
    p = Pair(org, new, SpeakerPorts, [(8, 0x6a), (0x7fd, 0x80f), (0x877, len(org))]); rnd = random.Random(seed); r = lambda: {k: rnd.randrange(0x10000) for k in ('AX', 'BX', 'CX', 'DX', 'SI', 'DI', 'BP', 'DS', 'ES')}
    p.call(4, **r())
    def ticks(k):
        for _ in range(k): p.call(0, **r())
    for song in range(1, 12): p.poke(8, 255); ticks(1); p.poke(8, song); ticks(2500)
    for song in (0, 3):                                         # effects without and with music
        p.poke(8, 255); ticks(1); p.poke(8, song); ticks(5)
        for fx in range(1, 36): p.poke(10, fx); ticks(150); p.poke(11, fx); ticks(1)
    for fx in (0x7f, 0x81, 0x92, 0xa1): p.poke(10, fx); ticks(3)
    for i in range(n):
        x = rnd.random()
        if x < 0.02: p.poke(8, rnd.choice([rnd.randrange(12), 255, rnd.randrange(256)]))
        elif x < 0.05: p.poke(10, rnd.choice([rnd.randrange(35), rnd.randrange(1, 0x80), rnd.randrange(0x81, 0xa2)]))         # 80h and more than a1h play code or lie outside the table
        elif x < 0.06: p.poke(11, rnd.randrange(35))
        elif x < 0.062: p.call(4, **r())
        elif x < 0.064: p.poke(9, 0)
        ticks(1)
    print(f'{name}: {p.calls} calls, {p.ports} port accesses, {p.bad} calls with differences; lowest use of the stack of the caller {0x8000-p.d[0].min_sp} / {0x8000-p.d[1].min_sp} bytes'); return p.bad

if __name__ == '__main__':
    a = sys.argv[1:]; opt = lambda k, d: type(d)(a[a.index(k)+1]) if k in a else d
    n, seed, out = opt('-n', 20000), opt('-s', 1), opt('-o', f'build/{a[0]}'); rd = lambda f: open(f, 'rb').read(); new = lambda f: rd(os.path.join(ROOT, out, f)); bad = 0
    with slot('python'):
        if a[0] == 'r42':
            bad += speaker('R42.BIN', rd(GAME + 'PACS/R42.BIN'), new('R42.BIN'), n, seed)
            bad += speaker('R41.PAC', unpack(rd(GAME + 'PACS/R41.PAC')), new('R41.BIN'), n, seed)
        else:
            import check_s00; m = os.path.join(ROOT, out, 'S00.MAP'); bad += check_s00.main(new('S00.BIN'), n, seed, open(m).read() if os.path.exists(m) else '')
    print('OK' if not bad else 'DIFFERENT'); sys.exit(bad != 0)
