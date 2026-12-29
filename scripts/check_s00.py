"""The part of check_driver.py for S00.BIN: models of the devices, and calls with all music banks of the game and a sample bank made here."""
import random, re, struct
from check_driver import Driver, Pair, UcError, UC_X86_REG_EFLAGS, R, Watch, CODE, STACK, BANK, RET, REGS, GAME, unpack, speaker
from machine import UC_HOOK_CODE
SCRATCH = (0x0b8a, 0x0c9c)                                      # scratch variables and the stack of the driver
DATA = [(0xfa, 0xfc), (0x604, SCRATCH[0]), (SCRATCH[1], 0xcb0), (0x1419, 0x1666), (0x1fb6, 0x220c), (0x2964, 0x2a03)]
BUSY, PENDING, ACTIVE, SB_ACTIVE, IRQ_SAVED = 0xc9c, 0xc9d, 0xfa, 0x2968, 0x2964
OLD_VECTOR = 0xf0001234
LIMIT = 1_000_000                                               # instructions of one call with a made-up song in the original: more = endless loop. (A tempo of a few
                                                                # microseconds means 24000 rounds in one tick)
ADLIB, BLASTER, ROLAND, CHANGE = 1, 2, 4, 0x80

class Ports:
    """AdLib, MPU-401, Sound Blaster and interrupt controller. faults: names of things that do not work. Both sides get equal answers for
    equal accesses, since all is counted by accesses"""
    def __init__(s, faults=()): s.faults = set(faults); s.reg = 0; s.t1 = None; s.mpu = [0x12]; s.sb = []; s.n = 0; s.pic = 0xb8; s.uart = False
    def read(s, port, sz):
        s.n += 1; f = s.faults
        if port == 0x388:
            if 'no opl' in f: return 0xff
            if 'dead opl' in f: return 6
            if s.t1 is None: return 6
            s.t1 += 1; return 0xc6 if s.t1 > 60 else 6
        if port == 0x331:
            if 'no mpu' in f: return 0xff
            busy = 'busy mpu' in f and s.n % 7 != 0 or 'stuck mpu' in f
            return (0 if s.mpu else 0x80) | (0x40 if busy else 0) | 0x3f
        if port == 0x330: return s.mpu.pop(0) if s.mpu else 0xff
        if port == 0x22e: return 0x80 if s.sb and 'no sb' not in f else 0x7f
        if port == 0x22a: return s.sb.pop(0) if s.sb else 0xff
        if port == 0x22c: return 0xff if 'stuck sb' in f or 'busy sb' in f and s.n % 5 != 0 else 0x7f
        if port == 0x21: return s.pic
        return 0xff
    def write(s, port, v):
        if port == 0x388: s.reg = v
        elif port == 0x389 and s.reg == 4: s.t1 = 0 if v & 1 and not v & 0x80 else None
        elif port == 0x331:
            if 'no ack' not in s.faults: s.mpu.append(0xfe)
        elif port == 0x226 and v == 0: s.sb = [0x11, 0xaa]
        elif port == 0x21: s.pic = v & 0xff

class SDriver(Driver):
    """with INT 21h, the interrupt of the Sound Blaster, and the use of the stack of the driver"""
    def __init__(s, *a): super().__init__(*a); s.vector = OLD_VECTOR; s.depth = 0; s.fill()
    def fill(s): s.uc.mem_write(CODE*16+0xb9d, b'\xa5'*(0xc9a-0xb9d))
    def on_int(s, uc, n, d):
        ax = uc.reg_read(R['AX']) & 0xffff
        if n != 0x21 or ax not in (0x250f, 0x350f): return super().on_int(uc, n, d)
        s.log.append(('int', ax, 2, 0))
        if ax >> 8 == 0x35: uc.reg_write(R['ES'], s.vector >> 16); uc.reg_write(R['BX'], s.vector & 0xffff)
        else: s.vector = uc.reg_read(R['DS']) << 16 | uc.reg_read(R['DX']) & 0xffff; s.log.append(('vector', CODE if s.vector >> 16 == CODE else s.vector, 4, 0))
    def call(s, offset, regs):
        r = super().call(offset, regs); m = s.mem(0xb9d, 0xc9a); i = next((i for i, x in enumerate(m) if x != 0xa5), len(m)); s.depth = max(s.depth, 0xc9a-0xb9d-i); s.fill(); return r
    def irq(s, regs):
        uc = s.uc; s.log.clear(); s.fault = None; r = dict(regs, SS=STACK, SP=0x8000-6)
        for k, v in r.items(): uc.reg_write(R[k], v)
        uc.mem_write(STACK*16+0x8000-6, struct.pack('<3H', 0, RET, 0x246)); uc.reg_write(UC_X86_REG_EFLAGS, 2); uc.reg_write(R['CS'], s.vector >> 16); uc.reg_write(R['IP'], s.vector & 0xffff)
        try: Watch.start(uc, (s.vector >> 16)*16 + (s.vector & 0xffff), 5_000_000)
        except UcError as e: s.fault = ('error', str(e))
        return {**{k: uc.reg_read(R[k]) & 0xffff for k in REGS}, 'CF': uc.reg_read(UC_X86_REG_EFLAGS) & 1, 'fault': s.fault}

class Stopped(Exception): pass

class SPair(Pair):
    def __init__(s, org, new, faults=(), bank=b''):
        super().__init__(org, new, lambda: Ports(faults), DATA, bank, True); s.d = [SDriver(i, Ports(faults), bank) for i in (org, new)]
    def faults(s, *f):
        for d in s.d: d.dev.faults = set(f)
    def call(s, offset=0, **regs):
        """Made-up songs can stop the original with a division overflow, or never let it return. The rebuilt driver has to do the same, after the
        same port accesses; registers and data are those of the middle of the work then"""
        bad = s.bad; s.bad = 3
        try: r = super().call(offset, **regs); new = s.bad - 3
        except RuntimeError:
            a, b = s.d[0], s.d[1]; n = min(len(a.log), len(b.log)); same = a.fault[0] == (b.fault or [0])[0] and a.log[:n] == b.log[:n] and (a.fault[0] != 'interrupt' or len(a.log) == len(b.log))
            s.bad = bad + (not same); raise Stopped(a.fault)
        s.bad = bad + new
        if new and bad < 3: print('DIFFERENCE in call', s.calls, s.trace[-3:]); print('  ' + '\n  '.join(s.what))
        return r
    def irq(s, regs):
        call = [d.call for d in s.d]
        for d in s.d: d.call = lambda offset, r, d=d: d.irq(r)
        try: return s.call(0xffff, **regs)
        finally:
            for d, c in zip(s.d, call): del d.call

def sample_bank(rnd, org):
    """word number of effects, word offset of the sample list, from +4 for each effect: word script, byte has a song, byte pitch"""
    rate = lambda code: struct.unpack_from('<H', org, 0x29b8 + code - 0x20)[0]
    notes = [c for c in range(0x20, 0x60) if 200 <= rate(c) <= 0xf000]; n = 12; samples = 8; b = bytearray(4 + n*4); at = []
    for e in range(n):
        at.append(len(b)); s = bytearray([2, rnd.randrange(1, 4), 0, rnd.randrange(1, 5), 7, rnd.randrange(samples)])
        for _ in range(rnd.randrange(3, 14)):
            k = rnd.randrange(8)
            if k < 3: s.append(rnd.choice(notes))
            elif k == 3: s += bytes([1])
            elif k == 4: s += bytes([6]) + struct.pack('<H', rnd.randrange(3000, 20000)) + bytes([rnd.randrange(12), rnd.randrange(256)])
            elif k == 5: s += bytes([7, rnd.randrange(samples+1)])
            elif k == 6 and e >= 4: s += bytes([4, rnd.choice([0, 1, 2, 3, n, 0xff])])          # n and FFh: outside, ignored
            else: s += bytes([8, 0, rnd.randrange(6), 2, rnd.randrange(4)])
        s += bytes([1, 3 if e >= 4 and e % 2 else 5]); b += s                                   # with a rest before the loop
    struct.pack_into('<2H', b, 0, n, len(b))
    for e in range(n): struct.pack_into('<HBb', b, 4 + e*4, at[e], rnd.randrange(2), rnd.randrange(-128, 128))
    for i in range(samples+1): b += struct.pack('<3H', rnd.randrange(16), rnd.choice([0x100, 0xf00, 0xfff, 0x1ff0, 0x1000-BANK % 0x1000 - 1]), [1, 100, 4000, 0xffff, 0, 0x8000, 17, 60000, 16][i])
    return bytes(b)

def varlen(v):
    b = [v & 127]
    while v > 127: v >>= 7; b.insert(0, v & 127 | 128)
    return bytes(b)

def midi_song(rnd, tracks, size, rhythm):
    """a MIDI file with everything that the driver knows, also what the songs of the game do not use"""
    division = rnd.choice([0, 1, 96, 192, 480]) if rnd.random() < .3 else 192; out = b'MThd' + struct.pack('>IHHH', 6, tracks > 1, tracks, division); r = rnd.randrange
    for t in range(tracks):
        b = bytearray(varlen(r(50))); last = None
        while len(b) < size:
            x = rnd.random(); voice = r(11) if rnd.random() < .95 else r(16)
            if x < .8:
                kind = rnd.choice([0x80, 0x90, 0x90, 0x90, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0]); status = kind | voice
                if status != last: b.append(status)
                last = status; b.append(r(128)); b += b'' if kind in (0xc0, 0xd0) else bytes([rnd.choice([0, r(128)])])
            else:
                last = None
                if x < .83: b += bytes([0xff, 0x51, 3]) + struct.pack('>I', rnd.choice([r(100000, 1500000), r(1000)]))[1:]
                elif x < .85: d = bytes(r(128) for _ in range(rnd.choice([1, 5, 130]))); b += bytes([rnd.choice([0xf0, 0xf7])]) + varlen(len(d)) + d
                elif x < .87: b += bytes([0xff, r(1, 8), 4]) + b'text'
                elif x < .88: b += bytes([0xff, 0x7f, 5, 0, 0, rnd.choice([0x3e, 0x41]), 0, 1])
                else:
                    if x < .93 and rhythm: d = bytes([0, 2, r(2)])
                    elif x < .96: d = bytes([0, 3, r(16)])
                    elif x < .965: d = bytes([rnd.choice([0, 1]), 9, 1])
                    else: d = bytes([0, 1, r(11)]) + bytes(rnd.choice([r(2), r(16), r(64)]) for _ in range(28))
                    b += bytes([0xff, 0x7f, len(d) + 3, 0, 0, 0x3f]) + d
            b += varlen(rnd.choice([0, 0, r(8), r(60), r(300)]))
        b += bytes([0xff, 0x2f, 0]); out += b'MTrk' + struct.pack('>I', len(b)) + b
    return out

def pack_song(d, prefix):
    """the format of the songs that begin with C: 256 words, then the number of a word for each two bytes"""
    d = (b'\xaa' if prefix else b'') + d; d += b'\0' * (len(d) & 1); words = sorted({d[i:i+2] for i in range(0, len(d), 2)}); assert len(words) <= 256
    return (b'c' if prefix else b'C') + b''.join(words).ljust(512, b'\0') + bytes(words.index(d[i:i+2]) for i in range(0, len(d), 2))

def music_bank(rnd, n=16, volume=None):
    songs = []
    for i in range(n):
        if i % 4 == 3: songs.append(pack_song(midi_song(rnd, 1, 380, i % 8 == 3), i % 8 == 7))
        else: songs.append(midi_song(rnd, rnd.choice([1, 1, 1, 2, 4]), rnd.choice([60, 300, 900]), i % 4 == 1))
    head = n*4 + 2 + (volume is not None); out = bytearray(struct.pack('<H', n)); at = head
    for s in songs: out += struct.pack('<I', at); at += len(s)
    return bytes(out) + (b'' if volume is None else bytes([volume])) + b''.join(songs)

def image(music, samples=b''): return bytes(music).ljust(0x8000, b'\0') + samples
SAMPLES = BANK + 0x800

def unused_functions(org, new, symbols, rounds, rnd):
    """The functions that nothing calls: original by address, rebuilt by its MAP file, called near with parameters in registers or on the stack.
    The same port accesses, results and variables as the original. Where the code of the original goes on in another place (stop), HLT stands there"""
    sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^ 0000:([0-9A-F]{4})\s+(?:idle\s+)?(\S+)\s*$', symbols, re.M)}; r = rnd.randrange; count = {}; bad = 0; faults = 0
    def near(d, off, stack, stop, regs):
        uc = d.uc; d.log.clear(); d.fault = None; sp = 0xc9a; old = [(a, d.mem(a, a+1)) for a in stop]
        for a in stop: uc.mem_write(CODE*16+a, b'\xf4')
        uc.mem_write(CODE*16+0xfff0, b'\xf4')                    # the return address, near or far
        for v in stack: sp -= 2; uc.mem_write(CODE*16+sp, struct.pack('<H', v & 0xffff))
        for k, v in dict(dict(AX=0, BX=0, CX=0, DX=0, SI=0, DI=0, BP=0, ES=SAMPLES, DS=CODE, SS=CODE, CS=CODE, SP=sp, IP=off), **regs).items(): uc.reg_write(R[k], v & 0xffff)
        uc.reg_write(UC_X86_REG_EFLAGS, 2)
        try: Watch.start(uc, CODE*16+off, 3_000_000)
        except UcError as e: d.fault = ('error', str(e))
        for a, b in old: uc.mem_write(CODE*16+a, b)
        q = {k: uc.reg_read(R[k]) & 0xffff for k in REGS}; q['IP'] = uc.reg_read(R['IP']) & 0xffff; q['CF'] = uc.reg_read(UC_X86_REG_EFLAGS) & 1; q['near'] = q['IP'] >= 0xfff0; return q
    for k in range(rounds):
        # the state: a song that plays on the AdLib card, with random values in the variables of the effects and the slots
        while True:                                             # (some made-up songs stop the original at once)
            p = SPair(org, new, (), image(music_bank(rnd, 4), sample_bank(rnd, org))); p.call(0, AX=ADLIB | BLASTER, BX=0, CX=0, DX=BANK, ES=SAMPLES)
            try: p.call(0, AX=0x100 | r(4), BX=0); break
            except Stopped: pass
        script = r(4, 0x100); pokes = {a: r(256) for a in [*range(0x297a, 0x297e), *range(0x2984, 0x2995), *range(0x1532, 0x162e), 0x1631, *range(0x165a, 0x1665), 0x2968]}
        pokes.update({0x297e: script & 255, 0x297f: script >> 8, 0x149a: rnd.choice([0, 0x20]), 0x1631: rnd.choice([0, 1]), 0x2968: rnd.choice([0, 255])})
        if k % 3 == 0: pokes.update({0x2984: 0, 0x2985: rnd.choice([0, 1])})
        if k % 5 == 0: pokes[0x298a] = 255
        for d in p.d:
            for a, v in pokes.items(): d.poke(a, v)
        code = bytes(r(0x20, 0x69) for _ in range(2))           # higher codes would read the code behind the data as sample rates
        for d in p.d: d.uc.mem_write(SAMPLES*16 + script, code)
        p.faults(*rnd.choice([(), (), ('stuck sb', 'stuck mpu'), ('no ack', 'busy sb'), ('no mpu', 'no sb')])); song = 0x618
        def both(name, address, regs={}, args=(), stack=None, stop=(), new_regs={}, same=lambda a, b: True, far=False):
            nonlocal bad, faults
            a = near(p.d[0], address, [*((CODE,) if far else ()), 0xfff0] if stack is None else stack, stop, regs); b = near(p.d[1], sym[name], [*args, *((CODE,) if far else ()), 0xfff0], (), new_regs)
            fa, fb = p.d[0].fault, p.d[1].fault; faults += fa is not None; count[name] = count.get(name, 0) + 1
            x, y = ([d.mem(*i) for i in DATA] for d in p.d); ok = fa == fb and p.d[0].log == p.d[1].log and (fa is not None or x == y and b['near'] and same(a, b))
            if fa is not None:                                  # division overflow: the original has stored more or less at that time
                for i, m in zip(DATA, x): p.d[1].uc.mem_write(CODE*16+i[0], m)
            if not ok:
                bad += 1
                if bad < 4: print('DIFFERENCE in', name, a, b, fa, fb, p.d[0].log[:9], p.d[1].log[:9], [(hex(i[0]+j), m[j], n[j]) for i, m, n in zip(DATA, x, y) for j in range(len(m)) if m[j] != n[j]][:9])
        for i in range(18):                                     # all parameters, and numbers that do not exist
            slot, param, v = r(18), i, rnd.choice([0, 1, r(16), r(256)]); both('OPL_SET_SLOT_PARAM', 0x19ba, args=(slot, param, v), stack=(v, param, slot, 0xfff0))
        for param in (18, 0x100): both('OPL_SET_SLOT_PARAM', 0x19ba, args=(17, param, 3), stack=(3, param, 17, 0xfff0))
        both('RANDOM_NEXT', 0x2591, same=lambda a, b: (a['AX'], a['DX']) == (b['AX'], b['DX']))
        both('SPEAKER_ON', 0x25ad); both('SPEAKER_OFF', 0x25b4)
        v = r(0x10000); both('SPEAKER_SET_DIVISOR', 0x25bb, dict(AX=v), (v,))
        for v in 0, 255:
            for d in p.d: d.poke(SB_ACTIVE, v)
            both('SB_IS_SAMPLE_PLAYING', 0x264b, same=lambda a, b: a['CF'] == b['AX'] & 255)
        if k % 8 == 0:                                          # it can ask 65535 times
            for full in 0, 1:
                for d in p.d: d.dev.sb = [0x80 + k & 255] * full
                both('SB_READ_DSP', 0x2811, same=lambda a, b: b['AX'] == (0xffff if a['CF'] else a['AX'] & 255))
        both('MPU_LEAVE_UART', 0x2e38); both('MPU_CLEAR_AND_RESET', 0x2e43)
        v = r(256); both('MPU_SEND_BYTE_FAR', 0x2ede, dict(AX=v), new_regs=dict(AX=v), far=True)
        # the original has the type of the event on the stack; other types go on with the next test (stop)
        for name, address, stop, own in (('ROLAND_AFTERTOUCH_DEAD', 0x2b35, 0x2b4e, 2), ('ROLAND_CHANNEL_PRESSURE_DEAD', 0x2bac, 0x2bc3, 5)):
            for kind in range(7):
                channel, at = r(11), r(0x200)
                for d in p.d: d.uc.mem_write(CODE*16 + song + 0x14, struct.pack('<H', at))
                both(name, address, dict(AX=kind, CX=channel, BX=at, BP=song, ES=struct.unpack('<H', p.d[0].mem(song+0xa, song+0xc))[0]), (kind, channel), (0xfff0, kind), (stop,), dict(SI=song), lambda a, b: a['near'] == (kind == own) == bool(b['AX'] & 255))
        both('EFFECT_CMD_RANDOM_NOTE', 0x2429, stack=(0xfff0, 0), stop=(0x23a0,), same=lambda a, b: a['AX'] == b['AX'] and a['IP'] in (0x23a0, 0x23a1))
        v = r(256); at = dict(SI=script, AX=v); both('EFFECT_STORE_MODE_WAIT', 0x2414, at, (v,), (0xfff0, SAMPLES))
        def command(name, address, stop, args=()):
            """the original has the place in the script in SI, the rebuilt function in effect_script_ptr"""
            def same(a, b): q = struct.unpack('<H', p.d[1].mem(0x297e, 0x2980))[0]; return a['SI'] == q
            both(name, address, at, args, (0xfff0, SAMPLES), (stop,), same=same)
        command('EFFECT_CMD_NOTE_GLIDE', 0x251c, 0x23a0, (v,))
        for d, x in zip(p.d, (script + 1, script)): d.uc.mem_write(CODE*16+0x297e, struct.pack('<H', x))
        command('EFFECT_CMD_RANDOM_BASE', 0x240d, 0x23f0)     # the original keeps the new place in SI only
        bad += p.bad
    print('  unused functions: ' + ', '.join(f'{k.lower()} {v}' for k, v in count.items()) + f'; {faults} division overflows, {bad} differences', flush=True); return bad, sum(count.values())

def main(new, n, seed, symbols=''):
    rd = lambda f: open(GAME + 'PACS/' + f, 'rb').read(); org = rd('S00.BIN'); rnd = random.Random(seed); bad = calls = ports = 0; depth = [0, 0]; R0 = lambda: {k: rnd.randrange(0x10000) for k in ('AX', 'BX', 'CX', 'DX', 'SI', 'DI', 'BP', 'DS', 'ES')}
    def f(p, ah, al=None, **r): q = R0(); q['AX'] = ah << 8 | (q['AX'] & 255 if al is None else al); q.update(r); return p.call(0, **q)
    def init(p, dev, music=BANK, sm=SAMPLES): return f(p, 0, dev, DX=music, CX=0, ES=sm, BX=0)
    def ticks(p, k):
        for _ in range(k): f(p, 2)
    def done(name, p):
        nonlocal bad, calls, ports
        bad += p.bad; calls += p.calls; ports += p.ports
        for i in 0, 1: depth[i] = max(depth[i], p.d[i].depth)
        print(f'  {name}: {p.calls} calls, {p.ports} port accesses, {p.bad} differences', flush=True)
    banks = {'R81.PAC': ADLIB, 'R82.PAC': ADLIB, 'R82.BIN': ADLIB, 'R01.PAC': ROLAND, 'R02.PAC': ROLAND, 'R02.BIN': ROLAND, 'R00.BIN': ROLAND}
    count = lambda b: b[0] | b[1] << 8
    banks = {k: (unpack(rd(k)) if k.endswith('PAC') else rd(k), d) for k, d in banks.items()}; steps = max(200, n // 20)
    for name, (b, dev) in banks.items():                        # every song and effect of the game, and volume, pitch, stop ... while they play
        p = SPair(org, new, (), b); init(p, dev)
        for song in range(count(b) + 1):
            f(p, 1, song | rnd.choice([0, 0x80]), BX=rnd.choice([1, 1, 0, 7])); ticks(p, steps); f(p, 5, song); f(p, 9, song, BX=1)
            if song % 3 == 0: f(p, 4, song)
            if song % 5 == 0: f(p, 3)
        f(p, 10); ticks(p, 3); done(name, p)
    # a random order of all functions, also with both devices, changes of the banks, wrong parameters, a tick during a function
    def play_random(p, music, dev, k, blaster):
        songs = count(music); f(p, 0, dev, DX=BANK, CX=0, ES=SAMPLES, BX=0)
        for i in range(k):
            x = rnd.random(); v = rnd.randrange(11) if rnd.random() < .9 else rnd.randrange(256)
            if x < .60: ticks(p, 1)
            elif x < .72: f(p, 1, rnd.randrange(songs + 2) | rnd.choice([0, 0, 0x80]), BX=rnd.randrange(256) << 8 | rnd.choice([0, 1, 1, 2, 5, 7, 7, 12]))
            elif x < .75: f(p, 4, rnd.choice([rnd.randrange(songs + 1), 0x80 | rnd.randrange(8)]))
            elif x < .77: f(p, 5, rnd.choice([rnd.randrange(songs + 1), 0x80 | rnd.randrange(8)]))
            elif x < .80: f(p, 6, v, BX=rnd.randrange(0x10000))
            elif x < .83: f(p, 7, v, BX=rnd.choice([256, rnd.randrange(200, 400)]) if blaster else rnd.choice([256, rnd.randrange(0x10000)]))
            elif x < .85: f(p, 8, BX=rnd.randrange(0x10000) & rnd.randrange(0x10000))
            elif x < .87: f(p, 9, rnd.randrange(songs + 1), BX=rnd.choice([0, 1, 7]))
            elif x < .89: f(p, 11, v)
            elif x < .90: f(p, 12)
            elif x < .93: f(p, 13, rnd.randrange(9), BX=rnd.choice([0x2000, rnd.randrange(0x4000), rnd.randrange(0x10000)]))
            elif x < .935: f(p, 0, dev | CHANGE, DX=BANK, CX=0, ES=SAMPLES, BX=0)
            elif x < .94: f(p, 0, rnd.choice([0, 5, 7, 8, 0x80, 0x85, 0x82]), DX=BANK, CX=0, ES=SAMPLES, BX=0)          # turns it off, or a wrong change
            elif x < .945: f(p, rnd.choice([14, 200, 255]))
            elif x < .95: f(p, 3)
            elif x < .952: f(p, 10)
            elif x < .96: p.poke(BUSY, 255); f(p, rnd.randrange(14)); f(p, 2); p.poke(BUSY, 0)
            elif x < .97: p.poke(PENDING, 255); f(p, rnd.choice([5, 6, 9, 14, 2]))
            elif blaster and p.d[0].vector != OLD_VECTOR: q = R0(); p.irq(q)
            if p.d[0].mem(ACTIVE, ACTIVE+1)[0] == 0 and rnd.random() < .2: f(p, 0, dev, DX=BANK, CX=0, ES=SAMPLES, BX=0)
    for name in ('R81.PAC', 'R82.PAC', 'R01.PAC', 'R02.PAC', 'R00.BIN'):
        b, dev = banks[name]; small = n if name != 'R00.BIN' else n // 10
        p = SPair(org, new, (), image(b)); play_random(p, b, dev, small, False); done('random ' + name, p)
        for _ in range(3): p = SPair(org, new, (), image(b, sample_bank(rnd, org))); play_random(p, b, dev | BLASTER, n // 6, True); done('random with samples ' + name, p)
    stops = []
    for k in range(24):
        dev = (ADLIB, ADLIB, ROLAND)[k % 3]; b = music_bank(rnd, volume=rnd.choice([None, 90, 200])); total = [0]*3
        def trial(work):
            """a new pair for each trial, since a song may stop the original"""
            p = SPair(org, new, (), image(b)); [setattr(d, 'limit', LIMIT * k) for d, k in zip(p.d, (1, 6))]
            try: work(p)
            except Stopped as e: stops.append(e.args[0][0])
            total[0] += p.calls; total[1] += p.ports; total[2] += p.bad; [depth.__setitem__(i, max(depth[i], p.d[i].depth)) for i in (0, 1)]
        def one(p, song): init(p, dev); f(p, 1, song, BX=rnd.choice([0, 0, 1, 6])); ticks(p, n // 20); f(p, 3)
        for song in range(16): trial(lambda p: one(p, song))
        for _ in range(4): trial(lambda p: play_random(p, b, dev, n // 20, False))
        calls += total[0]; ports += total[1]; bad += total[2]; print(f'  made-up songs {k}: {total[0]} calls, {total[1]} port accesses, {total[2]} differences', flush=True)
    for k in range(6):                                          # every effect of a sample bank, with the interrupts at the ends of the blocks
        p = SPair(org, new, ('busy sb',) if k == 5 else (), image(b'', sample_bank(rnd, org))); init(p, BLASTER)
        for fx in range(13):
            f(p, 1, fx)
            for _ in range(n // 20):
                ticks(p, 1)
                if rnd.random() < .3: q = R0(); p.irq(q)
        f(p, 10); done('effects with samples', p)
    for k in range(6): b = banks['R81.PAC'][0]; p = SPair(org, new, (), image(b, sample_bank(rnd, org))); play_random(p, b, BLASTER, n // 6, True); done('only samples', p)
    for fault, dev in (('no opl', 1), ('dead opl', 1), ('no mpu', 4), ('busy mpu', 4), ('stuck mpu', 4), ('no ack', 4), ('no sb', 3), ('stuck sb', 3), ('busy sb', 3), ('no sb', 6), ('no sb', 2)):
        b = banks['R81.PAC' if dev & 1 else 'R01.PAC'][0]; p = SPair(org, new, (fault,), image(b, sample_bank(rnd, org))); init(p, dev)
        f(p, 1, 0x81, BX=1); ticks(p, 60); f(p, 3); f(p, 10); p.faults(); init(p, dev); f(p, 1, 0x81, BX=1); ticks(p, 20)
        if fault != 'busy mpu': p.faults(fault); ticks(p, 5)     # the device fails while it plays
        done(f'{fault} ({dev})', p)
    if symbols: b, k = unused_functions(org, new, symbols, max(10, n // 20), rnd); bad += b; calls += k
    else: print('  no S00.MAP beside the driver: the unused functions are not compared')
    print(f'''S00.BIN: {calls} calls, {ports} port accesses, {bad} calls with differences; {len(stops)} runs with made-up songs ended early, the original has {stops.count("interrupt")} division overflows and {stops.count("does not return")} endless loops; use of its own stack of 256 bytes: {depth[0]} / {depth[1]} bytes'''); return bad
