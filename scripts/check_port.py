#!/usr/bin/env python3
"""Compares single functions and the sound drivers of the Windows build (build/port/harness.dll) with the original code in Unicorn.

  python scripts/check_port.py functions [NAME|ADDRESS|LO-HI ...]     recorded calls (build/cases, see check.py): memory, results, port and DOS calls
  python scripts/check_port.py r42 | s00 [-n N] [-s SEED]             the drivers as check_driver.py does it: same port accesses and variables
  python scripts/check_port.py sort [-n N] [-s SEED]                  the game's sort with random lists of every length and many equal keys
  -v  more differences    -n N  at most N recorded calls per function, or random calls    -c I  only recorded call I

In the Windows build the called functions are the C ones, too (check.py runs them in the original). Not compared: Sound Blaster (the game never
uses it, the Windows build has none), the functions that nothing calls, registers other than AX and carry."""
import sys, os, ctypes as C, collections, pickle, zlib, random, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check
from machine import *
from machine import Machine

class Regs(C.Structure): _fields_ = [(k, C.c_uint16) for k in ('AX', 'BX', 'CX', 'DX', 'SI', 'DI', 'BP', 'DS', 'ES', 'FL')]
IN = C.CFUNCTYPE(C.c_int, C.c_int); OUT = C.CFUNCTYPE(None, C.c_int, C.c_int, C.c_int); POLL = C.CFUNCTYPE(C.c_int); INT = C.CFUNCTYPE(C.c_int, C.c_int, C.POINTER(Regs))
class Hooks(C.Structure): _fields_ = [('inp', IN), ('out', OUT), ('poll', POLL), ('present', POLL), ('interrupt', INT)]
_dll = None
def dll():
    global _dll
    if not _dll: _dll = C.CDLL(ROOT + '/build/port/harness.dll'); _dll.check_start.restype = C.c_void_p
    return _dll

class Memory:
    """the part of the Unicorn interface that Machine.dos and the driver checks use"""
    def __init__(s, base): s.m = memoryview((C.c_ubyte*0x110000).from_address(base)).cast('B')
    def mem_read(s, a, n): return bytes(s.m[a:a+n])
    def mem_write(s, a, d): s.m[a:a+len(d)] = bytes(d)

class Native(Machine):
    """machine for the Windows code: DOS, ports and ticks behave as in class Machine"""
    def __init__(s):
        s.hooks = Hooks(IN(lambda p: s.on_in(None, p, 1, None)), OUT(lambda p, v, n: s.on_out(None, p, n, v, None)), POLL(s.poll), POLL(s.present), INT(s.interrupt)); s.r = Regs()
        s.start(0x1000); s.log_ports = True; s.poll_every = 4; s.tick_limit = 4000; s.keys = []; s.kbd = 0; s.cur = None; s.isr = 0; s.stop = None
    def start(s, load): s.uc = Memory(dll().check_start(load, C.byref(s.hooks)))
    def get(s, r):
        if r[1] in 'LH' and r[0] in 'ABCD': v = getattr(s.r, r[0] + 'X'); return v & 255 if r[1] == 'L' else v >> 8
        return getattr(s.r, r)
    def set(s, r, v): setattr(s.r, r, v & 0xffff)
    def cf(s, on): s.r.FL = s.r.FL & ~1 | bool(on)
    def halt(s, why): s.stop = why
    def poll(s):
        s.reads += 1
        if s.reads % s.poll_every: return 0
        s.reads += 1                                        # Unicorn stops in the middle of the instruction, runs the interrupt and then the instruction again
        s.ticks += 1
        if s.ticks > s.tick_limit: return 2
        s.script and s.script(s, s.ticks); return 1
    def present(s): s.presents += 1; return s.cur in check.LOOPS and s.presents == 2
    def interrupt(s, n, r): s.r = r.contents; s.isr = n >> 8; s.on_int(None, n & 255, None); s.isr = 0; return 2 if s.stop else 1

class PortChecker(check.Checker):
    def __init__(s):
        s.deep = True; s.a = Machine(); s.a.tick_limit = 4000; s.b = Native(); s.cur = None; m = s.a
        for a in check.LOOPS:                                    # 19d2 goes on to 1997, which is where the C code calls restart_at()
            m.uc.hook_add(UC_HOOK_CODE, s.loop, m, 0x10000 + a, 0x10000 + a)
        m.uc.hook_add(UC_HOOK_CODE, s.present, m, 0x160b1, 0x160b1); m.log_ports = True; m.near_ret = True
    def loop(s, uc, a, z, m):
        if a == 0x119d2: s.refreshed = True
        elif a == 0x11997 and s.refreshed: m.halt(('goto', 0x1997))
        else: super().loop(uc, a, z, m)
    def load(s, m, case):
        s.refreshed = False
        if m is s.b: m.uc.ctl_flush_tb = lambda: None
        super().load(m, case)
    def check(s, addr, case, verbose=False):
        s.cur = s.b.cur = addr; f = check.FN[addr]; name = f['name']; s.pages = pickle.loads(zlib.decompress(case[1])); regs = dict(case[0]); ign = check.IGN
        if any(q == '!' or q[0] == '!' and '=' in q and regs[q[1:3]] == int(q[4:], 16) for q in ign.get(name, ())): return 'skip', []
        if name == 'wait_ticks_and_seed_shop_rng' and regs['AX'] >> 8: return 'skip', []
        if name in ('show_inscription', 'show_window_wait_input') and regs['SI'] == 0x500a: return 'skip', []       # made by the recorder: SI points to the doors of the room (see draw_text_window in check_ignore.txt)
        a, b = s.a, s.b; s.load(a, case); s.load(b, case); a.uc.ctl_flush_tb()
        a.setregs(regs); a.set('IP', addr); a.wr(regs['SS'], regs['SP'], 4); a.uc.reg_write(UC_X86_REG_EFLAGS, 0x202 | regs['FL'] & 0xd5); a.first = addr if addr in check.LOOPS else None
        b.uc.mem_write(0, bytes(a.uc.mem_read(0, 0xf0000))); ra = s.run_original(a, regs['SP']); resa = s.result(a, f)
        if ra[0] in ('limit', 'error', 'badmem', 'int', 'dos', 'trap'): return 'skip', [f'original: {ra}']
        words = []
        for reg, pn, sz, d in f['args']:
            if ':' in reg: words += [regs[reg[3:]], regs[reg[:2]]]
            elif reg[0] == 's' and reg[1:].isdigit(): words.append(check.a_stack(s, case, int(reg[1:])))
            elif reg in check.FLAG: words.append(regs['FL'] >> check.FLAG[reg] & 1)
            elif reg[1] == 'H': words.append(regs[reg[0]+'X'] >> 8)
            elif reg[1] == 'L' or sz == 1: words.append(regs[reg[0]+'X' if reg[1] == 'L' else reg] & 0xff)
            else: words.append(regs[reg])
        raw = (C.c_ubyte*32)(); b.stop = None
        try: code = dll().check_call(name.encode(), (C.c_uint16*16)(*words), raw)
        except OSError as e: return 'bad', [f'the Windows code fails: {e}']
        if code == -1: return 'none', []
        why, detail = code & 255, code >> 8; rb = {0: ('ret',), 1: ('goto', check.PLACE.get(detail, '?')), 2: ('limit',), 3: b.stop or ('exit', detail), 4: ('presented',), 9: ('stop',)}[why]; bad = []
        if ra[0] == 'goto' and rb[0] != 'goto': return 'skip', []           # the original went into a main loop by a jump or a call, the C code calls it
        if ra != rb: bad.append(f'end: original {ra[0]} {check.fn(ra)}, Windows {rb[0]} {check.fn(rb)}')
        if ra[0] == rb[0] == 'ret':
            k = 0
            for (reg, fnm, sz), v in zip(f['ret'], resa):
                w = int.from_bytes(bytes(raw[k:k+sz]), 'little'); k += sz
                if v != w and ('=' + (fnm or 'result')) not in ign.get(name, ()): bad.append(f'result {fnm or ""}[{reg}]: original {v:x}, Windows {w:x}')
        ma = bytes(a.uc.mem_read(0, 0xc0000)); mb = b.uc.mem_read(0, 0xc0000); skip = ign.get(name, set()) | ign.get('*', set()); diffs = []
        def region(lo, hi):
            if ma[lo:hi] != mb[lo:hi]: diffs.extend(o for o in range(lo, hi) if ma[o] != mb[o])
        for n2, (sg, o, t, sz) in check.SY.items():
            if sg == 0x1000 and n2 not in check.VOLATILE: region(0x10000 + o, 0x10000 + o + sz)
        region(0, 0x500); region(0x1ca30, 0x1ca30 + min(0x834, regs['SP'] - 0x160)); region(0x1d470, 0x80000); region(0xa0000, 0xc0000); names = collections.OrderedDict()
        drv = int.from_bytes(ma[0x10000 + check.SY['sound_driver'][1] + 2:][:2], 'little')*16; diffs = [o for o in diffs if not 0xb8a <= o - drv < 0xc9c]        # scratch variables and stack of S00.BIN
        far = lambda m: (lambda o: int.from_bytes(m[o:o+2], 'little')*16 + int.from_bytes(m[o+2:o+4], 'little'))(0x10000 + check.SY['load_dest_segment'][1])
        if far(ma) == far(mb): skip = skip | {'load_dest_segment', 'load_dest_offset'}     # the same address, but native pointers do not keep the segment
        for o in diffs:
            nm = check.name_of(o) if o < 0x5b000 else f'{o:05x}'; key = nm.split(' ')[-1].split('+')[0]
            if key not in skip: names.setdefault(key, []).append((nm, ma[o], mb[o]))
        army = names.get('army_mobs')
        if army and len(army) == 1 and army[0][0].endswith('army_mobs+d'):          # no army near (a state only the recorder makes): the original writes its strength through a leftover pointer
            k = next((k for k, l in names.items() if k != 'army_mobs' and len(l) == 1 and l[0][1] == army[0][2]), None)
            if k: del names[k], names['army_mobs']
        if names and name in ('tick_scene_animation', 'input_text_field', 'ask_riddle', 'town_input_loop') and ma[0x5c002] >= 0x10: return 'skip', []       # the recorder called it in a dungeon: tiles instead of a scene, blocks across the end of the segment. Real scenes have their pictures at 01xx-04xx
        h = lambda l, i: ' '.join('%02x' % x[i] for x in l[:8])
        for k, l in list(names.items())[:40 if verbose else 5]: bad.append(f'memory {l[0][0]}: original {h(l, 1)}, Windows {h(l, 2)}' + (f' ({len(l)} bytes)' if len(l) > 1 else ''))
        for what, x, y in (('DOS/BIOS call', a.calls, b.calls), ('port write', a.ports, b.ports)):
            if x != y: i = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y))); bad.append(f'{what} {i} of {len(x)}/{len(y)}: original {x[i:i+3]}, Windows {y[i:i+3]}')
        if 0 < len(bad) < 3 and 'memory 34bf:000d' in bad[0] and name in ('after_field_battle', 'resolve_field_battle', 'town_run_command') and not s.army_near(): return 'skip', []
        if bad and verbose: bad.append('entry: ' + ' '.join(f'{k}={v:04x}' for k, v in regs.items()))
        return ('bad' if bad else 'ok'), bad

_ck = None
def job(x):
    global _ck
    with check.slot('python'):
        addr, opt = x; name = check.FN[addr]['name']; p = f'{check.OUT}/f{addr:04x}.pkl'
        if check.BASEIMG is None: check.init()
        if not os.path.exists(p): return addr, collections.Counter(nocase=1), []
        _ck = _ck or PortChecker(); cs = pickle.load(open(p, 'rb')); c = collections.Counter(); msg = []
        for i in ([opt['c']] if opt['c'] is not None else range(min(len(cs), opt['n']))):
            try: st, bad = _ck.check(addr, cs[i], opt['v'])
            except Exception as e: import traceback; st, bad = 'bad', ['checker: ' + traceback.format_exc()[-500:]]; _ck = PortChecker()
            c[st] += 1
            if st == 'bad' and len(msg) < (3 if opt['v'] else 1): msg.append((i, bad))
            if st == 'none': break
        return addr, c, msg

def functions(names, opt):
    import multiprocessing as mp
    take = []
    for x in names:
        if re.fullmatch('[0-9a-f]+-[0-9a-f]+', x): lo, hi = (int(q, 16) for q in x.split('-')); take += [f for f in sorted(check.FN) if lo <= f <= hi]
        else: take.append(check.ADDR[x] if x in check.ADDR else int(x, 16))
    jobs = [(t, opt) for t in (take or sorted(check.FN))]; total = collections.Counter(); wrong = 0; none = []
    pool = mp.Pool(min(6, len(jobs)), quit_with_parent) if len(jobs) > 2 else None
    for addr, c, msg in (pool.imap_unordered(job, jobs) if pool else map(job, jobs)):
        total += c; wrong += c['bad'] > 0
        if c['none']: none.append(check.FN[addr]['name'])
        if c['bad'] or len(jobs) < 30: print(f'{"BAD" if c["bad"] else "ok "} {addr:04x} {check.FN[addr]["name"]} {dict(c)}', flush=True)
        for i, bad in msg: print(f'     call {i}'); [print('       ' + b) for b in bad]
    print(f'{total["ok"]} calls equal, {total["bad"]} different (in {wrong} functions), {total["skip"]} skipped; not callable from here: {" ".join(none)}'); return wrong

def sort(n, seed):
    """sort_draw_list (draw order, shop goods, map mobs) with made-up lists of 1 to 64 entries"""
    check.init(); addr = check.ADDR['sort_draw_list']; ck = PortChecker(); case = pickle.load(open(f'{check.OUT}/f{addr:04x}.pkl', 'rb'))[0]; rnd = random.Random(seed); count = collections.Counter()
    at, stock = (check.SY[k][0]*16 + check.SY[k][1] for k in ('draw_list_count', 'shop_stock')); load = ck.load; read = lambda m: [int.from_bytes(m.uc.mem_read(stock + 2*k, 2), 'little') for k in range(len(words))]
    def with_list(m, c): load(m, c); m.uc.mem_write(at, (len(words) - 1).to_bytes(2, 'little')); m.uc.mem_write(stock, b''.join(w.to_bytes(2, 'little') for w in words))
    ck.load = with_list
    for i in range(n):
        low, high = rnd.choice(((2, 2), (3, 256), (256, 3), (1, 256), (256, 1), (256, 256))); words = [rnd.randrange(high) << 8 | rnd.randrange(low) for _ in range(i % 64 + 1)]
        if i % 5 == 1: words.sort()
        if i % 5 == 2: words.sort(reverse=True)
        st, bad = ck.check(addr, case); count[st] += 1; got = read(ck.b); count['same list'] += got == read(ck.a)
        count['fully sorted'] += got == sorted(words, key=lambda w: (w & 255, -(w >> 8))); count['with equal entries'] += len(set(words)) < len(words); count['changed'] += got != words
        if bad and count['bad'] < 4: print(words, bad)
    print('sort_draw_list:', dict(count)); return count['ok'] != n

# ---- the sound drivers
def drivers(kind, n, seed):
    import check_driver as D
    from check_driver import CODE, BANK, GAME, unpack
    class NativeDriver:
        """like check_driver.Driver, but with the driver of the Windows build. Of the driver file it uses the data only"""
        def __init__(s, image, devices, bank=b''):
            s.dev = devices; s.log = []; s.min_sp = 0x8000; s.depth = 0; s.limit = 0; s.vector = 0xf0001234; s.fault = None
            s.hooks = Hooks(IN(s.inp), OUT(s.out), POLL(lambda: 0), POLL(lambda: 0), INT(lambda n, r: 0)); s.uc = Memory(dll().check_start(0x1000, C.byref(s.hooks)))
            s.uc.mem_write(0, bytes(0x100000)); s.uc.mem_write(CODE*16, bytes(image)); s.uc.mem_write(BANK*16, bytes(bank))
        def inp(s, port): v = s.dev.read(port, 1); s.log.append(('in', port, 1, v)); return v & 255
        def out(s, port, v, sz): s.log.append(('out', port, sz, v & (1 << 8*sz)-1)); s.dev.write(port, v)
        def call(s, offset, regs):
            s.log.clear(); s.fault = None; o = getattr(s, 'original', None)
            if o and o.fault and o.fault[0] == 'does not return': s.fault = o.fault; return dict(AX=0, CF=0, fault=s.fault)     # a made-up song with an endless loop; the same loop here would never be cut off
            r = dict(AX=0, BX=0, CX=0, DX=0, SI=0x1111, DI=0x2222, BP=0x3333, DS=0x4444, ES=0x5555); r.update(regs); q = Regs(**r); code = dll().check_driver(CODE*16 + offset, C.byref(q))
            s.fault = ('interrupt', 0) if code else None; return dict(AX=q.AX, CF=q.FL & 1, fault=s.fault)
        def mem(s, a, b): return s.uc.mem_read(CODE*16+a, b-a)
        def poke(s, a, v): s.uc.mem_write(CODE*16+a, bytes([v]))
    rd = lambda f: open(GAME + 'PACS/' + f, 'rb').read(); original = D.Driver.call
    def call(self, offset, regs):                                    # only what the callers can see of the native driver
        r = original(self, offset, regs); self.log[:] = [e for e in self.log if e[0] != 'write']; return {k: r[k] for k in (('AX', 'CF', 'fault') if kind == 's00' else ('CF', 'fault'))}
    D.Driver.call = call
    if kind == 'r42':
        class SpeakerPair(D.Pair):
            def __init__(s, org, new, devices, data, bank=b'', carry=False): super().__init__(org, org, devices, data, bank, carry); s.d[1] = NativeDriver(org, devices(), bank); s.d[1].call = lambda o, r, c=s.d[1].call: {k: v for k, v in c(o, r).items() if k != 'AX'}
        D.Pair = SpeakerPair; return D.speaker('R42.BIN', rd('R42.BIN'), None, n, seed) + D.speaker('R41.PAC', unpack(rd('R41.PAC')), None, n, seed)
    import check_s00 as S
    class Skip(Exception): pass
    class NativePair(S.SPair):
        def __init__(s, org, new, faults=(), bank=b''): super().__init__(org, org, faults, bank); s.d[1] = NativeDriver(org, S.Ports(faults), bank); s.d[1].original = s.d[0]; s.faults(*faults)
        def irq(s, regs): pass                                      # only the Sound Blaster has one
        def faults(s, *f): super().faults(*f, 'no sb')                # no Sound Blaster on either side
    S.SPair = NativePair; return S.main(rd('S00.BIN'), n, seed)

if __name__ == '__main__':
    a = sys.argv[1:]; val = lambda k, d: int(a[a.index(k)+1]) if k in a else d; names = [x for i, x in enumerate(a[1:], 1) if x[0] != '-' and a[i-1] not in ('-n', '-s', '-c')]
    if not a or a[0] in ('-h', '--help'): sys.exit(__doc__)
    if a[0] == 'functions': bad = functions(names, dict(n=val('-n', 90), c=val('-c', None), v='-v' in a))
    elif a[0] == 'sort': bad = sort(val('-n', 3000), val('-s', 1))
    else:
        with check.slot('python'): bad = drivers(a[0], val('-n', 20000), val('-s', 1))
    print('OK' if not bad else 'DIFFERENT'); sys.exit(bad != 0)
