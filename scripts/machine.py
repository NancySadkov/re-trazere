"""A minimal PC for running LEGGO code in Unicorn: DOS files and memory, timer and keyboard interrupts, mouse.
Only used to test single functions and to collect inputs for them; whole-game comparison runs in the modded DOSBox-X (scripts/lockstep.py).

Time is virtual: the timer interrupt comes when the program polls a variable that only an interrupt changes, so runs are repeatable."""
import os, struct, random, threading, time
from slots import slot
from unicorn import *
from unicorn.x86_const import *
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = ROOT + '/game/'
BASE = 0x1000                         # segment of the original program, as in the Ghidra project
DS, SS0, CS0 = 0x34bf, 0x1ca3, 0x1000
R = {'AX':UC_X86_REG_AX,'BX':UC_X86_REG_BX,'CX':UC_X86_REG_CX,'DX':UC_X86_REG_DX,'SI':UC_X86_REG_SI,'DI':UC_X86_REG_DI,'BP':UC_X86_REG_BP,'SP':UC_X86_REG_SP,
     'DS':UC_X86_REG_DS,'ES':UC_X86_REG_ES,'SS':UC_X86_REG_SS,'CS':UC_X86_REG_CS,'IP':UC_X86_REG_IP,'FL':UC_X86_REG_EFLAGS,
     'AL':UC_X86_REG_AL,'AH':UC_X86_REG_AH,'BL':UC_X86_REG_BL,'BH':UC_X86_REG_BH,'CL':UC_X86_REG_CL,'CH':UC_X86_REG_CH,'DL':UC_X86_REG_DL,'DH':UC_X86_REG_DH}
W16 = ['AX','BX','CX','DX','SI','DI','BP','SP','DS','ES','SS','CS','IP','FL']
FLAG = {'CF':0, 'ZF':6, 'SF':7}
HLT = 0xF0000                         # one HLT per interrupt number, target of the BIOS vectors
RETSEG, RETOFF = 0xF100, 0            # return address that means "function finished"
POLLED = [0x1067f, 0x10670, 0x10672, 0x10684]

def load_exe(path, base, seg_of=None):
    d = open(path, 'rb').read(); w = lambda o: d[o] | d[o+1] << 8
    n = w(4)*512 - (512-w(2) if w(2) else 0); img = bytearray(d[w(8)*16:n]); rel = []
    for i in range(w(6)):
        o = w(w(0x18)+i*4) + w(w(0x18)+i*4+2)*16; v = img[o] | img[o+1] << 8; rel.append((o, v))
        v = (seg_of(v) if seg_of else v + base) & 0xffff; img[o] = v & 255; img[o+1] = v >> 8
    return img, rel, dict(ss=w(0xe), sp=w(0x10), ip=w(0x14), cs=w(0x16))

_watched = False
def quit_with_parent():
    """A pool worker ends when its main process is gone (killed or timed out). Runs on import, so every script that uses this module has it."""
    global _watched
    import threading, ctypes, multiprocessing as mp
    if _watched or not (mp.parent_process() or getattr(mp.current_process(), '_inheriting', False)): return      # a main process
    _watched = True; k = ctypes.windll.kernel32; k.OpenProcess.restype = ctypes.c_void_p; h = k.OpenProcess(0x100000, False, os.getppid())
    def wait():
        if h: k.WaitForSingleObject(ctypes.c_void_p(h), 0xffffffff)
        os._exit(1)
    threading.Thread(target=wait, daemon=True).start()
quit_with_parent()
class Watch:
    """time limit for emu_start. Its own timeout starts a thread for every call and waits for it: up to 15 ms a call on Windows"""
    lock = threading.Lock(); uc = None; end = 0; on = False
    @classmethod
    def loop(c):
        while True:
            time.sleep(0.1)
            with c.lock:
                if c.uc and time.monotonic() > c.end: c.uc.emu_stop(); c.uc = None
    @classmethod
    def start(c, uc, pc, limit):
        if not c.on: c.on = True; threading.Thread(target=c.loop, daemon=True).start()
        with c.lock: c.uc = uc; c.end = time.monotonic() + limit/1e6
        try: uc.emu_start(pc, 0xfffff)
        finally:
            with c.lock: c.uc = None

class Machine:
    def __init__(s):
        s.uc = uc = Uc(UC_ARCH_X86, UC_MODE_16); uc.mem_map(0, 0x110000)
        s.irq = []; s.stop = None; s.reads = 0; s.ports = []; s.calls = []; s.files = {}; s.nexth = 5; s.mouse = [0, 0, 0]; s.keys = []; s.ticks = 0
        s.script = None; s.saved = {}; s.traps = {}; s.log_ports = False; s.allocs = []; s.free = 0x5c00; s.poll_every = 4; s.kbd = 0; s.write_hook = None; s.isr_stack = None; s.tick_limit = 1 << 60
        uc.mem_write(HLT, b'\xf4' * 0x400); uc.mem_write(RETSEG*16, b'\xf4')
        for i in range(256): uc.mem_write(i*4, struct.pack('<HH', i, 0xf000))
        uc.hook_add(UC_HOOK_INTR, s.on_int)
        uc.hook_add(UC_HOOK_INSN, s.on_in, None, 1, 0, UC_X86_INS_IN); uc.hook_add(UC_HOOK_INSN, s.on_out, None, 1, 0, UC_X86_INS_OUT)
        for a in POLLED: uc.hook_add(UC_HOOK_MEM_READ, s.on_poll, None, a, a)
        uc.hook_add(UC_HOOK_MEM_INVALID, lambda u, t, a, sz, v, d: s.halt(('badmem', a)) or False)
    # ---- registers and memory
    def get(s, r): return s.uc.reg_read(R[r]) & (0xff if r in ('AL','AH','BL','BH','CL','CH','DL','DH') else 0xffff)
    def set(s, r, v): s.uc.reg_write(R[r], v & 0xffff)
    def regs(s): return {k: s.get(k) for k in W16}
    def setregs(s, d):
        for k in W16:
            if k in d: s.set(k, d[k])
    def rd(s, seg, off, n=2): return int.from_bytes(s.uc.mem_read((seg*16 + (off & 0xffff)) & 0xfffff, n), 'little')
    def wr(s, seg, off, v, n=2): s.uc.mem_write((seg*16 + (off & 0xffff)) & 0xfffff, (v & (1 << 8*n)-1).to_bytes(n, 'little'))
    def push(s, v): sp = (s.get('SP')-2) & 0xffff; s.set('SP', sp); s.wr(s.get('SS'), sp, v)
    def halt(s, why): s.stop = why; s.uc.emu_stop()
    # ---- hardware
    def on_poll(s, uc, t, a, sz, v, d):
        cs = uc.reg_read(UC_X86_REG_CS)
        if s.in_isr(): return
        s.reads += 1
        if s.reads % s.poll_every == 0 and not s.irq: s.irq.append(8); uc.emu_stop()
    def in_isr(s): return getattr(s, 'isr', 0) > 0
    def on_in(s, uc, port, sz, d):
        if port == 0x60: return s.kbd
        if port == 0x3da: s.toggle = getattr(s, 'toggle', 0) ^ 9; return s.toggle
        return 0
    def on_out(s, uc, port, sz, v, d):
        if s.log_ports and not s.in_isr(): s.ports.append((port, v))
    def cf(s, on): f = s.uc.reg_read(UC_X86_REG_EFLAGS); s.uc.reg_write(UC_X86_REG_EFLAGS, f | 1 if on else f & ~1)
    def on_int(s, uc, n, d):
        if n == 0x21: s.dos()
        elif n == 0x33: s.set('BX', s.mouse[2]); s.set('CX', s.mouse[0]*2); s.set('DX', s.mouse[1])
        elif n == 3: s.halt(('trap',))
        elif n in (0x10, 0x13, 0x1a): s.log('int%x' % n, s.get('AX') & (0xff00 if n == 0x13 or s.get('AH') == 0xb else 0xffff), *([s.get('BX')] if n == 0x10 and s.get('AH') else [])); s.cf(0)
        else: s.halt(('int', n))
    def log(s, *a):
        if not s.in_isr(): s.calls.append(a)
    def path(s, seg, off):
        b = bytes(s.uc.mem_read(seg*16+off, 80)); return b[:b.index(0)].decode('latin1').replace('\\', '/').upper()
    def dos(s):
        ah = s.get('AH'); ds, dx, bx, cx = s.get('DS'), s.get('DX'), s.get('BX'), s.get('CX'); ok = True
        if ah == 0x3d or ah == 0x3c:
            p = s.path(ds, dx); s.log('open' if ah == 0x3d else 'create', p); k = p.split('/', 1)[-1] if ':' in p else p
            if ah == 0x3c: s.saved[k] = bytearray(); data = s.saved[k]
            elif k in s.saved: data = s.saved[k]
            elif os.path.exists(GAME + k): data = bytearray(open(GAME + k, 'rb').read())
            else: data = None
            if data is None: s.set('AX', 2); ok = False
            else: s.files[s.nexth] = [data, 0]; s.set('AX', s.nexth); s.nexth += 1
        elif ah == 0x3e: s.files.pop(bx, None)
        elif ah == 0x3f:
            f = s.files.get(bx)
            if f is None: ok = False; s.set('AX', 6)
            else: b = bytes(f[0][f[1]:f[1]+cx]); s.log('read', cx); s.uc.mem_write(ds*16+dx, b); f[1] += len(b); s.set('AX', len(b))
        elif ah == 0x40:
            f = s.files.get(bx); b = bytes(s.uc.mem_read(ds*16+dx, cx)); s.log('write', cx, hash(b)); f[0][f[1]:f[1]+cx] = b; f[1] += cx; s.set('AX', cx)
        elif ah == 0x41: s.log('delete', s.path(ds, dx)); s.saved.pop(s.path(ds, dx), None)
        elif ah == 0x36: s.set('AX', 8); s.set('BX', 5000); s.set('CX', 512); s.set('DX', 9000)
        elif ah == 0x42: s.set('AX', 0); s.set('DX', 0)
        elif ah == 0x35: v = s.get('AL'); s.set('BX', s.rd(0, v*4)); s.set('ES', s.rd(0, v*4+2))
        elif ah == 0x25: v = s.get('AL'); s.wr(0, v*4, dx); s.wr(0, v*4+2, ds)
        elif ah == 0x48: s.log('alloc', bx); s.set('AX', s.free); s.free += bx + 1
        elif ah in (0x49, 0x4a): s.log('mem', ah)
        elif ah == 0x4c: s.halt(('exit', s.get('AL')))
        elif ah == 0x30: s.set('AX', 5)
        else: s.halt(('dos', ah))
        s.cf(not ok)
    def interrupt(s, n):
        f = s.get('FL'); s.push(f); s.push(s.get('CS')); s.push(s.get('IP')); s.set('CS', s.rd(0, n*4+2)); s.set('IP', s.rd(0, n*4)); s.uc.reg_write(UC_X86_REG_EFLAGS, f & ~0x300)
    # ---- running
    def run(s, limit=5_000_000):
        with slot('python'): return s.run_now(limit)
    def run_now(s, limit):
        """until stop is set. returns the reason"""
        s.stop = None; used = 0
        while s.stop is None:
            pc = s.get('CS')*16 + s.get('IP')
            if HLT <= pc < HLT + 0x400:                      # BIOS service reached through a vector: return
                ip = s.rd(s.get('SS'), s.get('SP')); cs = s.rd(s.get('SS'), s.get('SP')+2); f = s.rd(s.get('SS'), s.get('SP')+4)
                s.set('SP', s.get('SP')+6); s.set('CS', cs); s.set('IP', ip); s.uc.reg_write(UC_X86_REG_EFLAGS, f); pc = cs*16+ip
            if pc == RETSEG*16 + RETOFF: return ('ret',)
            if s.ticks > s.tick_limit: s.stop = ('limit', hex(s.get('CS')), hex(s.get('IP'))); break      # waits or plays for ever
            if s.irq and not s.in_isr():
                n = s.irq.pop(0); s.isr = 1; s.isr_sp = s.get('SP')
                if n == 8: s.ticks += 1; s.script and s.script(s, s.ticks)
                keep = s.regs()
                if s.isr_stack and keep['SS'] != s.isr_stack[0]: s.set('SS', s.isr_stack[0]); s.set('SP', s.isr_stack[1])      # the original handler reads the pointer pictures through SS
                s.push(0); s.push(RETSEG); s.push(0x10)   # run the handler with a marker as return address
                fr = s.get('SP'); s.set('SP', fr+6); s.push(keep['FL']); s.push(RETSEG); s.push(0x10)
                s.set('CS', s.rd(0, n*4+2)); s.set('IP', s.rd(0, n*4)); s.uc.reg_write(UC_X86_REG_EFLAGS, keep['FL'] & ~0x300)
                old = s.stop; s.uc.mem_write(RETSEG*16+0x10, b'\xf4')
                while True:
                    p = s.get('CS')*16+s.get('IP')
                    if p == RETSEG*16+0x10 or p == RETSEG*16+0x11: break
                    if HLT <= p < HLT+0x400:
                        ip = s.rd(s.get('SS'), s.get('SP')); cs = s.rd(s.get('SS'), s.get('SP')+2); s.set('SP', s.get('SP')+6); s.set('CS', cs); s.set('IP', ip); continue
                    s.uc.emu_start(p, 0xfffff, count=0)
                    if s.stop and s.stop != old: s.isr = 0; return s.stop
                s.setregs(keep); s.uc.reg_write(UC_X86_REG_EFLAGS, keep['FL']); s.isr = 0
                continue
            try: Watch.start(s.uc, pc, limit)
            except UcError as e: s.stop = ('error', str(e), hex(s.get('CS')), hex(s.get('IP'))); break
            pc = s.get('CS')*16 + s.get('IP')
            if pc == RETSEG*16 + RETOFF + 1: s.set('IP', RETOFF); return ('ret',)
            if pc == 0x10005 and getattr(s, 'near_ret', False): return ('ret',)      # scripts/check.py: function finished
            if HLT < pc <= HLT + 0x400 and s.uc.mem_read(pc-1, 1) == b'\xf4' and s.stop is None: s.set('IP', s.get('IP')-1); continue
            if s.stop is None and not s.irq:
                used += 1
                if used > 3: s.stop = ('limit', hex(s.get('CS')), hex(s.get('IP')))
        return s.stop
    # ---- the original program
    def load_original(s, save=None, video=8, sound=4, locator=1):
        org = [os.path.join(r, 'LEGGO.unp.exe') for r, d, f in os.walk(ROOT + '/ghidra') if 'LEGGO.unp.exe' in f and 'slot' not in r][0]
        img, rel, h = load_exe(org, BASE); s.uc.mem_write(BASE*16, bytes(img))
        s.uc.mem_write(0x4f0, bytes([video, locator, sound, 3])); s.wr(0, 0x4f4, 0x6c00); s.wr(0, 0x463, 0x3d4)
        s.uc.mem_write(0x6c000, bytes(0x10000)); 
        if save: s.uc.mem_write(0x6c000, save)
        psp = BASE - 0x10
        s.setregs(dict(CS=h['cs']+BASE, IP=h['ip'], SS=h['ss']+BASE, SP=h['sp'], DS=psp, ES=psp, AX=0, BX=0, CX=0, DX=0, SI=0, DI=0, BP=0)); s.uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        return s

def select_block(names=('BERT','LILY','SLIM','ZOG'), homes=('smathost','treihadwyl','imazine','fagranc'), stats=((2,15,9,13,14,14,6,40),(2,14,12,14,15,12,6,36),(2,13,13,16,16,12,6,30),(1,10,16,10,12,8,6,24)), pics=(0,1,2,3)):
    """what SELECT.EXE hands to LEGGO for a new party"""
    b = bytes(pics) + b''.join(bytes(x) for x in stats)
    for n, h in zip(names, homes): b += b'\xfc\0\0' + n.encode() + b'\xff' + b'\xff' + b'\xfe\x01' + h.encode() + b'\xff'
    return b + b'\xfc\xfc\xfc\xfc'
