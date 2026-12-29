"""Plays the original program and writes down the commands as a scenario: a generator can look at the memory before it decides
what to do next. Used by gen_trig.py and gen_dun.py. Everything runs in lockstep time, so the recording is repeatable."""
import os, sys
DEBUG = os.environ.get('GENDEBUG')
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))
import lockstep as L, slots

class Live:
    """cmd('key f7') does the command and keeps the line; get('heroes[0].cell') reads a variable"""
    def __init__(s, name, title, options=(), out=None):
        s.slot = slots.slot('emulator'); s.slot.__enter__()              # counts as a lockstep scenario: limit for the whole machine
        s.name = name; s.lines = ['# ' + t for t in title.split('\n')] + list(options); s.dir = L.claim(out or f'{L.TMP}/gen/{name}'); os.makedirs(s.dir, exist_ok=True)
        t = s.dir + '/start.txt'; open(t, 'w').write('\n'.join(s.lines) + '\n'); opt, files, cmds = L.load_scenario(t); opt['keep'] = False
        s.side = L.Live(L.original(), opt, s.dir + '/A', files); s.side.connect(); s.ses = L.Session([s.side], None, opt, [], s.dir + '/out', name); s.ses.step()
    def cmd(s, *lines):
        for line in lines:
            s.lines.append(line); w = line.split('#')[0].split(); s.ses.line = len(s.lines)
            if w: getattr(s.ses, 'do_' + w[0])(*w[1:])
            if DEBUG and w: print('   >', line, L.EVN[s.ses.st[0].reason], [(L.EVN[e[0]], e[1], e[2]) for e in s.ses.st[0].events][-4:] if w[0] == 'wait' else '', s.get('frame_counter'))
    def get(s, path, size=None): return s.ses.get(path, 0, size)
    def bytes(s, path, n):
        k, off, z = s.ses.where(path); a = s.side.p.sym(k) + off; return s.ses.st[0].blocks['image'][a:a+n]
    def drop(s, n):
        """forget the last n lines that only looked at something"""
        del s.lines[-n:]
    @property
    def frames(s): return s.ses.frames
    def save(s):
        with open(f'{HERE}/{s.name}.txt', 'w', newline='\n') as f: f.write('\n'.join(s.lines) + '\n')
        print(f'{s.name}: {len(s.lines)} lines, {s.frames} frames', flush=True)
    def close(s): s.side.close(); L.release(s.dir); s.slot.__exit__(None, None, None)

def cell_xy(c): return c >> 4, c & 15
def click_cell(c):
    """screen place of a room cell (packed x<<4 | y)"""
    x, y = cell_xy(c); return f'click {160 + 16*(x - y)} {15 + 8*(x + y)}'

# ------------------------------------------------------------------ tables of the original program
IMG = L.original().img; DS = IMG[(0x34bf-0x1000)*16:]
def word(b, o): return b[o] | b[o+1] << 8
def off(name): return L.SYM[name][1]
def table(name, n, size): return [bytes(DS[off(name)+i*size:off(name)+(i+1)*size]) for i in range(n)]
TRIGGERS = table('room_triggers', 294, 8)          # level, room, cell, opcode, 4 arguments
LOCKS = table('locked_door_table', 271, 4)         # level, room, cell, key
def unpack(s):
    """PAC file: blocks of substituted byte pairs"""
    o = 0; out = bytearray()
    while True:
        h = s[o] << 8 | s[o+1]; n = (s[o+2] << 8 | s[o+3]) + 1; o += 4; k = (h & 0x7fff) + 1; ex = [bytes([i]) for i in range(256)]
        for i in range(k): ex[s[o+i]] = ex[s[o+2*k+i]] + ex[s[o+k+i]]
        o += 3*k; out += b''.join(ex[c] for c in s[o:o+n]); o += n
        if not h & 0x8000: return bytes(out)
class Level:
    """rooms (templates of 80h bytes), placed = [[square, template and turn bits]], empty = 16 row words of the map"""
    def __init__(s, code):
        d, l = code >> 4, code & 15; s.code = code; p = off('level_map_offsets') + (d*8 + l)*2; s.store = DS[p] << 8 | DS[p+1]; b = off('level_room_bitmaps') + s.store
        s.empty = [DS[b+2*i] << 8 | DS[b+2*i+1] for i in range(16)]; s.placed = []
        for i in range(64):
            v = word(DS, b+128+2*i)
            if not v: break
            s.placed.append([v & 255, v >> 8])
        t = unpack(open(f'{L.ROOT}/game/ROOMS/R{code:02x}.PAC', 'rb').read()); s.rooms = [t[i:i+128] for i in range(0, 2048, 128)]
    def objects(s, room): r = s.rooms[room]; return [(r[100+2*i], r[101+2*i]) for i in range(14) if r[100+2*i] or r[101+2*i]]
    def exists(s, x, y): return 0 <= x < 16 and 0 <= y < 16 and not s.empty[y] & 0x8000 >> x
LEVELS = [0x00, 0x01, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x20, 0x21, 0x22, 0x23, 0x24, 0x30, 0x40, 0x41, 0x50, 0x51, 0x60, 0x61, 0x62]
def index(c): return (c & 15)*10 + (c >> 4)
def neighbour(c, side): return c + (-1, 0x10, 1, -0x10)[side]
def inside(c): return c >= 0 and c >> 4 < 10 and c & 15 < 10
