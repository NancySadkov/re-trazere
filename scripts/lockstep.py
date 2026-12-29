#!/usr/bin/env python3
"""Runs the original LEGGO.EXE and the rebuilt one side by side in two headless DOSBox-X and compares all game data. See doc/lockstep.md.

  lockstep.py pair SCENARIO [--b original]      compare; exit code 0 only when CLEAN and all expects hold
  lockstep.py suite [NAME...] [--jobs N]        all scenarios of scripts/scenarios
  lockstep.py run SCENARIO [--side a|b]         one program alone, recorded
  lockstep.py compare DIR_A DIR_B               two recorded runs
  lockstep.py cover [LO-HI|FUNCTION] [--missing|--by-scenario]   what the runs with --cover have reached
  lockstep.py selftest                          check sums and memory transfer
  lockstep.py sites [--side a|b]                where the clock and input stops are (check of a new build)
Scenarios in scripts/scenarios/select, legpic, intro and lboot run these programs instead of LEGGO (see lsprog.py); for suite and sites: --prog KEY"""
import slots
import argparse, bisect, glob, hashlib, json, os, pickle, re, shutil, socket, struct, subprocess, sys, threading, time, zlib
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import run as dosrun, ROOT
import cover, lsprog
EMU = ROOT + '/emulator/dosbox-x-mod.exe'; TMP = ROOT + '/tmp/ls'; SCN = ROOT + '/scripts/scenarios'
VERSION = 13                                                    # recordings of other versions are not reused
IMAGE = 0x5b170 - 0x10000                                      # program start to the end of the last data segment
ARENA = 0x1e10*16; IPAGES, APAGES = (IMAGE + 4095)//4096, ARENA//4096
WAIT, IDLE, PRES, SITE, SND, DOS, STUB, CRSH, EXIT, FAIL, CALL = range(1, 12)
LS = None                                                       # description of another program than LEGGO (lsprog.py)
SRC = ROOT + '/src/leggo'; DATA0 = 0xca30                       # sources; place of the first data segment
EVN = {12: 'VIDEO', 13: 'EXEC', WAIT: 'WAIT', IDLE: 'IDLE', PRES: 'PRESENT', SITE: 'SITE', SND: 'SOUND', DOS: 'DOS', STUB: 'STUB', CRSH: 'CRASH', EXIT: 'EXIT', FAIL: 'FAIL', CALL: 'CALL'}
# control block of LSGATE.COM: name -> offset (scripts/scenarios/lsgate.asm)
CB = dict(go=4, stop_reason=6, stop_mask=8, stop_count=0xa, ticks=0xc, ev_total=0x10, idle_limit=0x14, tick_var=0x18, mouse_x=0x1e, mouse_y=0x20, q_head=0x22, q_tail=0x24, q_wait=0x26,
          call_req=0x28, call_mode=0x2a, call_to=0x2c, call_regs=0x30, call_nargs=0x42, call_args=0x44, ret_regs=0x54, load_seg=0x62, site_count=0x64, at_ip=0x6a, at_cs=0x6c, at_sp=0x6e, at_ss=0x70,
          at_regs=0x76, stop_flag=0x8a, driver_seg=0x8c, save_size=0x8e, video_type=0x90, arena_seg=0x96, exit_code=0x98, save_seg=0x9a, page_count=0x9c, arena_pages=0x9e, low=0xa0, queue=0xb0, sites=0x290, sums=0x690, ring=0x890, end=0x2890, faults=0x2890)
REGS = ['AX', 'BX', 'CX', 'DX', 'SI', 'DI', 'BP', 'ES', 'DS']
class Fault(Exception): pass

# ------------------------------------------------------------------ names
class Types:
    """sizes and fields of the structs in src/leggo/types.h"""
    BASE = dict(cp=2, DriverPointer=4, b=1, byte=1, uint8_t=1, sb=1, sbyte=1, int8_t=1, c=1, char=1, bool8=1, w=2, word=2, uint16_t=2, Segment=2, sw=2, int16=2, int16_t=2, uint=2, int=2, handler=2, dword=4, ulong=4, uint32_t=4, int32=4, int32_t=4, fp=4)
    def __init__(s):
        s.size = dict(s.BASE); s.fields = {}; t = open(SRC + '/types.h', encoding='latin1').read()
        t = re.sub(r'\bNEAR_PTR\((\w+)\) ', r'\1 *', re.sub(r'\bFAR_PTR\((\w+)\) ', r'\1 far *', re.sub(r'\bPOLLED\((\w+)\)', r'\1', t)))
        for a, b in re.findall(r'^typedef (\w+) (\w+);', t, re.M):
            if a in s.size: s.size[b] = s.size[a]
        for name, n, body in re.findall(r'^(?:struct|union) (\w+) \{(?:\s*/\* 0x([0-9a-f]+) bytes)?[^\n]*\n(.*?)^\}', t, re.M | re.S):
            s.size[name] = int(n or '2', 16); f = []
            for ty, star, nm, dim, off in re.findall(r'^\s+(\w+(?: far)?) (\**)(\w+)(?:\[(\w+)\])?;(?:\s*/\* \+([0-9a-f]+))?', body, re.M):
                f.append((int(off or '0', 16), nm, ty.split()[0] + star + (f'[{int(dim, 0)}]' if dim else '')))
            s.fields[name] = f
    def split(s, t):
        m = re.fullmatch(r'(.*?)\[(\w+)\]', t)
        return (m[1], int(m[2], 0)) if m else (t, None)
    def sizeof(s, t):
        b, n = s.split(t)
        return (2 if '*' in b and b != 'fp' else s.size.get(b, 1)) * (n or 1)
    def name_at(s, t, off):
        """path of the byte at off inside a variable of type t, and the size of the item there"""
        b, n = s.split(t); r = ''; z = s.sizeof(b)
        if n is not None: r = f'[{off // z}]'; off %= z
        f = s.fields.get(b)
        if f:
            k = [x for x in f if x[0] <= off]
            if k:
                o, nm, ty = k[-1]; p, z2, o2 = s.name_at(ty, off - o)
                return f'{r}.{nm}{p}', z2, o2
        return r, z, off
    def path(s, t, p):
        """offset, size and type of .field[n] inside t"""
        off = 0
        for ix, fl in re.findall(r'\[([^\]]+)\]|\.(\w+)', p):
            b, n = s.split(t)
            if ix: off += int(ix, 0) * s.sizeof(b); t = b
            else:
                m = [x for x in s.fields.get(b, []) if x[1] == fl]
                if not m: raise Fault(f'no field {fl} in {t}')
                off += m[0][0]; t = m[0][2]
        return off, s.sizeof(t), t
TYPES = Types()
ABI = json.load(open(ROOT + '/src/leggo/abi.json'))
SYM = {k: (v[0], v[1], v[2], v[3]) for k, v in ABI['symbols'].items()}
FUN = {v['name']: (int(k, 16), v) for k, v in ABI['funcs'].items()}
CONST = {m[1]: int(m[2], 0) for m in re.finditer(r'^#define (\w+)\s+(0x[0-9a-f]+|\d+)\b', open(ROOT + '/src/leggo/consts.h', encoding='latin1').read(), re.M)}
SEGS = {0x1ca3: 'S1CA3', 0x1d47: 'S1D47', 0x29f4: 'S29F4', 0x34bf: 'DGROUP', 0x4176: 'S4176', 0x4a56: 'S4A56', 0x5957: 'S5957'}
BYSEG = {sg: sorted((v[1], k) for k, v in SYM.items() if v[0] == sg) for sg in SEGS}
def _drop_views():
    """names that are only a view into an array of structs (hero0_cheat_flags) would hide the better name"""
    for l in BYSEG.values():
        end = 0
        for x in list(l):
            if x[0] < end: l.remove(x)
            elif TYPES.split(SYM[x[1]][2])[0] in TYPES.fields: end = x[0] + SYM[x[1]][3]
_drop_views()
def symbol_at(sg, off):
    """(start, name, inside) of the variable at sg:off; inside is False when off lies behind the end of the nearest one"""
    l = BYSEG[sg]; q = bisect.bisect_right(l, (off, '\xff')) - 1
    for j in range(q, max(q-4, -1), -1):
        if off < l[j][0] + max(SYM[l[j][1]][3], 1): return (*l[j], True)
    return (*l[q], False) if q >= 0 else (0, 'start', False)
ISR = ['int8_timer_handler', 'poll_pointer_input', 'int9_keyboard_handler', 'timer_tick_update', 'draw_mouse_pointer', 'draw_pointer_tandy', 'erase_mouse_pointer', 'erase_pointer_tandy',
       'draw_pointer_cga', 'erase_pointer_cga', 'erase_pointer_ega', 'draw_pointer_ega']
POLLS = {'tick_countdown': 1, 'page_flip_pending': 1, 'last_scancode': 2, 'pointer_button_state': 2}

def number(x):
    x = x.strip()
    if re.fullmatch(r"'.'", x): return ord(x[1])
    if re.fullmatch(r'-?(0x[0-9a-fA-F]+|\d+)', x): return int(x, 0)
    if x in CONST: return CONST[x]
    if x in SYM: return SYM[x][1]
    raise Fault(f'unknown value {x}')

class Prog:
    """one executable: where its functions, variables and polls are. All addresses are relative to the load address"""
    def __init__(s, exe, mapfile=None):
        s.exe = exe; s.map = mapfile; d = open(exe, 'rb').read(); w = lambda o: d[o] | d[o+1] << 8
        n = w(4)*512 - (512-w(2) if w(2) else 0); s.img = d[w(8)*16:n]; s.reloc = {w(w(0x18)+i*4) + w(w(0x18)+i*4+2)*16 for i in range(w(6))}
        s.sum = hashlib.md5(d).hexdigest(); s.label = 'rebuild' if mapfile else 'original'
        if mapfile:
            pub = {}
            for l in open(mapfile, encoding='latin1'):
                m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle|Abs)?\s*(\S+)\s*$', l)
                if m: pub[m[3]] = (int(m[1], 16), int(m[2], 16))
            for nm, base, off in re.findall(r'^#define (\w+)\s+\(\*\([^()]*\)\(\([^()]*\)&(\w+) \+ (\w+)\)\)', open(SRC + '/globals.h', encoding='latin1').read(), re.M):
                if '_' + base in pub: pub.setdefault('_' + nm, (pub['_' + base][0], pub['_' + base][1] + int(off, 0)))            # names that are a view into another variable
            s.s1000 = min((v[0] for k, v in pub.items() if k[1:] in SYM and SYM[k[1:]][0] == 0x1000), default=None)
            s.func = {n: pub['_' + n] for n in FUN if '_' + n in pub}; s.var = {k: pub['_' + k] for k, v in SYM.items() if v[0] == 0x1000 and '_' + k in pub}
            s.names = sorted((a*16+b, k.lstrip('_')) for k, (a, b) in pub.items() if not (k[1:] in SYM)); stubs = os.path.join(os.path.dirname(mapfile), 'stubs.txt')
            s.stubs = set(open(stubs).read().split()) if os.path.exists(stubs) else set()
            m = re.search(r'^\s*([0-9A-F]{5})H [0-9A-F]{5}H [0-9A-F]{5}H STACKSEG', open(mapfile, encoding='latin1').read(), re.M); s.code_end = int(m[1], 16) if m else len(s.img); m = re.search(r'^\s*([0-9A-F]{5})H .* CODEB\s', open(mapfile, encoding='latin1').read(), re.M); s.code_start = int(m[1], 16) if m else 0
        else:
            s.func = {n: (0, a) for n, (a, v) in FUN.items()}; s.var = {k: (0, v[1]) for k, v in SYM.items() if v[0] == 0x1000}; s.names = sorted((a, n) for n, (a, v) in FUN.items()); s.stubs = set()
        s.addr = {k: a*16+b for k, (a, b) in s.var.items()}
    def sym(s, name):
        """relative linear address; None when the build does not have it"""
        sg, off = SYM[name][:2]
        return s.addr.get(name) if sg == 0x1000 else (sg-0x1000)*16+off if sg else None
    def func_at(s, lin):
        i = bisect.bisect_right(s.names, (lin, '\xff')) - 1
        return f'{s.names[i][1]}+{lin - s.names[i][0]:x}' if i >= 0 and lin < len(s.img) + 0x2000 else f'?{lin:x}'
    def sites(s, extra=()):
        """[(address, type, id, text)]: every instruction that reads one of the POLLS variables, present_screen and the functions of extra"""
        if LS: return LS.sites(s, extra)
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16); md.detail = True; r = []; code = s.img; off = {s.var[v][1]: v for v in POLLS if v in s.var}
        def decode(p, seg):
            i = next(md.disasm(code[p:p+12], p), None)
            if i is None or i.id == 0: return
            for k, o in enumerate(i.operands):
                if o.type == capstone.x86.X86_OP_MEM and o.mem.segment == seg and not o.mem.base and not o.mem.index and (o.mem.disp & 0xffff) in off:
                    if k == 0 and i.mnemonic not in ('cmp', 'test'): return
                    fn = s.func_at(p).split('+')[0]
                    if fn not in ISR and not (not s.map and 0x24f5 <= p < 0x2634): r.append((p, POLLS[off[o.mem.disp & 0xffff]], 0, f'{fn}: {i.mnemonic} {i.op_str} ; {off[o.mem.disp & 0xffff]}'))
        if s.map:                                              # Borland: MOV AX,seg / MOV ES,AX / op ES:[variable]
            for p in sorted(s.reloc):
                if p and code[p-1] == 0xb8 and code[p+2:p+5] == b'\x8e\xc0\x26' and (code[p] | code[p+1] << 8) == s.s1000: decode(p+4, capstone.x86.X86_REG_ES)
        else:
            p = code.find(b'\x2e')
            while 0 <= p < 0xca30: decode(p, capstone.x86.X86_REG_CS); p = code.find(b'\x2e', p+1)
        a = lambda f: s.func[f][0]*16 + s.func[f][1]
        if 'present_screen' in s.func: r.append((a('present_screen'), 3, 0, 'present_screen'))
        for i, f in enumerate(extra):
            if f not in s.func: raise Fault(f'{s.label} has no function {f}')
            r.append((a(f), 3, i+1, f))
        r.append((0, 4, 0, 'return of a requested call')); seen = set(); r = [x for x in r if not (x[0] in seen or seen.add(x[0]))]
        if len(r) > 128: raise Fault('too many sites')
        return r

def original(): return Prog(LS.original() if LS else ROOT + '/ghidra/bin/LEGGO.unp.exe')
def rebuild(exe=None, mp=None):
    exe = exe or (f'{ROOT}/build/{LS.key}/{LS.key.upper()}.EXE' if LS else ROOT + '/build/leggo/LEGGO.EXE'); mp = mp or os.path.splitext(exe)[0] + '.MAP'
    if not os.path.exists(exe) or not os.path.exists(mp): raise Fault(f'{exe} or its MAP file is missing: python scripts/build.py leggo')
    return Prog(exe, mp)

def gate(fault=False):
    """LSGATE.COM, assembled when the source has changed"""
    src = open(os.environ.get('LSGATE_ASM', SCN + '/lsgate.asm'), 'rb').read().replace(b'\r\n', b'\n'); d = TMP + '/gate'; os.makedirs(d, exist_ok=True); st = d + '/' + hashlib.md5(src).hexdigest() + ('m' if LS else '') + ('f' if fault else '') + '.com'
    if not os.path.exists(st):
        w = f'{d}/w{os.getpid()}'; os.makedirs(w, exist_ok=True); open(w + '/lsgate.asm', 'wb').write(src.replace(b'\n', b'\r\n'))
        dosrun(w, ['tasm /m9 ' + ('/dMULTI ' if LS else '') + ('/dFAULT ' if fault else '') + 'lsgate.asm > tasm.log', 'tlink /t lsgate.obj > tlink.log'], 60)
        if not os.path.exists(w + '/LSGATE.COM'): raise Fault('LSGATE.COM: ' + open(w + '/TASM.LOG').read())
        shutil.copy(w + '/LSGATE.COM', st + str(os.getpid()))
        try: os.replace(st + str(os.getpid()), st)
        except OSError: os.remove(st + str(os.getpid()))        # another process was faster
        shutil.rmtree(w, ignore_errors=True)
    return open(st, 'rb').read()

def cover_blocks(): return cover.blocks([(v[1], v[1]+v[3]) for v in SYM.values() if v[0] == 0x1000])

def page_sums(data):
    """the check sums of PROC sums in lsgate.asm. data: array (pages, 4096) of bytes"""
    d = np.ascontiguousarray(data).view('<u4').reshape(-1, 1024).astype(np.uint64); h = np.zeros(len(d), np.uint64); m = np.uint64(0xffffffff)
    for i in range(1024): h = (h + d[:, i]) * np.uint64(0x9e3779b1) & m; h = (h << np.uint64(13) | h >> np.uint64(19)) & m
    return h.astype(np.uint32)

def party_block(homes=(), picture=3):
    """what SELECT.EXE hands to LEGGO for a new party (same bytes as select_block() of machine.py)"""
    b = bytes((0, 1, 2, picture)) + b''.join(bytes(x) for x in ((2,15,9,13,14,14,6,40), (2,14,12,14,15,12,6,36), (2,13,13,16,16,12,6,30), (1,10,16,10,12,8,6,24)))
    for n, h in zip(('BERT', 'LILY', 'SLIM', 'ZOG'), homes or ('smathost', 'treihadwyl', 'imazine', 'fagranc')):       # HOME or NAME/REST:HOME
        n, h = h.split(':') if ':' in h else (n, h); n, rest = (n + '/').split('/')[:2]; b += b'\xfc\0\0' + n.encode() + b'\xff' + rest.encode() + b'\xff\xfe\x01' + h.encode() + b'\xff'
    return b + b'\xfc\xfc\xfc\xfc'

LOCKS = {}
def claim(d):
    """d, or d_2, d_3 ... when another process or thread is working in that directory"""
    import msvcrt
    os.makedirs(TMP + '/lock', exist_ok=True)
    for i in range(1, 100):
        n = d if i == 1 else f'{d}_{i}'; f = open(TMP + '/lock/' + hashlib.md5(os.path.abspath(n).lower().encode()).hexdigest(), 'a+b'); f.seek(0)
        try: msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError: f.close(); continue
        LOCKS[n] = f; return n
    raise Fault('no free directory for ' + d)
def release(d):
    f = LOCKS.pop(d, None); f and f.close()

JOB = None
def end_with_me(proc):
    """Windows ends the emulator together with this process, also when this process is killed"""
    global JOB
    import ctypes; from ctypes import wintypes as W
    k = ctypes.WinDLL('kernel32', use_last_error=True); k.CreateJobObjectW.restype = W.HANDLE; k.CreateJobObjectW.argtypes = [W.LPVOID, W.LPCWSTR]
    k.SetInformationJobObject.argtypes = [W.HANDLE, ctypes.c_int, W.LPVOID, W.DWORD]; k.AssignProcessToJobObject.argtypes = [W.HANDLE, W.HANDLE]
    if JOB is None:
        JOB = k.CreateJobObjectW(None, None); b = ctypes.create_string_buffer(144); struct.pack_into('<I', b, 16, 0x2000)      # JOBOBJECT_EXTENDED_LIMIT_INFORMATION, KILL_ON_JOB_CLOSE
        if not k.SetInformationJobObject(JOB, 9, b, 144): raise Fault(f'job object: error {ctypes.get_last_error()}')
    if not k.AssignProcessToJobObject(JOB, int(proc._handle)): raise Fault(f'job object: error {ctypes.get_last_error()}')

FAULTS = dict(create=(0x3c, 5), open=(0x3d, 2), close=(0x3e, 6), read=(0x3f, 5), write=(0x40, 5), delete=(0x41, 5), free=(0x36, 0), alloc=(0x48, 8), disk=(0x13, 0x80))
def fault_entry(op, *a):
    """16 bytes for the table of LSGATE.COM: OP [FILE] [skip N] [times N] [code N | short N | sectors N | critical]"""
    if op not in FAULTS: raise Fault(f'fail {op}? One of {" ".join(FAULTS)}')
    fn, value = FAULTS[op]; kind = skip = 0; times = 1; name = bytes(4); a = list(a)
    while a:
        w = a.pop(0)
        if w == 'critical': kind = 3
        elif w in ('skip', 'times', 'code', 'short', 'sectors'):
            n = number(a.pop(0))
            if w == 'skip': skip = n
            elif w == 'times': times = n or 0xffff
            else: value = n; kind = dict(code=0, short=1, sectors=2)[w]
        else: name = os.path.splitext(w.upper().replace('/', '\\'))[0][-4:].encode()
    if op == 'free' and not kind: raise Fault('fail free needs sectors N')
    return struct.pack('<BBHHH4sI', fn, kind, skip, times, value, name, 0)

# ------------------------------------------------------------------ one stop of one side
class Stop:
    """events since the last stop and the complete data at this stop"""
    def __init__(s, reason, events, cb, blocks=None): s.reason, s.events, s.cb, s.blocks = reason, events, cb, blocks
    def w(s, name, k=0): return struct.unpack_from('<H', s.cb, CB[name] + k)[0]

class Live:
    """a program in its own emulator"""
    def __init__(s, prog, opt, out, files, side_b=False):
        s.p = prog; s.opt = opt; s.out = os.path.abspath(out); s.proc = None; s.sock = None; s.buf = ''; s.seen = 0; s.files0 = set(); s.n = 0
        shutil.rmtree(s.out, ignore_errors=True); s.drive = s.out + '/drive'; os.makedirs(s.drive, exist_ok=True)
        for d in ('PACS', 'ROOMS', 'SPIT'): shutil.copytree(ROOT + '/game/' + d, f'{s.drive}/{d}')
        shutil.copy(ROOT + '/game/LEGEND.CFG', s.drive); shutil.copyfile(prog.exe, s.drive + ('/MAIN.EXE' if LS else '/LEGGO.EXE'))
        if LS: LS.install(s.drive, side_b, opt); open(s.drive + '/LSGATE.MUL', 'wb').write(LS.settings(opt))
        for n, d in files.items(): open(f'{s.drive}/{n}', 'wb').write(d)
        for n in opt.get('missing', ()): os.remove(f'{s.drive}/{n}')
        s.sites = prog.sites(opt['at']); cb = bytearray(CB['sums']); put = lambda n, v, k=0: struct.pack_into('<H', cb, CB[n]+k, v & 0xffff)
        cb[0:4] = b'xxxx'; put('stop_mask', opt['mask']); put('stop_count', 1); put('idle_limit', 32); put('mouse_x', 160); put('mouse_y', 100); put('site_count', len(s.sites)); put('save_size', len(opt['block'])); put('page_count', IPAGES); put('arena_pages', APAGES)
        struct.pack_into('<HH', cb, CB['tick_var'], *((0x4f6, 0) if LS else (prog.var['tick_countdown'][1], prog.var['tick_countdown'][0]))); cb[CB['video_type']:CB['video_type']+4] = bytes((opt['video'], opt['locator'], opt['sound'], 3))
        for i, (a, t, k, x) in enumerate(s.sites): struct.pack_into('<HBBBBH', cb, CB['sites'] + i*8, a & 0xffff, a >> 16, t, k, 0, 0)
        open(s.drive + '/LSGATE.CFG', 'wb').write(cb); open(s.drive + '/LSGATE.SAV', 'wb').write(opt['block']); open(s.drive + '/LSGATE.COM', 'wb').write(gate('fault' in opt))
        if opt.get('cover'): open(s.drive + '/LSGATE.COV', 'wb').write(cover.table(cover_blocks(), prog.img, {x[0] for x in s.sites}))
        s.stamp = {os.path.relpath(f, s.drive).upper().replace('\\', '/'): os.path.getmtime(f) for f in glob.glob(s.drive + '/**/*', recursive=True) if os.path.isfile(f)}
        q = socket.socket(); q.bind(('127.0.0.1', 0)); s.port = q.getsockname()[1]; q.close()
        with open(s.out + '/dosbox.conf', 'w') as f:
            f.write('[sdl]\noutput = surface\n[dosbox]\nmachine = %s\nmemsize = 4\nfastbioslogo = true\nstartbanner = false\nquit warning = false\n[render]\nframeskip = 10\nscaler = none\n[cpu]\ncore = normal\ncputype = 386\n'
                    'cycles = fixed %d\nturbo = true\nstop turbo on key = false\n[mixer]\nnosound = true\nrate = 11025\nblocksize = 2048\n[midi]\nmididevice = none\nmpu401 = %s\n[sblaster]\nsbtype = none\noplmode = %s\n'
                    '[speaker]\npcspeaker = false\n[joystick]\njoysticktype = none\n[dos]\nxms = false\nems = false\numb = false\n[autoexec]\nmount c "%s"\nc:\n%slsgate\n'
                    % (opt['machine'], opt['cycles'], 'intelligent' if opt['sound'] == 1 else 'none', 'opl2' if opt['sound'] == 0 else 'none', s.drive, 'cls\n' if LS else ''))
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', HARNPORT=str(s.port))
        s.proc = subprocess.Popen([EMU, '-noconsole', '-conf', s.out + '/dosbox.conf'], cwd=s.out, env=env, creationflags=0x08000000 if os.name == 'nt' else 0, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try: end_with_me(s.proc)
        except BaseException: s.close(); raise
    # ---- line protocol
    def connect(s):
        end = time.time() + 40
        while s.sock is None:
            try: s.sock = socket.create_connection(('127.0.0.1', s.port), 1)
            except OSError:
                if time.time() > end or s.proc.poll() is not None: raise Fault(f'{s.p.label}: emulator did not start')
                time.sleep(.02)
        s.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1); s.lines(1, 5, r'HARNESS ready')
        while True:                                            # LSGATE writes its mark when everything is loaded
            m = re.search(r'FOUND ([0-9A-F]+)', s.ask('find 4C534731 600 A0000', r'(NOT)?FOUND.*'))
            if m and 'NOTFOUND' not in m[0] and not re.search('NOTFOUND', s.last): s.cb = int(m[1], 16); break
            if time.time() > end: raise Fault(f'{s.p.label}: LSGATE did not come up')
            time.sleep(.01)
        for i, w in enumerate(s.opt.get('fail', ())): s.halted(s.poke(s.cb + CB['faults'] + i*16, fault_entry(*w)))
        s.ask('pokeb %X 1' % (s.cb + CB['go']), r'OK pokeb.*')
    def lines(s, n, timeout, pat):
        """wait for n lines that match"""
        end = time.time() + timeout; rx = re.compile('^(?:' + pat + r')[^\n]*\n', re.M)
        while True:
            m = list(rx.finditer(s.buf))
            if len(m) >= n: s.last = m[n-1][0].strip(); s.buf = s.buf[m[n-1].end():]; return s.last
            s.sock.settimeout(max(.01, min(1, end - time.time())))
            try:
                d = s.sock.recv(65536)
                if not d: raise Fault(f'{s.p.label}: emulator closed the connection')
                s.buf += d.decode('latin1').replace('\r', '')
            except socket.timeout: pass
            except OSError as e: raise Fault(f'{s.p.label}: emulator is gone ({e})')
            if time.time() > end: raise TimeoutError(pat)
    def ask(s, cmd, pat, timeout=20): s.sock.sendall((cmd + '\n').encode()); return s.lines(1, timeout, pat)
    def drain(s, t):
        """everything the emulator sends within t seconds"""
        end = time.time() + t; s.sock.settimeout(.05)
        while time.time() < end:
            try: s.buf += s.sock.recv(65536).decode('latin1').replace('\r', '')
            except OSError: pass
        r = s.buf; s.buf = ''; return r
    def halted(s, cmds):
        """memory commands: one answer line each. The emulator runs them between two of its milliseconds and queues 32 at most"""
        for i in range(0, len(cmds), 24): c = cmds[i:i+24]; s.sock.sendall(('\n'.join(c) + '\n').encode()); s.lines(len(c), 30, '(?!OK queued)(?:OK|ERR|DATA)')
    def poke(s, lin, data):
        r = []; i = 0
        while i < len(data):
            if len(data) - i >= 4: r.append('poked %X %X' % (lin+i, int.from_bytes(data[i:i+4], 'little'))); i += 4
            else: r.append('pokeb %X %X' % (lin+i, data[i])); i += 1
        return r
    # ---- between two stops
    def resume(s, first=False):
        if not first: s.halted(s.poke(s.cb + CB['stop_flag'], b'\0'))
    def wait(s, timeout):
        end = time.time() + timeout
        while s.ask('peek %X 1' % (s.cb + CB['stop_flag']), r'DATA.*')[5:7] != '01':
            if time.time() > end:
                s.sock.sendall(b'halt\n'); s.drain(.3)
                raise Fault(f'{s.p.label}: no event for {timeout:.0f} s. ' + s.where())
        tandy = s.opt['video'] in TANDY and not LS; s.halted(['dump %X %X cb.bin' % (s.cb, CB['end']), 'fbdump fb.bin'] + ['dump B8000 8000 tandy.bin']*tandy); cb = s.read('cb.bin')
        s.load = struct.unpack_from('<H', cb, CB['load_seg'])[0]*16; s.arena = struct.unpack_from('<H', cb, CB['arena_seg'])[0]*16
        if not s.n:
            s.sums = [None]*(IPAGES + APAGES); s.mem = [bytearray(IMAGE), bytearray(ARENA)]
        s.n += 1; new = struct.unpack_from(f'<{IPAGES + APAGES}I', cb, CB['sums']); todo = []                # fetch only the pages whose check sum has changed
        for i, v in enumerate(new):
            if v != s.sums[i]:
                if todo and todo[-1][1] == i and i != IPAGES: todo[-1][1] = i+1
                else: todo.append([i, i+1])
        s.sums = new; rng = []
        for a, e in todo:
            k = a >= IPAGES; d = IPAGES*k; o = (a-d)*4096; rng.append((k, o, min((e-d)*4096, len(s.mem[k])) - o))
        s.halted(['dump %X %X p%d.bin' % ((s.arena if k else s.load) + o, n, i) for i, (k, o, n) in enumerate(rng)])
        for i, (k, o, n) in enumerate(rng): s.mem[k][o:o+n] = s.read(f'p{i}.bin')
        if s.opt.get('verify'): s.verify(new)
        total = struct.unpack_from('<I', cb, CB['ev_total'])[0]; ev = []
        for i in range(max(s.seen, total-512), total):
            e = struct.unpack_from('<BB7H', cb, CB['ring'] + (i & 511)*16); at = (e[7]*16 + e[6] - s.load) & 0xfffff
            ev.append((i, e[0], e[1], e[2:6], at, e[8]))
        s.seen = total; st = Stop(struct.unpack_from('<H', cb, CB['stop_reason'])[0], [s.event(x) for x in ev], cb)
        st.blocks = {'image': bytes(s.mem[0]), 'arena': bytes(s.mem[1]), 'low': cb[CB['low']:CB['low']+16], 'vram': s.read('tandy.bin' if tandy else 'fb.bin'), 'palette': re.sub(rb'^mode=.*?\n', b'', s.read('fb.bin.meta').replace(b'\r', b''))}
        return st
    def verify(s, sums):
        """a full dump must be equal to what the changed pages gave, and the gate must have the same sums as page_sums(). Except for
        the stack of the game, 1ca3:0832-0a34, which the gate itself uses after it has made the sums"""
        stack = range(0xca30 + 0x832, 0xca30 + 0xa34)
        s.halted(['dump %X %X v0.bin' % (s.load, IMAGE), 'dump %X %X v1.bin' % (s.arena, ARENA)])
        for k in (0, 1):
            d = s.read(f'v{k}.bin'); bad = [i for i in range(len(d)) if d[i] != s.mem[k][i] and not (k == 0 and i in stack)] if d != s.mem[k] else []
            if bad: raise Fault(f'{s.p.label}: stop {s.n}: change not noticed by the check sum: ' + ', '.join(f'{"image arena".split()[k]}+{i:x}' for i in bad[:8]))
            n = len(d)//4096; p = page_sums(np.frombuffer(d[:n*4096], np.uint8).reshape(n, 4096)); q = sums[IPAGES*k:][:n]
            if any(x != y for i, (x, y) in enumerate(zip(p, q)) if k or i != stack[0] >> 12): raise Fault(f'{s.p.label}: stop {s.n}: check sums of the gate and of page_sums() are different')
    def read(s, n):
        with open(f'{s.out}/{n}', 'rb') as f: return f.read()
    def event(s, x):
        i, k, sub, (a, b, c, d), at, tick = x; fn = s.p.func_at(at); r = LS and LS.event(k, sub, a, b, c, d, tick, fn)
        if r: return r
        if k == SITE: return (k, s.opt['at'][sub-1], tick, '')
        if k == SND: return (k, f'driver AX={a & 0xff00 if a >> 8 in (3, 10) else a:04x}' + (f' BL={b & 255:02x}' if a >> 8 == 1 else f' CX={c:04x} DX={d:04x}' if a >> 8 == 0 else ''), tick, fn)
        if k == DOS:
            bad = ' made to fail' if sub & 0x80 else ''; sub &= 0x7f
            if sub in (0x13, 0x24): return (k, (f'INT13 AX={a:04x}' if sub == 0x13 and a >> 8 else 'INT13 reset' if sub == 0x13 else f'critical error, INT24 answers {a:x}') + bad, tick, fn)
            nm = struct.pack('<HH', c, d).decode('latin1') if sub in (0x3c, 0x3d, 0x41) else ''
            return (k, f'INT21 AH={sub:02x}' + (f' "..{nm}"' if nm else '') + (f' CX={b:x}' if sub in (0x3f, 0x40) else '') + (f' -> {a:x}' if sub in (0x3c, 0x3d, 0x3f, 0x40, 0x48) else '') + bad, tick, fn)
        return (k, '', tick, fn)
    def where(s):
        """registers, place and stack of a stopped or hanging program"""
        try:
            s.halted(['dump %X %X cb.bin' % (s.cb, CB['end'])]); cb = s.read('cb.bin'); s.sock.sendall(b'regs\n'); t = s.drain(.3)
            r = {k: int(v, 16) for k, v in re.findall(r'(\w+)=([0-9A-F]+)', t)}; load = struct.unpack_from('<H', cb, CB['load_seg'])[0]*16
            sp = r['SS']*16 + (r['ESP'] & 0xffff); s.halted(['dump %X 80 stk.bin' % sp]); st = struct.unpack('<64H', s.read('stk.bin')); calls = []
            for i, v in enumerate(st):
                if s.p.map: 
                    if i+1 < 64 and load//16 <= st[i+1] < load//16 + len(s.p.img)//16: calls.append(s.p.func_at(st[i+1]*16 + v - load))
                elif v < DATA0: calls.append(s.p.func_at(v))
            total = struct.unpack_from('<I', cb, CB['ev_total'])[0]
            ev = [struct.unpack_from('<BB7H', cb, CB['ring'] + (i & 511)*16) for i in range(max(0, total-8), total)]
            return 'CS:IP %04X:%04X = %s. AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X. Possible callers: %s. Last events: %s' % (r['CS'], r['EIP'] & 0xffff, s.p.func_at(r['CS']*16 + (r['EIP'] & 0xffff) - load),
                *(r['E'+x] & 0xffff for x in ('AX', 'BX', 'CX', 'DX', 'SI', 'DI')), r['DS'], r['ES'], ', '.join(calls[:12]),
                '; '.join(EVN.get(e[0], '?') + ' ' + s.event((0, e[0], e[1], e[2:6], (e[7]*16+e[6]-load) & 0xfffff, e[8]))[1] for e in ev))
        except Exception as e: return f'(registers not readable: {e!r})'
    def shot(s, path, st): picture(st, s, path)
    def result_files(s):
        r = {}
        for f in glob.glob(s.drive + '/**/*', recursive=True):
            n = os.path.relpath(f, s.drive).upper().replace('\\', '/')
            if os.path.isfile(f) and s.stamp.get(n) != os.path.getmtime(f): r[n] = open(f, 'rb').read()
        for n in s.stamp:
            if not os.path.exists(f'{s.drive}/{n}'): r[n] = None
        return r
    def close(s):
        try: s.sock and s.sock.close()
        except OSError: pass
        if s.proc and s.proc.poll() is None:
            s.proc.kill()
            try: s.proc.wait(10)
            except Exception: pass
        if not s.opt.get('keep'): shutil.rmtree(s.drive, ignore_errors=True)

MODELS = dict(tandy=b'\xff\x0a\x10', pcjr=b'\xfd\x0a\x10')          # model, submodel and revision in the ROM of the emulated machines

class Port(Live):
    """the Windows build of the program (build/port/Trazere.exe, see port/src/harness.cpp). It starts at its first stop, after side A has told the segments"""
    EXE = ROOT + '/build/port/Trazere.exe'
    def __init__(s, prog, opt, out, files, side_b=False):
        s.p = prog; s.opt = opt; s.out = os.path.abspath(out); s.proc = None; s.n = 0; s.seen = 0; s.cb = 0x1000000; s.pokes = []; s.ref = None
        shutil.rmtree(s.out, ignore_errors=True); s.drive = s.out + '/drive'; os.makedirs(s.drive, exist_ok=True)
        for d in ('PACS', 'ROOMS', 'SPIT'): shutil.copytree(ROOT + '/game/' + d, f'{s.drive}/{d}')
        shutil.copy(ROOT + '/game/LEGEND.CFG', s.drive)
        if LS:
            open(s.drive + '/LSGATE.MUL', 'wb').write(LS.settings(opt))
            if LS.key == 'lboot':
                for n in lsprog.CHILDREN: open(f'{s.drive}/{n}.EXE', 'wb').close()
        for n, d in files.items(): open(f'{s.drive}/{n}', 'wb').write(d)
        for n in opt.get('missing', ()): os.remove(f'{s.drive}/{n}')
        cb = bytearray(CB['sums']); put = lambda n, v, k=0: struct.pack_into('<H', cb, CB[n]+k, v & 0xffff)
        put('stop_mask', opt['mask']); put('stop_count', 1); put('idle_limit', 32); put('mouse_x', 160); put('mouse_y', 100); put('page_count', IPAGES); put('arena_pages', APAGES); cb[CB['video_type']:CB['video_type']+4] = bytes((opt['video'], opt['locator'], opt['sound'], 3))
        open(s.drive + '/LSGATE.CFG', 'wb').write(cb); open(s.drive + '/LSGATE.SAV', 'wb').write(opt['block'])
        s.stamp = {os.path.relpath(f, s.drive).upper().replace('\\', '/'): os.path.getmtime(f) for f in glob.glob(s.drive + '/**/*', recursive=True) if os.path.isfile(f)}
    def watch(s, other):
        """side A; its last stop gives the segments, and the parts of the video memory that the game never writes"""
        s.ref = other; wait = other.wait
        def f(timeout): other.last_stop = wait(timeout); return other.last_stop
        other.wait = f
    def connect(s): pass
    def poke(s, lin, data): return [(lin, bytes(data))]
    def halted(s, cmds): s.pokes += cmds
    def resume(s, first=False): pass
    def start(s):
        a = s.ref.last_stop; w = lambda n: struct.unpack_from('<H', a.cb, CB[n])[0]; low = struct.unpack_from('<I', a.blocks['low'], 12)[0]
        s.err = open(s.out + '/stderr.txt', 'w+'); s.proc = subprocess.Popen([s.EXE, '--test', LS.key if LS else 'leggo', s.drive, '%x' % w('load_seg'), '%x' % w('save_seg'), '%x' % IMAGE, '%x' % ARENA, '1' if s.opt.get('fault') else '0', '%x' % low, '%x' % (w('save_seg') - 0x49), *s.opt['at']],      # below the environment of the test program
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=s.err, creationflags=0x08000000 if os.name == 'nt' else 0); end_with_me(s.proc)
        s.load = w('load_seg')*16; s.arena = w('arena_seg')*16
        if LS and s.opt['machine'] in MODELS: s.pokes.append((0xfe6f7, MODELS[s.opt['machine']]))
        for i, f in enumerate(s.opt.get('fail', ())): s.pokes.append((s.cb + CB['faults'] + i*16, fault_entry(*f)))
    def lost(s):
        try: s.proc.wait(5)
        except subprocess.TimeoutExpired: pass
        s.err.seek(0); return Fault(f'{s.p.label} has ended with code {s.proc.poll()}: ' + s.err.read()[-1500:])
    def wait(s, timeout):
        if not s.proc: s.start()
        for lin, d in s.pokes:
            if lin == s.cb + CB['call_req']:                    # Session.call: function by its offset in the original
                off = struct.unpack_from('<H', d, 4)[0]; n = struct.unpack_from('<H', d, 26)[0]; nm = next(k for k, (o, v) in s.p.func.items() if v == off)
                s.send(f'c {nm} {n} {" ".join("%x" % x for x in struct.unpack_from(f"<{n}H", d, 28))}\n'.encode())
            else: s.send(f'w {lin:x} {len(d):x}\n'.encode() + d)
        s.pokes = []; s.send(b'g\n'); done = threading.Event(); hang = []
        def guard():
            if not done.wait(timeout): hang.append(1); s.proc.kill()
        threading.Thread(target=guard, daemon=True).start()
        try: s.proc.stdin.flush(); r = [s.block() for _ in range(9)]
        except OSError: raise s.lost()
        except EOFError: raise Fault(f'{s.p.label}: no event for {timeout} s') if hang else s.lost()
        finally: done.set()
        cb, image, arena, mode, planes, a000, b800, dac, regs = r; s.n += 1; total = struct.unpack_from('<I', cb, CB['ev_total'])[0]; ev = []
        s.load = struct.unpack_from('<H', cb, CB['load_seg'])[0]*16; s.arena = struct.unpack_from('<H', cb, CB['arena_seg'])[0]*16
        for i in range(max(s.seen, total-512), total): e = struct.unpack_from('<BB7H', cb, CB['ring'] + (i & 511)*16); ev.append((i, e[0], e[1], e[2:6], 0, e[8]))
        s.seen = total; st = Stop(struct.unpack_from('<H', cb, CB['stop_reason'])[0], [s.event(x) for x in ev], cb); ref = s.ref.last_stop.blocks; mode = mode[0]; v = ref['vram']
        # the memory of the video card as the emulator keeps it; outside of the picture it has remains of text modes, which are taken from side A
        if s.opt['video'] in TANDY and not LS: v = b800
        elif 0xd <= mode <= 0x12: v = planes[:len(v)]
        elif mode == 0x13: x = np.zeros(len(v), np.uint8); i = np.arange(0x10000); x[(i & ~3) << 2 | i & 3] = np.frombuffer(a000, np.uint8); v = x.tobytes()
        elif mode == 4 and len(v) >= 0x10000: x = np.frombuffer(v, np.uint8).copy(); x[CGA_BYTES] = np.frombuffer(b800, np.uint8)[:0x4000]; v = x.tobytes()
        if LS and LS.key == 'lboot' and s.arena == struct.unpack_from('<H', s.ref.last_stop.cb, CB['save_seg'])[0]*16: arena = ref['arena']        # LBOOT has no save block yet
        pal = ref['palette'] if s.opt['machine'] not in ('vgaonly', 'svga_s3') else ''.join('pal %d %d %d %d\n' % (i, *dac[i*3:i*3+3]) for i in range(256)).encode()
        st.blocks = {'image': image, 'arena': arena, 'low': cb[CB['low']:CB['low']+16], 'vram': v, 'palette': pal}; return st
    def send(s, d): s.proc.stdin.write(d)
    def block(s):
        n = s.proc.stdout.read(4)
        if len(n) < 4: raise EOFError
        n = int.from_bytes(n, 'little'); d = s.proc.stdout.read(n)
        if len(d) < n: raise EOFError
        return d
    def where(s): return ''
    def close(s):
        if s.proc:
            if s.proc.poll() is None: s.proc.kill()
            s.proc.wait(10); s.proc.stdin.close(); s.proc.stdout.close(); s.err.close()
        if not s.opt.get('keep'): shutil.rmtree(s.drive, ignore_errors=True)

class Recorder:
    """keeps every stop of a side, each block as difference to the stop before"""
    def __init__(s): s.r = []; s.prev = {}
    def add(s, st):
        b = {}
        for k, v in st.blocks.items():
            p = s.prev.get(k)
            if p is v or p == v: b[k] = None
            elif p is None or len(p) != len(v): b[k] = (0, zlib.compress(v, 1))
            else: b[k] = (1, zlib.compress((np.frombuffer(v, np.uint8) ^ np.frombuffer(p, np.uint8)).tobytes(), 1))
        s.prev = st.blocks; s.r.append((st.reason, st.events, st.cb[:CB['ring']], b))
    def save(s, path, **kw):
        t = f'{path}.{os.getpid()}'
        with open(t, 'wb') as f: pickle.dump(dict(kw, stops=s.r), f)
        try: os.replace(t, path)
        except OSError: os.remove(t)                            # another process reads the file just now; it stays as it is

class Recorded:
    """a side that only plays back a recording"""
    def __init__(s, prog, d): s.p = prog; s.d = d; s.i = 0; s.prev = {}; s.load = s.arena = 0
    def connect(s): pass
    def resume(s, first=False): pass
    def halted(s, cmds): pass
    def poke(s, lin, data): return []
    def wait(s, timeout):
        if s.i >= len(s.d['stops']): raise Fault(f'{s.p.label}: end of the recording')
        a, e, cb, b = s.d['stops'][s.i]; s.i += 1; r = {}
        for k, v in b.items():
            if v is None: r[k] = s.prev[k]
            else:
                x = zlib.decompress(v[1]); r[k] = x if not v[0] else (np.frombuffer(x, np.uint8) ^ np.frombuffer(s.prev[k], np.uint8)).tobytes()
        s.prev = r; s.load = struct.unpack_from('<H', cb, CB['load_seg'])[0]*16; s.arena = struct.unpack_from('<H', cb, CB['arena_seg'])[0]*16
        return Stop(a, e, cb, r)
    def shot(s, path, st): picture(st, s, path)
    def result_files(s): return s.d['files']
    def close(s): pass

TANDY = 1, 2, 3                                                 # video types with 160 bytes a row in 4 banks at B800; the emulator is a Tandy then
CGA_BYTES = (np.arange(0x4000) & ~1) << 2 | np.arange(0x4000) & 1
VGA16 = [0, 1, 2, 3, 4, 5, 20, 7] + list(range(56, 64))
CHAIN4 = (np.arange(64000) & ~3) << 2 | np.arange(64000) & 3      # place of a mode 13h pixel in the memory of the emulated card
def picture(st, side, path):
    """PNG of the visible page"""
    from PIL import Image
    v = st.blocks['vram']; pal = [int(x) for l in st.blocks['palette'].decode().split('\n') if l.startswith('pal') for x in l.split()[2:5]]; pal = [min(255, x << 2) for x in pal] if max(pal) < 64 else pal
    if side.vtype == 8: im = Image.fromarray(np.frombuffer(v, np.uint8)[CHAIN4].reshape(200, 320), 'P'); im.putpalette(pal)
    elif side.vtype >= 4:                                      # planar 320x200: DOSBox keeps the four planes of a byte side by side
        t = side.p.sym('visible_page_toggle') if not LS else None; page = 0 if LS and LS.key in ('intro', 'lboot') else 0 if LS and st.blocks['image'][side.p.sym('draw_page_segment')+1] & 8 else 0x8000*4 if LS else 0x8000*4 if t is not None and st.blocks['image'][t] & 8 else 0; a = np.frombuffer(v[page:page+32000], np.uint8).reshape(200, 40, 4)
        bits = np.unpackbits(a, axis=2).reshape(200, 40, 4, 8); im = Image.fromarray((bits[:, :, 0] + 2*bits[:, :, 1] + 4*bits[:, :, 2] + 8*bits[:, :, 3]).reshape(200, 320).astype(np.uint8), 'P')
        im.putpalette([c for i in VGA16 for c in pal[i*3:i*3+3]] if side.vtype == 7 else [c for i in range(16) for c in ((170*(i >> 2 & 1) + 85*(i >> 3)), (170*(i >> 1 & 1) + 85*(i >> 3)), (170*(i & 1) + 85*(i >> 3)))])
    elif side.vtype in TANDY and len(v) == 0x8000:
        a = np.frombuffer(v, np.uint8); a = np.stack([a[(y & 3)*0x2000 + (y >> 2)*160:][:160] for y in range(200)]); im = Image.fromarray(np.stack([a >> 4, a & 15], 2).reshape(200, 320), 'P')
        im.putpalette([c for i in range(16) for c in ((170*(i >> 2 & 1) + 85*(i >> 3)), (170*(i >> 1 & 1) + 85*(i >> 3)), (170*(i & 1) + 85*(i >> 3)))])
    elif not side.vtype:                                       # mode 4: two planes hold the even and odd bytes of a row, the odd rows are 2000h further
        a = np.frombuffer(v, np.uint8)[CGA_BYTES]
        im = Image.fromarray(np.stack([np.repeat(a[(y & 1)*0x2000 + (y >> 1)*80:][:80], 4) >> np.tile([6, 4, 2, 0], 80) & 3 for y in range(200)]).astype(np.uint8), 'P'); im.putpalette([0, 0, 0, 85, 255, 255, 255, 85, 255, 255, 255, 255])
    else: im = Image.frombytes('L', (256, len(v)//256), v)
    im.convert('RGB').resize((im.width*2, im.height*2), Image.NEAREST).save(path)

# ------------------------------------------------------------------ comparison
class Ignore:
    def __init__(s, path=None):
        path = path or ROOT + f'/scripts/lockstep_ignore{"_" + LS.key if LS else ""}.txt'
        s.var = set(); s.rng = []; s.blk = []; s.ev = set(); s.drv = {}
        for l in open(path, encoding='utf8'):
            f = l.split('#')[0].split()
            if not f: continue
            if f[0] == 'var': s.var.add(f[1])
            elif f[0] == 'range': s.rng.append(tuple(int(x, 16) for x in f[1:4]))
            elif f[0] == 'block': s.blk.append((f[1], int(f[2], 16), int(f[3], 16)))
            elif f[0] == 'event': s.ev.add(f[1])
            else: raise Fault('lockstep_ignore.txt: ' + l)

def low(off):
    """place of a variable of segment 0 in the block 'low'; None for the interrupt vectors, which are not recorded"""
    return off-0x4f0 if 0x4f0 <= off < 0x4f8 else off-0x200+8 if 0x200 <= off < 0x204 else off-0x463+12 if 0x463 <= off < 0x467 else None

class Compare:
    def __init__(s, pa, pb, ign):
        s.pa, s.pb, s.ign = pa, pb, ign; s.mask = np.zeros(IMAGE, bool)             # True = compared
        for sg, nm in SEGS.items(): b = (sg-0x1000)*16; s.mask[b:b+ABI['segs']['%x' % sg]] = True
        for sg, a, e in ign.rng: b = (sg-0x1000)*16; s.mask[b+a:b+e] = False
        s.main = None; v = [(k, SYM[k][3]) for k in SYM if SYM[k][0] == 0x1000 and k in pa.addr and k in pb.addr]; s.missing = [k for k in pa.addr if k not in pb.addr]
        s.ia = np.concatenate([np.arange(pa.addr[k], pa.addr[k]+n) for k, n in v]); s.ib = np.concatenate([np.arange(pb.addr[k], pb.addr[k]+n) for k, n in v]); s.iv = [(k, j) for k, n in v for j in range(n)]
    def blocks(s, a, b):
        """[(name, place, value a, value b)] of all differing data; the bytes of one item are joined"""
        A, B = a.blocks, b.blocks; out = []; done = set()
        def add(name, place, va, vb):
            if name not in done: done.add(name); out.append((name, place, va, vb))
        if s.main is None: s.main = a.w('load_seg')
        if a.w('load_seg') != s.main: A, B = (dict(q, image=bytes(IMAGE)) for q in (A, B))      # LBOOT: one of its programs is running, with its own names
        x, y = (np.frombuffer(q['image'], np.uint8) for q in (A, B))
        for i in np.nonzero(x[s.ia] != y[s.ib])[0][:4000]:
            k, j = s.iv[i]; p, z, o = TYPES.name_at(SYM[k][2], j)
            if k in s.ign.var or k + re.sub(r'\[\d+\]', '', p) in s.ign.var: continue
            ra, rb = s.pa.addr[k]+j-o, s.pb.addr[k]+j-o; add(k + p, '1000:%04x' % (SYM[k][1]+j-o), A['image'][ra:ra+z], B['image'][rb:rb+z])
        if A['image'][DATA0:] != B['image'][DATA0:]:
            for i in np.nonzero((x != y) & s.mask)[0][:4000]:
                if int(i) < DATA0: continue
                sg = max(g for g in SEGS if (g-0x1000)*16 <= i); off = int(i) - (sg-0x1000)*16; st, k, inside = symbol_at(sg, off)
                if inside:
                    p, z, o = TYPES.name_at(SYM[k][2], off - st); z = min(z, 32); nm = k + p
                    if k in s.ign.var or k + re.sub(r'\[\d+\]', '', p) in s.ign.var: continue
                else: nm = f'unnamed {sg:x}:{off:04x} ({k}+{off - st:x})'; z, o = 1, 0
                add(nm, f'{sg:x}:{off-o:04x}', A['image'][i-o:i-o+z], B['image'][i-o:i-o+z])
        if A['low'] != B['low']:
            for k, (sg, off, t, z) in SYM.items():
                o = low(off) if sg == 0 else None
                if o is not None and k not in s.ign.var and A['low'][o:o+z] != B['low'][o:o+z]: add(k, '0000:%04x' % off, A['low'][o:o+z], B['low'][o:o+z])
        if A['arena'] != B['arena']:
            seg = a.w('arena_seg'); par = [(0, 'save_block')]; c = 0xf00                # blocks in the order in which the game asks for them
            for n, k in LS.blocks if LS else ((0x7d0, 'work_buffer'), (0x2f8 if a.cb[CB['video_type']+2] < 2 else 0x18d, 'sound_driver_block'), (0x2bf if a.cb[CB['video_type']+2] == 1 else 0x435, 'music_data')): par.append((c*16, k)); c += n+1
            par.append((c*16, 'free')); x, y = (np.frombuffer(q['arena'], np.uint8) for q in (A, B)); last = {}
            code = [(q+u, q+e) for k, v in s.ign.drv.items() if (q := bytes(A['arena']).find(k) - 1) >= 0 for u, e in v]       # --driver-b
            for i in np.nonzero(x != y)[0]:
                j = bisect.bisect_right(par, (int(i), '\xff')) - 1
                if any(par[j][1] == n and u <= i - par[j][0] < e for n, u, e in s.ign.blk): continue
                if any(u <= i < e for u, e in code): continue
                last.setdefault(j, []).append(int(i) - par[j][0])
            for j, l in last.items():
                if par[j][1] in s.ign.var: continue
                for o in l[:6]: i = par[j][0]+o; add(f'{par[j][1]}+{o:04x}' + (f' ({len(l)} bytes differ)' if o == l[0] else ''), f'{seg + par[j][0]//16:x}:{o:04x}', A['arena'][i:i+1], B['arena'][i:i+1])
        if A['vram'] != B['vram'] and 'vram' not in s.ign.var:
            x, y = (np.frombuffer(q['vram'], np.uint8) for q in (A, B)); d = np.nonzero(x != y)[0]; i = int(d[0]); n = (i >> 2 & ~3 | i & 3); add(f'video memory ({len(d)} bytes differ, first at offset {n:#x}, in mode 13h x={n % 320} y={n//320})', 'a000:%04x' % (n & 0xffff), A['vram'][i:i+8], B['vram'][i:i+8])
        if A['palette'] != B['palette']:
            for u, v in zip(A['palette'].split(b'\n'), B['palette'].split(b'\n')):
                if u != v: add('palette entry ' + u.split()[1].decode(), '-', u, v); break
        return out
    def events(s, a, b):
        """first difference of the two event lists since the last stop"""
        f = lambda e: [(x[0], x[1], x[2]) for x in e if EVN[x[0]] not in s.ign.ev]
        x, y = f(a.events), f(b.events)
        if x == y: return None
        i = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y))); g = lambda l: f'{EVN[l[i][0]]} {l[i][1]} (tick {l[i][2]})' if i < len(l) else '(nothing)'
        return f'event {i+1} since the last stop: {g(x)}  |  {g(y)}'

def show(v):
    if isinstance(v, bytes) and len(v) in (1, 2, 4): return f'{int.from_bytes(v, "little"):0{len(v)*2}x}'
    return v.hex(' ') if v[:3] != b'pal' else v.decode()

# ------------------------------------------------------------------ scenario
SC = dict(esc=1, minus=0xc, equals=0xd, backspace=0xe, tab=0xf, enter=0x1c, ctrl=0x1d, lshift=0x2a, comma=0x33, period=0x34, slash=0x35, space=0x39, lalt=0x38, capslock=0x3a, rshift=0x36, kpstar=0x37, numlock=0x45, scrolllock=0x46, home=0x47, up=0x48, pgup=0x49, kpminus=0x4a,
          left=0x4b, kp5=0x4c, right=0x4d, kpplus=0x4e, end=0x4f, down=0x50, pgdn=0x51, ins=0x52)
for i, c in enumerate('1234567890'): SC[c] = i+2
for r, l in ((0x10, 'qwertyuiop'), (0x1e, 'asdfghjkl'), (0x2c, 'zxcvbnm')):
    for i, c in enumerate(l): SC[c] = r+i
for i in range(10): SC[f'f{i+1}'] = 0x3b+i
# start_dungeon arguments: last level, level bonus, tiles (from the callers in the town code)
DUNGEONS = {0: (1, 1, 'tilesets_guild_cellar'), 1: (7, 1, 'tilesets_fagranc'), 2: (4, 2, 'tilesets_dark_tower'), 3: (0, 4, 'tilesets_sewer'), 4: (1, 5, 'tilesets_moonhenge'), 5: (1, 8, 'tilesets_unshrine'), 6: (2, 9, 'tilesets_king')}
DEFAULT = dict(video=8, sound=0, locator=1, cycles=30000, machine='vgaonly', at=[], block=b'', mask=1 << WAIT | 1 << IDLE | 1 << CALL, every=1, timeout=40)

def find_scenario(n):
    for p in (n, f'{SCN}/{n}', f'{SCN}/{n}.txt'):
        if os.path.isfile(p): return p
    raise Fault(f'no scenario {n}')
def find_directory(n):
    """names of the last directories of a scenario; empty when it does not exist"""
    try: return os.path.dirname(os.path.abspath(find_scenario(n))).lower().replace('\\', '/').split('/')[-1:]
    except Fault: return []
def load_scenario(path, depth=0):
    """options (set lines), preloaded files, commands [(line number, words)]"""
    opt = dict(DEFAULT, block=party_block()); files = {}; cmds = []; stack = []
    for n, l in enumerate(open(path, encoding='utf8'), 1):
        w = l.split('#')[0].split()
        if not w: continue
        def f(p):
            for q in (p, os.path.join(os.path.dirname(os.path.abspath(path)), p), f'{SCN}/{p}', f'{SCN}/saves/{p}', f'{SCN}/saves/{p}.sav'):
                if os.path.isfile(q): return open(q, 'rb').read()
            raise Fault(f'{path}:{n}: no file {p}')
        if w[0] == 'set':
            if w[1] == 'load': opt['block'] = f(w[2])
            elif w[1] == 'at': opt['at'] = opt['at'] + w[2:]
            elif w[1] == 'stop': opt['mask'] |= sum(1 << k for k, v in EVN.items() if v.lower() in w[2:])
            elif LS and w[1] == 'machine': opt[w[1]] = w[2]
            elif LS and w[1] == 'config': files['LEGEND.CFG'] = LS.config(w[2:])
            elif LS and w[1] == 'missing': opt['missing'] = tuple(w[2:])
            elif LS and w[1] == 'rebuilt': opt['rebuilt'] = tuple(w[2:])
            elif w[1] == 'party' and not LS: opt['block'] = party_block(w[3:], number(w[2]))
            elif w[1] == 'fail': opt['fail'] = opt.get('fail', ()) + (w[2:],); opt['fault'] = True
            elif w[1] in ('video', 'sound', 'locator', 'every', 'cycles', 'timeout'): opt[w[1]] = number(w[2])
            else: raise Fault(f'{path}:{n}: set {w[1]}?')
        elif w[0] == 'file': files[w[1].upper()] = f(w[2])
        elif w[0] == 'include':
            if depth > 8: raise Fault(f'{path}:{n}: include goes in a circle')
            q = os.path.join(os.path.dirname(os.path.abspath(path)), w[1]); q = next((x for x in (q, q + '.txt') if os.path.isfile(x)), None) or find_scenario(w[1])
            o, g, c = load_scenario(q, depth + 1); files.update(g); cmds += c; new = dict(DEFAULT, block=party_block())
            opt.update({k: (opt['at'] + v if k == 'at' else opt['mask'] | v if k == 'mask' else v) for k, v in o.items() if v != new.get(k)})
        elif w[0] == 'repeat': stack.append((number(w[1]), cmds)); cmds = []
        elif w[0] == 'end': k, up = stack.pop(); cmds = up + cmds*k
        else:
            cmds.append((n, w))
            if w[0] in ('fail', 'missing', 'diskfull'): opt['fault'] = True
    if stack: raise Fault('repeat without end')
    return opt, files, cmds

class Session:
    """plays a scenario on one or two sides"""
    def __init__(s, sides, cmp, opt, cmds, out, name, keep_going=False, record=(), quiet=False):
        s.sides, s.cmp, s.opt, s.cmds, s.out, s.name = sides, cmp, opt, cmds, out, name; s.n = 0; s.line = 0; s.st = None; s.fail = []; s.frames = 0; s.keep = keep_going; s.known = set(); s.rec = [Recorder() if i in record else None for i in range(len(sides))]
        s.q = 0; s.saves = []; s.calls = False; s.t0 = time.time(); s.quiet = quiet; s.nev = 0; s.failed = 0; s.faults = opt.get('fail', ()); s.nfault = len(s.faults); s.failing = [(0, w) for w in s.faults]; s.pend = [[] for _ in sides]; s.recent = [[] for _ in sides]
        for x in sides: x.vtype = 7 if LS and opt['video'] == 8 else opt['video']
    # ---- running to the next stop
    def step(s, count=1, mask=None):
        if LS and s.st and s.st[0].reason == EXIT: return EXIT  # the program has ended
        for i, x in enumerate(s.sides):
            if s.st:
                cb = x.cb if isinstance(x, Live) else 0; x.halted(s.pend[i] + x.poke(cb + CB['stop_mask'], struct.pack('<HH', mask or s.opt['mask'], count)))
            s.pend[i] = []; x.resume(first=s.st is None)
        r = []
        for i, x in enumerate(s.sides):
            try: r.append(x.wait(s.opt['timeout']))
            except Fault as e:
                if len(s.sides) == 2 and i == 0:               # is the other side alive?
                    try: x2 = s.sides[1].wait(5); e = Fault(f'{e}\n  {s.sides[1].p.label} reached {EVN.get(x2.reason)}')
                    except Fault as e2: e = Fault(f'{e}\n{e2}')
                raise e
        s.st = r; s.n += 1; s.frames += sum(1 for e in r[0].events if e[0] == WAIT); s.nev += len(r[0].events); s.failed += sum('made to fail' in str(e[1]) for e in r[0].events)
        for i, a in enumerate(r):
            s.recent[i] = (s.recent[i] + a.events)[-12:]
            if s.rec[i]: s.rec[i].add(a)
        for i, a in enumerate(r):
            if a.reason in (STUB, CRSH, FAIL):
                x = s.sides[i]; at = (a.w('at_cs')*16 + a.w('at_ip') - x.load) & 0xfffff
                raise Fault(f'{x.p.label}: {"INT 3, function without a body or lost program" if a.reason == STUB else "divide error or illegal instruction" if a.reason == CRSH else "start failed"} at {a.events[-1][3] if a.reason == CRSH and a.events else x.p.func_at(at - (a.reason == STUB))}'
                            f'{" (stub)" if x.p.func_at(at-1).split("+")[0] in x.p.stubs else ""}, stop {s.n}, scenario line {s.line}. ' + (x.where() if isinstance(x, Live) else '') + s.diverged_text(r))
        if len(r) == 2: s.compare(r)
        return r[0].reason
    def diverged_text(s, r):
        if len(r) < 2: return ''
        d = s.cmp.blocks(*r); return '\n  data differences at this point: ' + (', '.join(x[0] for x in d[:8]) or 'none')
    def compare(s, r):
        ev = s.cmp.events(*r); d = [x for x in s.cmp.blocks(*r) if x[0] not in s.known] if r[0].reason != EXIT or LS else []
        if LS and r[0].reason == r[1].reason == EXIT and r[0].w('exit_code') & 255 != r[1].w('exit_code') & 255: ev = f'exit codes {r[0].w("exit_code") & 255:02x} | {r[1].w("exit_code") & 255:02x}'
        if ev in s.known: ev = None
        if r[0].reason != r[1].reason and not ev: ev = f'stopped at {EVN[r[0].reason]} | {EVN[r[1].reason]}'
        if not ev and not d: return
        os.makedirs(s.out, exist_ok=True); L = [f'DIVERGENCE in {s.name}: stop {s.n} (frame {s.frames}, tick {r[0].w("ticks")}), scenario line {s.line}, reached by {EVN[r[0].reason]}', f'  A = {s.sides[0].p.label}, B = {s.sides[1].p.label}']
        if ev: L.append('  ' + ev)
        if d: L.append(f'  {len(d)} variables differ:'); L += [f'    {n:44} {p:10} A {show(a):24} B {show(b)}' for n, p, a, b in d[:60 if not s.keep else 25]]
        for i, x in enumerate(s.sides): L.append(f'  last events of {"AB"[i]}: ' + '; '.join(f'{EVN[e[0]]} {e[1]} t{e[2]} {e[3]}'.replace('  ', ' ') for e in s.recent[i][-8:]))
        for i, x in enumerate(s.sides):
            for k, v in r[i].blocks.items(): open(f'{s.out}/{"AB"[i]}_{s.n}_{k}.bin', 'wb').write(v)
            try: x.shot(f'{s.out}/{"AB"[i]}_{s.n}.png', r[i])
            except Exception as e: L.append(f'  no picture: {e}')
        L.append(f'  dumps and pictures: {s.out}/[AB]_{s.n}_*.bin, [AB]_{s.n}.png'); t = '\n'.join(L); s.fail.append(t)
        if not s.keep or len(s.fail) > 40: raise Fault(t)
        s.known |= {x[0] for x in d} | {ev}
    # ---- values
    def where(s, path):
        m = re.fullmatch(r'(\w+)((?:\[[^\]]+\]|\.\w+)*)(?:\+(\w+))?', path)
        if not m or m[1] not in SYM: raise Fault(f'unknown variable {path}')
        off, z, t = TYPES.path(SYM[m[1]][2], m[2]); return m[1], off + int(m[3] or '0', 0), z if not m[3] else 1
    def get(s, path, i=0, size=None):
        k, off, z = s.where(path); z = size or z; b = s.st[i].blocks
        if SYM[k][0] == 0: return int.from_bytes(b['low'][low(SYM[k][1]+off):][:z], 'little')
        a = s.sides[i].p.sym(k) + off; return int.from_bytes(b['image'][a:a+z], 'little')
    def set(s, path, values, size=None, only=None):
        k, off, z = s.where(path)
        if len(values) > 1 and '+' not in path: b, n = TYPES.split(TYPES.path(SYM[k][2], path[len(k):])[2]); z = TYPES.sizeof(b)    # several values: consecutive items
        z = size or z; d = b''.join((v & (1 << 8*z)-1).to_bytes(z, 'little') for v in values)
        for i, x in enumerate(s.sides):
            if only is not None and i != only: continue
            if isinstance(x, Live):
                lin = SYM[k][1]+off if SYM[k][0] == 0 else x.load + x.p.sym(k) + off; s.pend[i] += x.poke(lin, d)
            b = s.st[i].blocks; n = 'low' if SYM[k][0] == 0 else 'image'; a = low(SYM[k][1]+off) if n == 'low' else x.p.sym(k)+off; b[n] = b[n][:a] + d + b[n][a+len(d):]     # later commands see the new value
    def input(s, ops):
        """append to the input queue of both sides"""
        for i, x in enumerate(s.sides):
            if not isinstance(x, Live): continue
            h, t = s.st[i].w('q_head'), s.st[i].w('q_tail')
            if h == t: h = t = 0
            if t + len(ops)*8 > 480: raise Fault('input queue full: wait between the inputs')
            for op in ops: s.pend[i] += x.poke(x.cb + CB['queue'] + t, struct.pack('<4H', *(op + (0,)*(4-len(op))))); t += 8
            s.pend[i] += x.poke(x.cb + CB['q_head'], struct.pack('<HH', h, t)); c = bytearray(s.st[i].cb); struct.pack_into('<HH', c, CB['q_head'], h, t); s.st[i].cb = bytes(c)
        s.q = 1
    def call(s, name, args):
        if name not in FUN: raise Fault(f'unknown function {name}')
        ad, f = FUN[name]; bad = set(args) - {a[1] for a in f['args']} - set(REGS)
        if bad: raise Fault(f'{name} has no argument {bad}: {[a[1] for a in f["args"]]}')
        for i, x in enumerate(s.sides):
            if not isinstance(x, Live): continue
            sg = x.load >> 4; r = dict.fromkeys(REGS, 0); r['DS'] = r['ES'] = sg + 0x24bf; stack = []
            for reg, nm, z, ty in f['args']:
                v = args.get(nm, 0)
                if reg in r: r[reg] = v & 0xffff
                elif reg[0]+'X' in r: r[reg[0]+'X'] |= (v & 255) << (8 if reg[1] == 'H' else 0)
                stack += [v & 0xffff] if z <= 2 else [v & 0xffff, v >> 16 & 0xffff]
            fs, fo = x.p.func.get(name, (None, None))
            if fs is None: raise Fault(f'{x.p.label} has no function {name}')
            s.pend[i] += x.poke(x.cb + CB['call_req'], struct.pack('<HHHH9H', 1, 1 if x.p.map else 0, fo, sg + fs, *(r[k] for k in REGS)) + struct.pack('<H8H', len(stack), *(stack + [0]*8)[:8]))
        s.q = 1
    # ---- commands
    def wait(s, n, what='wait'):
        """n frames, or until the game waits for input"""
        while n > 0:
            if s.st[0].reason == IDLE and not s.q: return IDLE
            f0 = s.frames; k = min(n, s.opt['every']); s.q = 0; r = s.step(k)
            if r == EXIT: return EXIT
            n -= s.frames - f0
            if r == IDLE and s.st[0].w('q_head') == s.st[0].w('q_tail'): return IDLE
        return WAIT
    def play(s):
        s.step()
        for s.line, w in s.cmds: 
            try: getattr(s, 'do_' + w[0], s.unknown)(*w[1:])
            except (TypeError, ValueError) as e: raise Fault(f'scenario line {s.line} "{" ".join(w)}": {e}')
        if s.st[0].reason != EXIT and (any(s.pend) or s.q): s.wait(2)
        if s.failed < len(s.failing): raise Fault(f'{len(s.failing)} fail commands, but only {s.failed} calls were made to fail')
    def unknown(s, *a): raise Fault(f'scenario line {s.line}: unknown command')
    def do_wait(s, n='1', *a):
        if n == 'idle':
            for _ in range(400):
                if s.wait(1) == IDLE: return
            raise Fault(f'line {s.line}: the game does not wait for input within 400 frames')
        if n == 'exit':
            for _ in range(200):
                if s.wait(1) == EXIT: return
            raise Fault(f'line {s.line}: the program does not end')
        s.wait(number(n))
    def test(s, path, op, val, i=0):
        a, b = s.get(path, i), number(val); return dict(zip(('==', '!=', '<', '>', '<=', '>=', '&', '!&'), (a == b, a != b, a < b, a > b, a <= b, a >= b, a & b != 0, a & b == 0)))[op]
    def do_until(s, path, op, val, *a):
        for _ in range(number(a[1]) if a else 1000):
            if s.test(path, op, val): return
            if s.wait(1) == IDLE and not s.test(path, op, val): break
        if not s.test(path, op, val): raise Fault(f'line {s.line}: {path} {op} {val} not reached, it is {s.get(path):x}')
    def do_expect(s, path, op, val):
        for i, x in enumerate(s.sides):
            if not s.test(path, op, val, i): raise Fault(f'line {s.line}: expect {path} {op} {val} fails on {x.p.label}: it is {s.get(path, i):#x}')
    def do_key(s, *names):
        for n in names: c = s.scancode(n); s.input([(1, c), (3, 2), (1, c | 0x80), (3, 1)])
    def scancode(s, n):
        c = SC.get(n.lower())
        if c is None and not re.fullmatch('0x[0-9a-fA-F]+', n): raise Fault(f'line {s.line}: unknown key {n}')
        return int(n, 16) if c is None else c
    def do_press(s, *names): s.input([(1, s.scancode(n)) for n in names] + [(3, 1)])
    def do_release(s, *names): s.input([(1, s.scancode(n) | 0x80) for n in names] + [(3, 1)])
    def do_hold(s, name, n): c = s.scancode(name); s.input([(1, c), (3, number(n)), (1, c | 0x80), (3, 1)])
    def point(s, a):
        """x y | AREA[n] [dx dy] (centre of the rectangle, or dx dy from its corner)"""
        if re.fullmatch(r'(0x)?\w+', a[0]) and a[0] not in SYM: return number(a[0]), number(a[1])
        x0, x1, y0, y1 = (s.get(f'{a[0]}.{f}') for f in [x[1] for x in TYPES.fields['HotArea']])
        return (x0+number(a[1]), y0+number(a[2])) if len(a) > 2 else ((x0+x1)//2, (y0+y1)//2)
    def do_move(s, *a): x, y = s.point(a); s.input([(2, x, y, 0), (3, 1)])
    def do_click(s, *a): x, y = s.point(a); s.input([(2, x, y, 0), (3, 1), (2, x, y, 1), (3, 2), (2, x, y, 0), (3, 1)])
    def do_buttons(s, n, *a): x, y = s.point(a); s.input([(2, x, y, number(n)), (3, 1)])
    def do_poke(s, path, *v): s.set(path, [s.get(x[1:]) if x[0] == '@' else number(x) for x in v if x != '='])
    def do_pokeb(s, path, *v):
        """on side B only: proves that a difference is found"""
        if len(s.sides) == 2: s.set(path, [number(x) for x in v if x != '='], only=1)
    def do_call(s, name, *a): s.call(name, {k: number(v) for k, v in (x.split('=') for x in a)})
    def do_fail(s, op, *a):
        """makes DOS calls go wrong from now on (fault_entry); off = no more"""
        if op == 'off': i = 0; d = bytes(128)
        else: i = s.nfault; s.nfault += 1; s.failing.append((s.line, op)); d = fault_entry(op, *a)
        if op == 'off': s.nfault = 0
        if i > 7: raise Fault('more than 8 fail commands: fail off first')
        for j, x in enumerate(s.sides):
            if isinstance(x, Live): s.pend[j] += x.poke(x.cb + CB['faults'] + i*16, d)
    def do_missing(s, *names):
        for n in names: s.do_fail('open', n, 'times', '0')
    def do_diskfull(s, short='0', sectors='0'): s.do_fail('write', 'short', short, 'times', '0'); s.do_fail('free', 'sectors', sectors, 'times', '0')
    def do_remove(s, name):
        """the file disappears from the drive"""
        for x in s.sides:
            if isinstance(x, Live): os.remove(f'{x.drive}/{name}')
    def do_every(s, n): s.opt['every'] = number(n)
    def do_shot(s, name):
        os.makedirs(s.out, exist_ok=True)
        for i, x in enumerate(s.sides): x.shot(f'{s.out}/{name}_{"AB"[i]}.png', s.st[i])
    def do_snap(s, name):
        os.makedirs(s.out, exist_ok=True)
        for i, x in enumerate(s.sides):
            for k, v in s.st[i].blocks.items(): open(f'{s.out}/{name}_{"AB"[i]}_{k}.bin', 'wb').write(v)
    def do_savefile(s, name, keep=None):
        """checked when the scenario has ended: the game must have written this file; the one of the original is kept as saves/KEEP.sav"""
        s.saves.append((name.upper(), keep))
    def do_print(s, *a): print(f'  {s.name}:{s.line} frame {s.frames}: ' + ' '.join(f'{p}={s.get(p):x}' for p in a), flush=True)
    def do_town(s, n):
        """put the party on site n of the overland map and let it arrive"""
        n = number(n); c = s.get(f'site_node[{n}]'); s.set('party_mob.grid', [c >> 4 | (c & 15) << 8], 2); s.set('party_mob.dest', [0xffff], 2); s.set('party_mob.wait_timer', [1]); s.set(f'site_garrison[{n}]', [s.get(f'site_garrison[{n}]') & 0x7fff]); s.q = 1
    def do_dungeon(s, d, level=None, room=None, cell=None):
        """from the overland map into a dungeon, by its own entry or by the given level, room (xy) and party cell (xy)"""
        d = number(d); last, bonus, tiles = DUNGEONS[d]
        for i, v in enumerate((level, room, cell)):
            if v is not None: s.set(f'dungeon_entry_table+{d*4+i}', [number(v)], 1)
        s.call('start_dungeon', dict(last_level=last, level_bonus=bonus, dungeon=d, tilesets=number(tiles)))

# ------------------------------------------------------------------ commands
def cache_key(cmds, opt, files, prog):
    h = hashlib.md5(); h.update(repr((VERSION, sorted((k, v) for k, v in opt.items() if k not in ('keep', 'timeout', 'verify')), sorted(files.items()), prog.sum)).encode()); h.update(gate('fault' in opt)); h.update(repr(cmds).encode()); LS and h.update(repr((lsprog.PROGRAMS[LS.key], LS.settings(opt))).encode()); return h.hexdigest()

# code of the original drivers, found by their bytes from offset 1 on (byte 0 is the INT 3 of the gate); the rebuilt ones have their data in the same places
DRIVER_CODE = {bytes.fromhex('06505152535556579cfc8be88cc8'): ((0, 0xfa), (0xfc, 0x604), (0xb8a, 0xb96), (0xcb0, 0x1419), (0x1666, 0x1fb6), (0x220c, 0x2964), (0x2a03, 0x2f80)),     # S00.BIN
               bytes.fromhex('6700cbe83701cb'): ((0, 8), (0x6a, 0x7fd), (0x80f, 0x877))}                                             # R42.BIN, R41
def driver_files(d):
    """the rebuilt sound drivers in directory d (--driver-b), for the drive of side B; they have the original's names, sizes and data offsets"""
    return {f'PACS/{n}': open(f'{d}/{n}', 'rb').read() for n in ('S00.BIN', 'R42.BIN', 'R41.PAC', 'R42.PAC') if os.path.exists(f'{d}/{n}')}
WRITTEN = {}                                                     # files of the scenarios played, one dictionary per side
def play(path, progs, out, a, record=()):
    out = claim(out)
    try:
        with slots.slot('emulator'): return play_in(path, progs, out, a, record)      # limit for the whole machine
    finally: release(out)
def play_in(path, progs, out, a, record):
    """returns (ok, text)"""
    name = os.path.splitext(os.path.basename(path))[0]; opt, files, cmds = load_scenario(path); opt['at'] = opt['at'] + list(a.at or [])
    if a.present: opt['mask'] |= 1 << PRES
    if a.cycles: opt['cycles'] = a.cycles
    if a.video is not None: opt['video'] = a.video; name += f'@v{a.video}'
    if opt['video'] in TANDY and not LS: opt['machine'] = 'tandy'
    opt['keep'] = a.keep; opt['verify'] = a.verify; sides = []; ses = None; t0 = time.time(); res = 'ERROR'; text = ''; cached = False
    rec = f'{TMP}/cache/{hashlib.md5(os.path.abspath(path).lower().encode()).hexdigest()[:8]}_{name}.pkl'; key = cache_key(cmds, opt, files, progs[0]) if len(progs) == 2 else None
    try:
        for i, p in enumerate(progs):
            o = dict(opt)
            if i == 1 and a.cycles_b: o['cycles'] = a.cycles_b
            if a.cover and not p.map and i == 0: o['cover'] = True
            if i == 0 and len(progs) == 2 and not a.fresh and not a.cover and not a.verify and os.path.exists(rec):
                d = pickle.load(open(rec, 'rb'))
                if d['key'] == key: sides.append(Recorded(p, d)); cached = True; continue
            mine = {**files, **a.swap[i]} if getattr(a, 'swap', None) else files
            if i == 1 and a.driver_b: mine = {**mine, **driver_files(a.driver_b)}
            sides.append((Port if p.label == 'port' else Live)(p, o, f'{out}/{"AB"[i]}', mine, i == 1))
        if len(sides) == 2 and isinstance(sides[1], Port): sides[1].watch(sides[0])
        for x in sides: x.connect()
        ses = Session(sides, Compare(progs[0], progs[-1], Ignore()) if len(progs) == 2 else None, opt, cmds, out + '/out', name, a.keep_going, record=set(record) | ({0} if len(progs) == 2 and not cached and not a.cover else set()))
        if ses.cmp and progs[1].label == 'port': ses.cmp.ign.drv = DRIVER_CODE; ses.cmp.ign.var |= {'saved_int10_offset', 'saved_int10_segment'}              # scratch variables that the native drivers do not have; the vector belongs to lsgate.asm
        if ses.cmp and a.driver_b: ses.cmp.ign.drv = DRIVER_CODE; ses.cmp.ign.var |= {'unpac_key', 'unpac_first', 'unpac_second', 'unpac_lookup'}      # tables of the last .PAC file: R41 and R42 are packed in another way
        if ses.cmp and ses.cmp.missing: text += f'  not in the map file, not compared: {" ".join(ses.cmp.missing)}\n'
        shutil.rmtree(ses.out, ignore_errors=True); ses.play(); f = [x.result_files() for x in sides]; WRITTEN[name] = f
        if len(f) == 2 and not cached and not a.cover: os.makedirs(TMP + '/cache', exist_ok=True); ses.rec[0].save(rec, key=key, files=f[0])
        for i in record: ses.rec[i].save(f'{out}/{"AB"[i]}/record.pkl', key=None, files=f[i], exe=progs[i].exe, map=progs[i].map)
        if len(f) == 2 and f[0] != f[1]:
            n = [k for k in set(f[0]) | set(f[1]) if f[0].get(k) != f[1].get(k)]; os.makedirs(ses.out, exist_ok=True)
            for i in (0, 1):
                for k in n:
                    if f[i].get(k): open(f'{ses.out}/{"AB"[i]}_{k.replace("/", "_")}', 'wb').write(f[i][k])
            raise Fault('written files differ: ' + ', '.join(file_diff(k, f[0].get(k), f[1].get(k)) for k in n))
        if ses.fail: raise Fault('\n'.join(ses.fail))
        for n, keep in ses.saves:
            if not f[0].get(n): raise Fault(f'savefile: {n} has not been written, only: {", ".join(sorted(f[0])) or "nothing"}')
            if keep and not progs[0].map: keep_save(keep, f[0][n])
        res = 'CLEAN' if len(progs) == 2 else 'DONE'; text += f'  files written: {", ".join(sorted(f[0])) or "none"}'
    except (Fault, TimeoutError) as e: res = 'DIVERGED' if 'DIVERGENCE' in str(e) or 'differ' in str(e) else 'FAILED'; text += str(e)
    finally:
        for x in sides: x.close()
    if a.cover and ses and ses.st and sides[0].opt.get('cover'):
        bl = cover_blocks(); q = os.path.abspath(path); k = os.path.relpath(q, SCN if q.startswith(os.path.abspath(SCN)) else ROOT).replace('\\', '/'); k = k[:-4] if k.endswith('.txt') else k
        k += f'@v{a.video}' if a.video is not None else ''; got = cover.hits(bl, ses.st[0].blocks['image'], ses.st[0].cb, [x[0] for x in sides[0].sites], CB['sites']); n = cover.merge(k, got, res in ('CLEAN', 'DONE', 'DIVERGED'))
        text += f'\n  coverage: {len(got)} of {len(bl)} blocks'
    n = f', {ses.n} stops, {ses.frames} frames, {ses.nev} events' if ses else ''; head = f'{res:8} {name}: {time.time()-t0:.1f} s{n}{" (A from the cache)" if cached else ""}'
    os.makedirs(out, exist_ok=True); open(out + '/report.txt', 'w', encoding='utf8').write(head + '\n' + text + '\n'); return res in ('CLEAN', 'DONE'), head + ('\n' + text if text else '')

CROSS_LOAD = '''wait 3
town 7
until screen_mode_flags & 0x40 max 60
wait 6
click town_regions[4]
wait idle
key numlock
wait idle
key f1
wait idle
key %d
wait idle
key enter
wait idle
key enter
wait idle
expect screen_mode_flags & 0x20
shot loaded
click inventory_hot_areas[4]
wait 40
shot on
'''
def cross(a):
    """saves of the rebuild loaded by the original and the other way round: the scenarios are played on both sides, then every
    .SAV file they wrote is loaded by the other program, in a new game, by the disk menu, and played on for 40 frames"""
    pp = progs(a); out = a.out or TMP + '/cross'; bad = n = 0; b = argparse.Namespace(**{**vars(a), 'fresh': True})
    for name in a.names or ['save_1_slots', 'save_4_dungeons', 'save_6_states', 'save_7_spells']:
        path = find_scenario(name); name = os.path.splitext(os.path.basename(path))[0]; ok, t = play(path, pp, f'{out}/{name}', a); print(t.split('\n')[0] if ok else t, flush=True); bad += not ok
        for k in sorted(WRITTEN.get(name, [{}])[0]) if ok else []:
            m = re.fullmatch(r'LEGEND(\d\d)\.SAV', k)
            if not m: continue
            f = WRITTEN[name]; b.swap = [{k: f[1][k]}, {k: f[0][k]}]; q = f'{TMP}/cross{os.getpid()}_{name}_{m[1]}.txt'
            with open(q, 'w') as x: x.write(CROSS_LOAD % (int(m[1]) % 10))
            try: ok, t = play(q, pp, f'{out}/{name}_{m[1]}', b)
            finally: os.remove(q)
            n += 1; bad += not ok; print(f'  {k} of {name} loaded by the other program: ' + (t.split(' ')[0] if ok else t), flush=True)
    print(f'{n} saves loaded crosswise, {bad} failures'); return 1 if bad else 0

def keep_save(name, data):
    p = f'{SCN}/saves/{name[:-4] if name.lower().endswith(".sav") else name}.sav'; os.makedirs(SCN + '/saves', exist_ok=True)
    if os.path.exists(p) and open(p, 'rb').read() == data: return
    t = f'{p}.{os.getpid()}'; open(t, 'wb').write(data); os.replace(t, p)

def selftest(a):
    """the check sums must change with every small change of a page; then a real run with pokes, each stop checked against full dumps"""
    rnd = np.random.default_rng(1); image = np.frombuffer(original().img, np.uint8); base = [np.zeros(4096, np.uint8), rnd.integers(0, 256, 4096, np.uint8)] + [image[i*4096:][:4096] for i in (0, 0x10, 0x30)]; miss = 0; total = 0
    def check(pages, ref):
        nonlocal miss, total
        changed = (pages != ref).any(1); miss += int(((page_sums(pages) == page_sums(ref[None])[0]) & changed).sum()); total += int(changed.sum())
    for b in base:
        for size in (1, 2, 3, 4):                                # one change of 1 to 4 bytes
            p = np.repeat(b[None], 4000, 0); at = rnd.integers(0, 4097-size, 4000)
            for j in range(size): p[np.arange(4000), at+j] = rnd.integers(0, 256, 4000)
            check(p, b)
        for lane in (None, 0, 1, 2, 3):                          # two bytes; in the same byte of a dword; small steps, as counters make them
            for small in (False, True):
                p = np.repeat(b[None], 8000, 0); k = np.arange(8000)
                for _ in range(2):
                    at = rnd.integers(0, 4096, 8000) if lane is None else rnd.integers(0, 1024, 8000)*4 + lane
                    p[k, at] = p[k, at] + rnd.integers(-2, 3, 8000).astype(np.uint8) if small else rnd.integers(0, 256, 8000)
                check(p, b)
        p = np.repeat(b[None], 65536, 0); v = np.arange(65536); p[:, 0x473] = v & 255; p[:, 0x4f3] = v >> 8; check(p, b)      # all values of rng_state and room_rng_state
    print(f'{total} changed pages, {miss} not noticed'); path = TMP + f'/selftest{os.getpid()}.txt'; ok = not miss
    with open(path, 'w') as f:
        f.write('wait 3\n')
        for i in range(24): f.write(f'poke rng_state = {rnd.integers(1, 256)}\npoke room_rng_state = {rnd.integers(1, 256)}\n' + (f'poke army_mobs[{i % 8}].unused_0c = {rnd.integers(0, 256)}\n' if i & 1 else '') + 'wait 1\n')
        f.write('dungeon 0\nwait 20\n')
    a.verify = a.fresh = True
    try: good, t = play(path, [original(), original()], TMP + '/selftest', a)
    finally: os.remove(path)
    print(t); return 0 if ok and good else 1

def file_diff(n, a, b):
    if a is None or b is None: return f'{n} (only one side wrote it)'
    i = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b))); v = ''
    if n.endswith('.SAV'): st, k, inside = symbol_at(0x34bf, i); v = f' = {k}{TYPES.name_at(SYM[k][2], i-st)[0]}'
    return f'{n} at {i:#x}{v} ({len(a)} and {len(b)} bytes)'

def progs(a):
    def port(): p = original(); p.label = 'port'; return p      # all variables are at the places of the original
    side = lambda v, m: original() if v == 'original' else port() if v == 'port' else rebuild(None if v == 'rebuild' else v, m)
    return side(a.a, a.amap), side(a.b, a.bmap)

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('cmd', choices=['pair', 'suite', 'cross', 'run', 'compare', 'sites', 'cover', 'selftest']); p.add_argument('names', nargs='*')
    p.add_argument('--a', default='original'); p.add_argument('--b', default='rebuild', help='original, rebuild (build/leggo/LEGGO.EXE), port (the Windows build, build/port/Trazere.exe) or an EXE with its MAP beside it'); p.add_argument('--amap'); p.add_argument('--bmap')
    p.add_argument('--out'); p.add_argument('--jobs', type=int, default=4); p.add_argument('--side', default='a'); p.add_argument('--at', type=lambda x: x.split(','), help='also log these functions (comma list)')
    p.add_argument('--driver-b', help='directory with rebuilt sound drivers (S00.BIN, R42.BIN, R41.PAC, R42.PAC) for side B; their code is not compared, but their data')
    p.add_argument('--present', action='store_true', help='also compare at every present_screen'); p.add_argument('--cycles', type=int); p.add_argument('--cycles-b', type=int, help='other speed for side B')
    p.add_argument('--keep-going', action='store_true', help='report a variable once and go on'); p.add_argument('--keep', action='store_true', help='keep the drive directories'); p.add_argument('--fresh', action='store_true', help='run the original again instead of using its recording')
    p.add_argument('--video', type=int, help='run the scenarios with this video type (0 6 7 8)'); p.add_argument('--cover', action='store_true', help='collect code coverage of the original in build/cover.json; suite then runs only the original')
    p.add_argument('--missing', action='store_true', help='cover: list what never ran'); p.add_argument('--by-scenario', action='store_true', help='cover: figures per scenario'); p.add_argument('--all', action='store_true', help='cover: count test files outside scripts/scenarios too')
    p.add_argument('--verify', action='store_true', help='check at every stop, with full dumps, that no change of memory was missed (slow)')
    p.add_argument('--prog', default='', help='select, legpic, intro or lboot; without it the directory of the scenario decides')
    a = p.parse_args(); a.prog = a.prog or next((k for n in a.names for k in lsprog.PROGRAMS if k in find_directory(n)), '')
    if a.prog and a.prog != 'leggo':
        lsprog.configure(globals(), a.prog)
        if a.prog == 'lboot' and a.cmd != 'sites': LS.prepare_children(globals())
    try:
        if a.cmd == 'selftest': return selftest(a)
        if a.cmd == 'sites':
            for x in progs(a)[a.side == 'b'].sites(a.at or ()): print(f'{x[0]:05x} {("", "tick", "input", "entry", "trap", "driver", "frame")[x[1]]:6} {x[3]}')
            return 0
        if a.cmd == 'cover': cover.report(cover_blocks(), a.names[0] if a.names else None, a.missing, a.by_scenario, a.all); return 0
        if a.cmd == 'compare':
            A, B = (pickle.load(open(d + '/record.pkl', 'rb')) for d in a.names); pp = [Prog(d['exe'], d['map']) for d in (A, B)]
            s = Session([Recorded(pp[0], A), Recorded(pp[1], B)], Compare(*pp, Ignore()), dict(DEFAULT), [], a.out or TMP + '/compare', 'compare', a.keep_going)
            for _ in range(min(len(A['stops']), len(B['stops']))): s.step()
            if len(A['stops']) != len(B['stops']): raise Fault('different number of stops')
            if s.fail or A['files'] != B['files']: print('\n'.join(s.fail) or 'written files differ'); return 1
            print(f'CLEAN: {s.n} stops, {s.frames} frames'); return 0
        if a.cmd == 'cross': return cross(a)
        if a.cmd == 'suite':
            names = [find_scenario(n) for n in a.names] or sorted(glob.glob(SCN + (f'/{a.prog}' if LS else '') + '/*.txt')); gate(); out = a.out or TMP + '/suite'; todo = list(names); lock = threading.Lock(); bad = []; t0 = time.time(); pp = [original()] if a.cover else progs(a)
            def work():
                while True:
                    with lock:
                        if not todo: return
                        n = todo.pop(0)
                    try: ok, t = play(n, pp, f'{out}/{os.path.splitext(os.path.basename(n))[0]}', a)
                    except Exception as e: ok, t = False, f'ERROR    {n}: {e!r}'
                    with lock:
                        print(t if not ok else t.split('\n')[0], flush=True); ok or bad.append(n)
            th = [threading.Thread(target=work) for _ in range(min(a.jobs, len(todo)))]; [t.start() for t in th]; [t.join() for t in th]
            print(f'{len(names)-len(bad)} of {len(names)} scenarios {"run on the original only, nothing compared" if a.cover else "CLEAN"}, {time.time()-t0:.0f} s'); return 1 if bad else 0
        path = find_scenario(a.names[0]); name = os.path.splitext(os.path.basename(path))[0]
        if a.cmd == 'pair': ok, t = play(path, progs(a), a.out or f'{TMP}/{name}', a)
        else: ok, t = play(path, [progs(a)[1] if a.side == 'b' else original()], a.out or f'{TMP}/run_{name}', a, record=(0,))
        print(t); return 0 if ok else 1
    except Fault as e: print('ERROR', e); return 2
if __name__ == '__main__': sys.exit(main())
