#!/usr/bin/env python3
"""Compares functions of the C rebuild with the original code: same recorded input (build/cases), then memory, results, port and DOS calls.

  python scripts/check.py 2a10                 one function (address or name), all recorded calls
  python scripts/check.py 6f00-7a00            all ported functions of an address range
  python scripts/check.py all
  -v        more differences and the call sequence of the C code      -n N  at most N recorded calls per function
  -o DIR    use the TEST.EXE of this build directory (scripts/build.py -o DIR)
  -c I      only recorded call number I                                --deep  called functions run in C too (default: in the original)
A called function that is not ported yet, and by default every called function, runs in the original code on the same memory."""
import sys, os, json, pickle, zlib, collections, re, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from machine import *
OUT = ROOT + '/build/cases'; BLD = ROOT + '/' + (sys.argv[sys.argv.index('-o')+1] if '-o' in sys.argv else os.environ.get('CHECK_BUILD', 'build/leggo')); os.environ['CHECK_BUILD'] = BLD[len(ROOT)+1:]; PG = 4096
ABI = json.load(open(ROOT + '/src/leggo/abi.json')); FN = {int(k, 16): v for k, v in ABI['funcs'].items()}; ADDR = {v['name']: k for k, v in FN.items()}; SY = ABI['symbols']
LOOPS = {0x13c7:0, 0x1f3c:1, 0x1b79:2, 0x1997:3, 0x951f:4, 0x96d2:5, 0x986f:6, 0xb882:7, 0xb88e:8, 0x19d2:None}      # number: AT_... of restart_at()
PLACE = {v: k for k, v in LOOPS.items() if v is not None}
CODEV = 0x8000                                             # segment where the C code is placed
SETREG = {'draw_sky_body': {'SI': 0x4d80}, }                # registers that are constant in all callers and so no argument of the C function (WORK_SUN)
DEEP = {'run_spell_mixing_screen'}                         # its exit routine drops the caller's return address in the original: called functions run in C
VOLATILE = {'bios_tick_divider', 'tick_countdown', 'timer_tick_busy', 'message_timer_x'}
IGN = {}
p = ROOT + '/scripts/check_ignore.txt'                     # function  variable  reason; !REG=hex leaves out the calls with this register, ! all
if os.path.exists(p):
    for l in open(p):
        if l.strip() and l[0] != '#': q = l.split(None, 2); IGN.setdefault(q[0], set()).add(q[1])
BASEIMG = None; ENTRY = {}

def name_of(lin):
    if 0x1000*16 <= lin < 0x1ca30: seg = 0x1000
    else: seg = max([int(k, 16) for k in ABI['segs'] if int(k, 16)*16 <= lin] or [0])
    o = lin - seg*16; best = None
    for n, (s, so, t, sz) in SY.items():
        if s == seg and so <= o < so + max(sz, 1) and (best is None or so >= best[1]): best = (n, so)
    if seg == 0x5957 and o > 0x1be3: return f'{lin:05x}'
    return f'{seg:04x}:{o:04x}' + (f' {best[0]}+{o-best[1]:x}' if best else '')

class Rebuilt:
    def __init__(s):
        s.syms = {}; seg = {}
        for l in open(BLD + '/TEST.MAP', encoding='latin1'):
            m = re.match(r'\s*([0-9A-F]{5})H ([0-9A-F]{5})H ([0-9A-F]{5})H (\S+)\s+(\S+)', l)
            if m: seg.setdefault(m[4], (int(m[1], 16), int(m[3], 16)))
            m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle|Abs)?\s*(\S+)\s*$', l)
            if m: s.syms[m[3]] = (int(m[1], 16), int(m[2], 16))
        s1 = seg['S1000'][0] >> 4; d = seg['S1CA3'][0] >> 4; cb = seg['CODEB'][0] >> 4; front = seg['S1000'][0] + 15 >> 4
        def of(v):
            if v < s1: return CODEV + v
            if v < d: return 0x1000 + v - s1
            if v < cb: return 0x1ca3 + v - d
            return CODEV + front + v - cb
        s.of = of; img, rel, h = load_exe(BLD + '/TEST.EXE', 0, of); s.ss = of(h['ss']); s.sp = h['sp']; n = seg['S1000'][0]
        s.parts = [(CODEV*16, bytes(img[:n])), ((CODEV + front)*16, bytes(img[cb*16:]))]
        assert (CODEV + front)*16 + len(img) - cb*16 < 0xa0000, 'C code too large for the test machine'
        s.addr = {}
        stubs = set(open(BLD + '/stubs.txt').read().split())
        for n, (sg, o) in s.syms.items():
            if n[1:] in ADDR and n[0] == '_': s.addr[n[1:]] = (of(sg)*16 + o, n[1:] in stubs)
        sg, o = s.syms['_restart_at']; s.restart = of(sg)*16 + o

class Checker:
    def __init__(s, deep=False):
        s.deep = deep; s.a = Machine(); s.b = Machine(); s.a.tick_limit = s.b.tick_limit = 4000; s.rb = Rebuilt(); s.cur = None
        for m in (s.a, s.b):
            for a in LOOPS: m.uc.hook_add(UC_HOOK_CODE, s.loop, m, 0x10000 + a, 0x10000 + a)
            m.uc.hook_add(UC_HOOK_CODE, s.present, m, 0x160b1, 0x160b1); m.log_ports = True; m.near_ret = True
        s.at = {}
        for n, (a, st) in s.rb.addr.items(): s.at[a] = n; s.b.uc.hook_add(UC_HOOK_CODE, s.enter, None, a, a)
        s.b.uc.hook_add(UC_HOOK_CODE, lambda u, a, z, d: s.b.halt(('goto', PLACE.get(s.b.rd(s.b.get('SS'), s.b.get('SP')+4), '?'))), None, s.rb.restart, s.rb.restart)
    def loop(s, uc, a, z, m):
        a -= 0x10000
        if m.first == a: m.first = None; return
        if s.cur in LOOPS and a == s.cur: return
        m.halt(('goto', a))
    def present(s, uc, a, z, m):
        m.presents += 1
        if s.cur in LOOPS and m.presents == 2: m.halt(('presented',))
    def enter(s, uc, a, z, d):
        if s.root == a: s.root = None; return
        n = s.at[a]
        if ADDR[n] in LOOPS and not s.b.first_c: s.b.halt(('goto', ADDR[n])); return
        if (s.deep or FN[s.cur]['name'] in DEEP) and not s.rb.addr[n][1]:
            if n == 'present_screen': s.present(uc, a, z, s.b)
            return
        s.b.halt(('call', n))
    def army_near(s):
        """find_nearby_army at the entry. Without an army (a state only the recorder makes) the original writes its strength through a leftover pointer"""
        g = lambda o: int.from_bytes(bytes((s.pages[q & ~(PG-1)][q & PG-1] if q & ~(PG-1) in s.pages else BASEIMG[q]) for q in (DS*16 + o, DS*16 + o + 1)), 'little')
        x, y, tx, ty = (g(0x378 + 2*i) for i in range(4)); at = SY['army_mobs'][1]
        return (x, y) != (tx, ty) and any(not g(at + 24*i + 13) & 0x80 and abs(g(at + 24*i) - x) + abs(g(at + 24*i + 2) - y) < 3 for i in range(8))
    def load(s, m, case):
        regs, pages, video, saved = case
        mem = bytearray(BASEIMG); 
        for o, b in s.pages.items(): mem[o:o+PG] = b
        mem[0x10004] = 0xf4
        m.uc.mem_write(0, bytes(mem[:0xf0000])); m.uc.ctl_flush_tb(); m.irq = []; m.files = {}; m.nexth = 5; m.saved = {k: bytearray(v) for k, v in saved.items()}; m.ports = []; m.calls = []; m.reads = 0; m.ticks = 0; m.free = 0x7400; m.presents = 0; m.isr = 0; m.toggle = 0; m.mouse = [0, 0, 0]
        m.first_c = False; rng = random.Random(len(s.pages)*7 + regs['SP'] + regs['DI']); plan = [(rng.randrange(320), rng.randrange(200), rng.choice([1, 1, 2]), rng.choice([0, 0, 0x1c, 0x39, 0x02, 0x15, 0x31, 0x01, 0x1e])) for _ in range(40)]
        def script(m, tick):
            x, y, b, k = plan[tick // 8 % 40]
            if tick % 8 == 4:
                if k: m.wr(0x1000, 0x670, k, 1)
                else: m.mouse[:] = [x, y, b]
            elif tick % 8 == 7: m.mouse[2] = 0
        m.script = script
    def run_original(s, m, sp):
        """until the function returns; the caller has put 0004 on the stack"""
        while True:
            r = m.run(3_000_000)
            if r[0] == 'ret': return r
            return r
    def result(s, m, f):
        out = []
        for reg, fn, sz in f['ret']:
            reg = reg.split('+')[0]
            if reg in FLAG: v = m.uc.reg_read(UC_X86_REG_EFLAGS) >> FLAG[reg] & 1
            elif ':' in reg: v = m.get(reg[:2]) << 16 | m.get(reg[3:])
            else: v = m.get(reg)
            out.append(v & ((1 << 8*sz) - 1))
        return out
    @staticmethod
    def cret(f):
        n = sum(x[2] for x in f['ret']); return n, n > 4 or n == 3
    def call_original(s, name):
        """the C code calls a function: run it in the original on the same memory"""
        b = s.b; f = FN[ADDR[name]]; keep = b.regs(); ss, sp = keep['SS'], keep['SP']; o = sp + 4; n, big = s.cret(f); hid = None
        if big: hid = (b.rd(ss, o+2), b.rd(ss, o)); o += 4
        en = ENTRY.get(ADDR[name], {}); rg = {'DS': en.get('DS', DS), 'ES': en.get('ES', DS), 'AX': 0, 'BX': 0, 'CX': 0, 'DX': 0, 'SI': 0, 'DI': 0, 'BP': 0}; half = {}; st = {}; vals = []; fl = 0x202
        for reg, pn, sz, d in f['args']:
            k = 4 if sz > 2 else 2; v = b.rd(ss, o, k) & ((1 << 8*sz) - 1); o += k; vals.append(v)
            if ':' in reg: rg[reg[:2]] = v >> 16; rg[reg[3:]] = v & 0xffff
            elif reg[0] == 's' and reg[1:].isdigit(): st[int(reg[1:])] = v
            elif reg in ('AL','BL','CL','DL','AH','BH','CH','DH'): half[reg] = v
            elif reg in FLAG: fl |= (v != 0) << FLAG[reg]
            else: rg[reg] = v
        rg.update(SETREG.get(name, {}))
        for h, v in half.items():
            r = h[0] + 'X'; rg[r] = rg[r] & 0xff00 | v if h[1] == 'L' else rg[r] & 0xff | v << 8
        s.trace.append((name, vals))
        b.setregs(rg); b.set('SS', SS0); b.set('SP', s.osp); b.wr(SS0, s.osp, 4)
        for k, v in st.items(): b.wr(SS0, s.osp + k, v)
        b.set('CS', 0x1000); b.set('IP', ADDR[name]); b.first = ADDR[name] if ADDR[name] in LOOPS else None; b.uc.reg_write(UC_X86_REG_EFLAGS, fl)
        r = s.run_original(b, s.osp)
        if b.get('CS') == 0x1000 and b.get('IP') in (4, 5) and r[0] != 'goto' and r[0] != 'presented': pass
        else: return r
        res = s.result(b, f); b.setregs(keep); b.uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        raw = b''.join(v.to_bytes(x[2], 'little') for v, x in zip(res, f['ret']))
        if big: b.uc.mem_write(hid[0]*16 + hid[1], raw); b.set('AX', hid[1]); b.set('DX', hid[0])
        elif raw:
            v = int.from_bytes(raw, 'little'); b.set('AX', v & 0xffff | (0xcc00 if len(raw) == 1 else 0))
            if len(raw) > 2: b.set('DX', v >> 16)
        b.set('IP', b.rd(ss, sp)); b.set('CS', b.rd(ss, sp+2)); b.set('SP', sp + 4); return None
    def check(s, addr, case, verbose=False):
        s.cur = addr; f = FN[addr]; name = f['name']; s.pages = pickle.loads(zlib.decompress(case[1])); regs = dict(case[0]); s.trace = []
        if any(q == '!' or q[0] == '!' and '=' in q and regs[q[1:3]] == int(q[4:], 16) for q in IGN.get(name, ())): return 'skip', []
        a, b = s.a, s.b; s.load(a, case); s.load(b, case)
        # original
        a.setregs(regs); a.set('IP', addr); a.wr(regs['SS'], regs['SP'], 4); a.uc.reg_write(UC_X86_REG_EFLAGS, 0x202 | regs['FL'] & 0xd5); a.first = addr if addr in LOOPS else None
        s.b.uc.mem_write(0, bytes(a.uc.mem_read(0, 0xf0000))); s.b.uc.ctl_flush_tb()
        ra = s.run_original(a, regs['SP']); resa = s.result(a, f)
        if ra[0] in ('limit', 'error', 'badmem', 'int', 'dos', 'trap'): return 'skip', [f'original: {ra}']
        # C
        for o, d in s.rb.parts: b.uc.mem_write(o, d)
        b.uc.mem_write(0x12563, b'\x90\x90'); b.uc.ctl_flush_tb()      # timer_tick_update works on the C stack too
        s.osp = (regs['SP'] - 0x20) & 0xfffe; b.isr_stack = (SS0, s.osp)
        ea, stub = s.rb.addr[name]; s.root = ea; sp = s.rb.sp; ss = s.rb.ss; args = []
        for reg, pn, sz, d in f['args']:
            if ':' in reg: args.append((regs[reg[3:]], regs[reg[:2]]))
            elif reg[0] == 's' and reg[1:].isdigit(): args.append((a_stack(s, case, int(reg[1:])),))
            elif reg in ('AL','BL','CL','DL'): args.append((regs[reg[0]+'X'] & 0xff,))
            elif reg in ('AH','BH','CH','DH'): args.append((regs[reg[0]+'X'] >> 8,))
            elif reg in FLAG: args.append((regs['FL'] >> FLAG[reg] & 1,))
            elif sz == 1: args.append((regs[reg] & 0xff,))
            else: args.append((regs[reg],))
        words = [w for x in args for w in x]; n, big = s.cret(f)
        if big: sp -= 16; hid = sp; words = [hid, ss] + words
        for w in reversed(words): sp -= 2; b.wr(ss, sp, w)
        sp -= 2; b.wr(ss, sp, RETSEG); sp -= 2; b.wr(ss, sp, RETOFF)
        c = [k for k, v in s.at.items() if v == name][0]
        csy = s.rb.syms['_' + name]; b.setregs({'AX':0xdead,'BX':0xbeef,'CX':0xdead,'DX':0xbeef,'SI':0x5555,'DI':0x5555,'BP':0x5555,'DS':DS,'ES':0xf200,'SS':ss,'SP':sp,'CS':s.rb.of(csy[0]),'IP':csy[1]}); b.uc.reg_write(UC_X86_REG_EFLAGS, 0x202); b.first = None
        while True:
            rb = b.run(3_000_000)
            if rb[0] == 'call':
                rb = s.call_original(rb[1])
                if rb is None: continue
            break
        bad = []
        if name == 'wait_ticks_and_seed_shop_rng' and regs['AX'] >> 8: return 'skip', []      # fell through from 0179: that call is checked there
        if ra != rb: bad.append(f'end: original {ra[0]} {fn(ra)}, C {rb[0]} {fn(rb)}')
        if ra[0] == 'ret' and rb[0] == 'ret':
            if big: raw = bytes(b.uc.mem_read(ss*16 + hid, n))
            else: raw = struct.pack('<HH', b.get('AX'), b.get('DX'))
            k = 0
            for (reg, fnm, sz), v in zip(f['ret'], resa):
                w = int.from_bytes(raw[k:k+sz], 'little'); k += sz
                if v != w and ('=' + (fnm or 'result')) not in IGN.get(name, ()): bad.append(f'result {fnm or ""}[{reg}]: original {v:x}, C {w:x}')
            if b.get('SI') != 0x5555 or b.get('DI') != 0x5555 or b.get('BP') != 0x5555 or b.get('SP') != sp + 4: bad.append('C code destroyed SI/DI/BP/SP')
        ma = bytes(a.uc.mem_read(0, 0xc0000)); mb = bytes(b.uc.mem_read(0, 0xc0000)); ign = IGN.get(name, set()) | IGN.get('*', set()); diffs = []
        def region(lo, hi, var=None):
            if ma[lo:hi] == mb[lo:hi]: return
            for o in range(lo, hi):
                if ma[o] != mb[o]: diffs.append(o)
        for n2, (sg, o, t, sz) in SY.items():
            if sg == 0x1000 and n2 not in VOLATILE: region(0x10000 + o, 0x10000 + o + sz)
        region(0, 0x500); region(0x1ca30, 0x1ca30 + min(0x834, regs['SP'] - 0x160)); region(0x1d470, 0x80000); region(0xa0000, 0xc0000)
        names = collections.OrderedDict()
        for o in diffs:
            nm = name_of(o) if o < 0x5b000 else f'{o:05x}'; key = nm.split(' ')[-1].split('+')[0]
            if key in ign: continue
            names.setdefault(key, []).append((nm, ma[o], mb[o]))
        for k, l in list(names.items())[:40 if verbose else 5]: bad.append(f'memory {l[0][0]}: original {" ".join("%02x" % x[1] for x in l[:8])}, C {" ".join("%02x" % x[2] for x in l[:8])}' + (f' ({len(l)} bytes)' if len(l) > 1 else ''))
        if a.calls != b.calls: i = next((i for i, (x, y) in enumerate(zip(a.calls, b.calls)) if x != y), min(len(a.calls), len(b.calls))); bad.append(f'DOS/BIOS call {i}: original {a.calls[i:i+2]}, C {b.calls[i:i+2]}')
        if a.ports != b.ports: i = next((i for i, (x, y) in enumerate(zip(a.ports, b.ports)) if x != y), min(len(a.ports), len(b.ports))); bad.append(f'port write {i}: original {a.ports[i:i+3]}, C {b.ports[i:i+3]}')
        if 0 < len(bad) < 3 and 'memory 34bf:000d' in bad[0] and name in ('after_field_battle', 'resolve_field_battle', 'town_run_command') and not s.army_near(): return 'skip', []
        if bad and verbose:
            bad.append('entry: ' + ' '.join(f'{k}={v:04x}' for k, v in regs.items())); bad.append('calls from C: ' + '; '.join(f'{n}({",".join("%x" % v for v in vs)})' for n, vs in s.trace[:60]))
        return ('bad' if bad else 'ok'), bad
def fn(r): return FN[r[1]]['name'] if r[0] == 'goto' and r[1] in FN else ' '.join(map(str, r[1:]))
def a_stack(s, case, k):
    r = case[0]; o = r['SS']*16 + r['SP'] + k; pg = o & ~(PG-1)
    g = lambda q: s.pages[q & ~(PG-1)][q & (PG-1)] if (q & ~(PG-1)) in s.pages else BASEIMG[q]
    return g(o) | g(o+1) << 8

def init():
    global BASEIMG, ENTRY
    BASEIMG = open(OUT + '/base.bin', 'rb').read(); BASEIMG += bytes(0x100000 - len(BASEIMG)); p = OUT + '/entry.json'
    if os.path.exists(p): ENTRY = {int(k): v for k, v in json.load(open(p)).items()}
def make_entry():
    """usual DS and ES at the entry of each function"""
    e = {}
    for a in FN:
        p = f'{OUT}/f{a:04x}.pkl'
        if os.path.exists(p):
            c = pickle.load(open(p, 'rb')); e[a] = {r: collections.Counter(x[0][r] for x in c).most_common(1)[0][0] for r in ('DS', 'ES')}
    json.dump(e, open(OUT + '/entry.json', 'w'))
_CK = {}
def job(x):
    with slot('python'): return job_now(x)
def job_now(x):
    addr, opt = x; init()
    if opt['deep'] not in _CK: _CK[opt['deep']] = Checker(opt['deep'])
    ck = _CK[opt['deep']]; n = FN[addr]['name']; p = f'{OUT}/f{addr:04x}.pkl'
    if n not in ck.rb.addr or ck.rb.addr[n][1]: return addr, 'stub', 0, 0, [], 0
    if not os.path.exists(p): return addr, 'nocase', 0, 0, [], 0
    cs = pickle.load(open(p, 'rb')); idx = range(len(cs)); idx = [opt['c']] if opt['c'] is not None else list(idx)[:opt['n']]
    good = tot = skip = 0; msg = []
    for i in idx:
        try: st, bad = ck.check(addr, cs[i], opt['v'])
        except Exception as e:
            import traceback; st, bad = 'bad', ['checker: ' + repr(e), traceback.format_exc()[-300:]]; _CK.clear(); ck = _CK[opt['deep']] = Checker(opt['deep'])
        if st == 'skip': skip += 1; continue
        tot += 1; good += st == 'ok'
        if bad and len(msg) < (3 if opt['v'] else 1): msg.append((i, cs[i][2], bad))
    return addr, 'ok' if good == tot else 'BAD', good, tot, msg, skip

if __name__ == '__main__':
    import multiprocessing as mp
    a = sys.argv[1:]; val = lambda k, d: int(a[a.index(k)+1]) if k in a else d
    opt = dict(v='-v' in a, n=val('-n', 90), c=val('-c', None), deep='--deep' in a); take = []; skip = False
    for x in a:
        if skip: skip = False; continue
        if x in ('-n', '-c', '-o'): skip = True; continue
        if x[0] == '-': continue
        if x == 'all': take += sorted(FN)
        elif re.fullmatch('[0-9a-f]+-[0-9a-f]+', x): lo, hi = (int(q, 16) for q in x.split('-')); take += [f for f in sorted(FN) if lo <= f <= hi]
        elif x in ADDR: take.append(ADDR[x])
        elif re.fullmatch('[0-9a-f]+', x) and int(x, 16) in FN: take.append(int(x, 16))
        else: print('unknown', x)
    if not os.path.exists(OUT + '/entry.json'): init(); make_entry()
    c = collections.Counter(); jobs = [(t, opt) for t in take]
    if len(jobs) > 2: pool = mp.Pool(min(6, len(jobs)), quit_with_parent); it = pool.imap_unordered(job, jobs)
    else: it = map(job, jobs)
    non = []
    good = calls = skipped = 0
    for addr, st, g, t, msg, sk in it:
        good += g; calls += t; skipped += sk
        c[st] += 1
        if st == 'nocase' or (st == 'ok' and t == 0): non.append(FN[addr]['name'])
        if st in ('ok', 'BAD') and (st == 'BAD' or len(jobs) < 30): print(f'{st:4} {addr:04x} {FN[addr]["name"]} {g}/{t}')
        elif len(jobs) >= 30: print(f'{sum(c.values())} of {len(jobs)} ({addr:04x})', file=sys.stderr, flush=True)
        for i, vid, bad in msg: print(f'     call {i} (video {vid})'); [print('       ' + b) for b in bad]
    print(f'{good} of {calls} calls equal, {skipped} skipped (no return within 4000 ticks, or excluded in check_ignore.txt)')
    print(dict(c), ('no recorded call: ' + ' '.join(non)) if non else '')
