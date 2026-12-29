"""Description of SELECT, LEGPIC, INTRO and LBOOT for lockstep.py: where they wait, how they are started, what is compared.
lockstep.py calls configure() when a scenario lies in scripts/scenarios/KEY/; for LEGGO nothing of this is used."""
import glob, json, os, re, struct
from dos import ROOT
WAIT, IDLE, DOS, EXIT, CALL, VID, EXEC = 1, 2, 6, 9, 11, 12, 13
CB_DOS_MEMORY, OWN_TICK, ABSOLUTE = 4, 2, 1
ROUTE = 34490                                                       # check number of the emulated machine as INTRO finds it (fingerprint_crc)
F = 'tick', 'input', 'entry', 'trap', 'driver', 'frame'                    # site types 1 to 6 of lsgate.asm
# ticks: polls of 0000:04F6 in the original; frame: function that shows a frame; inputs: polled variables
PROGRAMS = {
    'select': dict(arena=0xf10, flags=ABSOLUTE | OWN_TICK, mode={0: 4, 2: 9}, frame='update_screen', inputs=['last_scancode'], blocks=[]),
    'legpic': dict(arena=0x3e00, flags=ABSOLUTE | OWN_TICK, mode=None, ticks=[0x84, 0xef, 0x128, 0x184, 0x1c2, 0x422, 0x4cf, 0x509, 0x541, 0x551], inputs=['last_scancode'], blocks=[(0x2ee0, 'tap_buffer')]),
    'intro': dict(arena=0x1b00, flags=ABSOLUTE, mode=None, inputs=[], blocks=[(0x100, 'config_buffer'), (0x500, 'sound_driver'), (0x500, 'timbre_bank')], stop=1 << DOS | 1 << VID),
    'lboot': dict(arena=0x20, flags=ABSOLUTE | CB_DOS_MEMORY, mode=None, inputs=[], blocks=[], main=0x110, stop=1 << EXEC)}
ISR = 'keyboard_isr', 'timer_isr', 'timer_tick'
CHILDREN = 'LEGPIC', 'SELECT', 'LEGGO'

class Description:
    def __init__(s, key): s.key = key; s.__dict__.update(dict(stop=0, ticks=[], frame=None, main=0), **PROGRAMS[key]); s.src = f'{ROOT}/src/{key}'
    def original(s): return next(p for p in (f'{ROOT}/ghidra/bin/{s.key.upper()}{e}' for e in ('.unp.exe', '.exe')) if os.path.exists(p))
    def settings(s, opt):
        """LSGATE.MUL"""
        m = 0xff if s.mode is None else s.mode.get(opt['video'], 0xd)
        return struct.pack('<4H', s.flags, s.arena, m, s.main)
    def config(s, words):
        """LEGEND.CFG with these lines; ROUTE=ok is the number of the emulated machine"""
        return ''.join((f'ROUTE={ROUTE}' if w == 'ROUTE=ok' else w) + '\r\n' for w in words).encode()
    def sites(s, p, extra):
        """[(address, type, id, text)] as Prog.sites"""
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16); md.detail = True; r = []; code = p.img; M = capstone.x86
        start = lambda f: p.func[f][0]*16 + p.func[f][1]
        off = {p.var[v][1]: v for v in s.inputs}
        lo, hi = (0, s.data0) if not p.map else (p.code_start, p.code_end)
        for at in range(lo, hi):
            if code[at] not in (0x26, 0x2e) or (code[at] == 0x2e) == bool(p.map): continue
            i = next(md.disasm(code[at:at+12], at), None)
            if i is None or i.id == 0: continue
            for k, o in enumerate(i.operands):
                if o.type != M.X86_OP_MEM or o.mem.base or o.mem.index or o.mem.segment not in (M.X86_REG_CS, M.X86_REG_ES) or (k == 0 and i.mnemonic not in ('cmp', 'test')): continue
                d = o.mem.disp & 0xffff; fn = p.func_at(at).split('+')[0]
                if fn in ISR: continue
                if d in off and (not p.map or p.s1000 in (code[at-4] | code[at-3] << 8, p.s1000 if code[at-5:at-2] == b'' else -1)): r.append((at, 2, 0, f'{fn}: {i.mnemonic} {i.op_str} ; {off[d]}'))
                elif d == 0x4f6 and p.map and s.flags & OWN_TICK and s.key == 'legpic': r.append((at, 1, 0, f'{fn}: {i.mnemonic} {i.op_str} ; tick_countdown'))
        if not p.map: r += [(a, 1, 0, f'{p.func_at(a)} ; tick_countdown') for a in s.ticks]
        if s.frame: r.append((start(s.frame), 6, 0, s.frame))
        for i, f in enumerate(extra): r.append((start(f), 3, i+1, f))
        r = sorted(r) + [(0, 4, 0, 'return of a requested call')]; seen = set()
        return [x for x in r if not (x[0] in seen or seen.add(x[0]))]
    def event(s, k, sub, a, b, c, d, tick, fn):
        """text of an event, or None: as for LEGGO"""
        if k == VID:
            al = a & 255; t = {0: f'AL={al:02x}', 1: f'CX={c:04x}', 2: f'BH={b >> 8:02x} DX={d:04x}', 5: f'AL={al:02x}', 6: f'AL={al:02x} BH={b >> 8:02x} CX={c:04x} DX={d:04x}', 9: f'AL={al:02x} BX={b:04x} CX={c:04x}', 0xb: f'BX={b:04x}',
                0x10: f'AL={al:02x}' + (f' BX={b:04x} CX={c:04x}' if al == 0x12 else '') + f' table {d:04x}'}.get(sub, '')
            return (k, f'INT10 AH={sub:02x} {t}', tick, fn)
        if k == DOS and sub == 0x4c: return (k, f'program ends, exit code {a & 255:02x}', tick, fn)
        if k == EXEC: return (k, f'EXEC "..{struct.pack("<HH", c, d).decode("latin1")}"' if a == 0 else 'EXEC returns', tick, fn)
        return None
    # ---- LBOOT: the programs it starts, and their sites
    def prepare_children(s, module):
        """needs the names of each program, so it is done once, before the scenarios start"""
        s.child = {}
        for n in CHILDREN:
            k = n.lower(); configure(module, k)
            for kind in ('original', 'rebuild'):
                p = module['original']() if kind == 'original' else module['rebuild'](*((ROOT + '/build/full/LEGGO.EXE', None) if k == 'leggo' and os.path.exists(ROOT + '/build/full/LEGGO.EXE') else ()))
                t = p.sites(()); seg, off = (p.var['tick_countdown'] if k == 'leggo' else (0xffff, 0x4f6))
                s.child[n, kind] = (p.exe, struct.pack('<4H', len(t), off, seg, 0) + b''.join(struct.pack('<HBBBBH', a & 0xffff, a >> 16, y, i, 0, 0) for a, y, i, x in t))
        configure(module, s.key, s)
    def install(s, drive, side_b, opt):
        if s.key != 'lboot': return
        for n in CHILDREN:
            exe, table = s.child[n, 'rebuild' if side_b and n in opt['rebuilt'] else 'original']
            for name, data in ((n + '.EXE', open(exe, 'rb').read()), (n + '.SIT', table)): open(f'{drive}/{name}', 'wb').write(data)

SAVED = {}
def configure(m, key, description=None):
    """gives the module m (dictionary of lockstep.py) the names and sizes of a program"""
    if not SAVED: SAVED.update({k: m[k] for k in ('LS', 'SRC', 'TYPES', 'ABI', 'SYM', 'FUN', 'CONST', 'SEGS', 'BYSEG', 'IMAGE', 'ARENA', 'IPAGES', 'APAGES', 'DATA0', 'DEFAULT', 'party_block')})
    if key == 'leggo': m.update(SAVED); return
    d = description or Description(key); abi = json.load(open(d.src + '/abi.json')); m['SRC'] = d.src; m['TYPES'] = m['Types'](); m['ABI'] = abi
    sym = m['SYM'] = {k: tuple(v[:4]) for k, v in abi['symbols'].items()}
    m['FUN'] = {v['name']: ((lambda s, o: (s - 0x1000)*16 + o)(*(int(x, 16) for x in k.split(':'))) if ':' in k else int(k, 16), v) for k, v in abi['funcs'].items()}
    m['CONST'] = {x[1]: int(x[2], 0) for x in re.finditer(r'^#define (\w+)\s+(0x[0-9a-f]+|\d+)\b', open(d.src + '/consts.h', encoding='latin1').read(), re.M)}
    segs = m['SEGS'] = {int(k, 16): 'S' + k.upper() for k in abi['segs'] if k != '1000'}
    m['BYSEG'] = {sg: sorted((v[1], k) for k, v in sym.items() if v[0] == sg) for sg in segs}; m['_drop_views']()
    m['IMAGE'] = max((sg - 0x1000)*16 + abi['segs']['%x' % sg] for sg in segs); m['ARENA'] = d.arena*16 if key != 'lboot' else 0xf000      # LBOOT: the save block it allocates (see lsgate.asm)
    m['IPAGES'], m['APAGES'] = (m['IMAGE'] + 4095)//4096, m['ARENA']//4096
    c = m['cover']; c.STORE, c.ASM, c.CODE_END = f'{ROOT}/build/cover_{key}.json', f'{ROOT}/ghidra/out/{key.upper()}.asm', (min(segs) - 0x1000)*16
    d.data0 = m['DATA0'] = (min(segs) - 0x1000)*16; m['LS'] = d
    m['DEFAULT'] = dict(SAVED['DEFAULT'], prog=key, video=7, mask=1 << WAIT | 1 << IDLE | 1 << CALL | d.stop, **({'rebuilt': ()} if key == 'lboot' else {})); m['party_block'] = lambda: b'\xcd\xab'
