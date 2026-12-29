#!/usr/bin/env python3
"""Puts the data of the game, which is not part of the repository, back into the source tree. Needs the files of the game in game/.

  python scripts/assets.py              writes from the programs in game/: the unpacked programs (ghidra/bin), the data modules (src/*/*.c from *.c.in),
                                        the songs of the speaker driver (src/r42/*.asm from *.asm.in) and the data of the Windows build (port/data/*.bin)
  python scripts/assets.py --take-out   the opposite, for a tree that has the data: writes the templates *.in and port/data/images.json

In a template the pictures, fonts, texts, animations, music, level tables and other long tables are replaced by GAME_DATA; their place in the program is
in abi.json. The numbers of a song are question marks. The files written here are in .gitignore: do not add them."""
import json, os, re, struct, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, ROOT + '/ghidra/tools')
import unlzexe
PROGRAMS = ('leggo', 'select', 'legpic', 'intro', 'lboot')
WIDTHS = dict(uint8_t='B', int8_t='b', uint16_t='H', int16_t='h', ColourMap='6B', LockedDoor='4B', RoomTemplate=None, RoomTrigger='8B')      # the types of the tables that are taken out
LONG = 16                                    # shorter tables, and those with other types, are in the sources
MARK = 'GAME_DATA'
SONGS = {'songs.asm': 0xb47, 'sounds.asm': 0x16b0}     # place in R42.BIN

def read(p): return open(p, encoding='latin1', newline='').read()
def write(p, s): open(p, 'w', encoding='latin1', newline='').write(s)
def packed(prog): return f'{ROOT}/game/{prog.upper()}.EXE'
def load(prog):
    """image and relocations of the original program"""
    d = open(packed(prog), 'rb').read()
    if d[28:32] == b'LZ91': img, rel, *_ = unlzexe.unpack(d); return bytes(img), set(rel)
    w = lambda o: struct.unpack_from('<H', d, o)[0]; n = w(4)*512 - (512 - w(2) if w(2) else 0)
    return d[w(8)*16:n], {w(w(24) + i*4) + w(w(24) + i*4 + 2)*16 for i in range(w(6))}
def symbols(prog): return json.load(open(f'{ROOT}/src/{prog}/abi.json'))['symbols']

def tables(s):
    """the definitions of arrays with values: type, name, first and last character of the braces"""
    for m in re.finditer(r'(?m)^(?:static )?(?:const )?(\w+)(?: far| near)? +(\w+)((?:\[\w*\])+) *= *\{', s):
        i = j = m.end() - 1; depth = 0
        while True:
            if s.startswith('/*', j): j = s.index('*/', j) + 2; continue
            depth += (s[j] == '{') - (s[j] == '}'); j += 1
            if not depth: break
        yield m[1], m[2], m[3], i, j

# ---- the data modules
def values(text): return [x for x in re.findall(r'-?\w+', re.sub(r'/\*.*?\*/', '', text, flags=re.S))]
def numbers(kind, data):
    f = WIDTHS[kind] or 'B'; r = [x for t in struct.iter_unpack('<' + f, data) for x in t]; return r
def written(kind, data):
    r = [str(x) if x < 10 else hex(x) for x in numbers(kind, data)]
    return '{\n' + ''.join('    ' + ', '.join(r[i:i+16]) + (',\n' if i + 16 < len(r) else '') for i in range(0, len(r), 16)) + '}'
def bytes_of(img, syms, kind, name, dims):
    if name in syms: seg, off, _, size = syms[name][:4]
    else:                                    # bytes that nothing uses have no entry in abi.json: segment and offset are in the name
        m = re.fullmatch(r'gap_([0-9a-f]{4})_([0-9a-f]{4})', name); d = re.fullmatch(r'\[(\d+)\]', dims)
        if not m or not d: sys.exit(f'{name}: no place known')
        seg, off = (int(x, 16) for x in m.groups()); size = int(d[1])*struct.calcsize('<' + WIDTHS[kind])
    a = (seg - 0x1000)*16 + off; return img[a:a+size].ljust(size, b'\0')
def template(prog, path, img, syms):
    s = read(path); out = ''; at = n = 0
    for kind, name, dims, i, j in tables(s):
        v = values(s[i:j])
        if kind not in WIDTHS or sum(x != '0' for x in v) <= LONG: continue
        data = bytes_of(img, syms, kind, name, dims); want = numbers(kind, data); same = [int(x, 0) for x in v] if all(re.fullmatch(r'-?(0x[0-9a-fA-F]+|\d+)', x) for x in v) else None
        if same is not None and same + [0]*(len(want) - len(same)) != want: sys.exit(f'{path}: {name} is not what the original has')
        out += s[at:i] + '{' + MARK + '}'; at = j; n += 1
    return (out + s[at:], n) if n else (None, 0)
def filled(prog, text, img, syms):
    def put(m): return m[0][:m[0].index('{')] + written(m[1], bytes_of(img, syms, m[1], m[2], m[3]))
    return re.sub(r'(?m)^(?:static )?(?:const )?(\w+)(?: far| near)? +(\w+)((?:\[\w*\])+) *= *\{' + MARK + r'\}', put, text)

# ---- the songs: DB and DW lines in the order of the file. Labels and names of commands stay, the numbers go
def song_lines(text, place, change):
    """calls change(item, address) for every item of a DB line; the lines for R41 only are skipped"""
    equ = {n: int(v[:-1], 16) for n, v in re.findall(r'^(\w+)\s+EQU\s+([0-9A-F]+h)', read(f'{ROOT}/src/r42/r42.inc'), re.M)}; out = []; skip = False; repeat = 1; at = place
    for line in text.split('\n'):
        body, sep, note = line.partition(';'); w = body.split(None, 1)
        if w[:1] == ['IFDEF']: skip = True
        elif w[:1] in (['ELSE'], ['ENDIF']): skip = False
        elif w[:1] == ['REPT']: repeat = int(w[1])
        elif w[:1] == ['ENDM']: at += (repeat - 1)*block; repeat = 1
        if w[:1] == ['REPT']: block = 0
        size = 0
        if w[:1] in (['DB'], ['DW']) and not skip:
            items = [x.strip() for x in w[1].split(',')]; size = len(items)*(1 if w[0] == 'DB' else 2)
            if w[0] == 'DB' and repeat == 1:
                new = [change(x, at + i, equ) for i, x in enumerate(items)]; line = body[:body.index('DB') + 2] + re.match(r'\s*', body[body.index('DB') + 2:])[0] + ', '.join(new) + body[len(body.rstrip()):] + sep + note
        at += size
        if repeat > 1: block += size
        out.append(line)
    return '\n'.join(out)
def driver(): return open(f'{ROOT}/game/PACS/R42.BIN', 'rb').read()
def hide(d):
    def f(x, at, equ):
        base, plus, n = x.partition('+') if '+' in x else ('', '', x)
        if re.fullmatch(r'[0-9A-F]+h', n):
            if int(n[:-1], 16) != d[at]: sys.exit(f'song data at {at:04x}: {x} is not what the original has')
            return '?h'
        if not re.fullmatch(r'-?\d+', n):
            if equ.get(n) != d[at]: sys.exit(f'song data at {at:04x}: {x} is not what the original has')
            return x
        if (equ.get(base, 0) + int(n)) & 255 != d[at]: sys.exit(f'song data at {at:04x}: {x} is not what the original has')
        return base + plus + ('-?' if n[0] == '-' else '?')
    return f
def show(d):
    def f(x, at, equ):
        if '?' not in x: return x
        if x == '?h': return f'0{d[at]:02X}h'
        base = x.partition('+')[0] if '+' in x else ''; v = (d[at] - equ.get(base, 0)) & 255
        return x.replace('-?', str(v - 256)) if '-?' in x else x.replace('?', str(v))
    return f

# ---- the data of the Windows build: the original image without the code
def pieces(prog, size):
    a = json.load(open(f'{ROOT}/src/{prog}/abi.json'))
    return [((int(k, 16) - 0x1000)*16, min(size, (int(k, 16) - 0x1000)*16 + n)) for k, n in a['segs'].items() if k != '1000'] + [(v[1], v[1] + v[3]) for v in a['symbols'].values() if v[0] == 0x1000]
def base_image(prog, size):
    img, rel = load(prog); img = img.ljust(size, b'\0'); r = bytearray(size)
    for a, b in pieces(prog, size): r[a:b] = img[a:b]
    return r, {x for x in rel if any(a <= x < b for a, b in pieces(prog, size))}

def take_out():
    total = 0
    for prog in PROGRAMS:
        img, _ = load(prog); syms = symbols(prog); d = f'{ROOT}/src/{prog}'
        for f in sorted(os.listdir(d)):
            if not f.endswith('.c'): continue
            t, n = template(prog, f'{d}/{f}', img, syms); total += n
            if t: write(f'{d}/{f}.in', t)
            elif os.path.exists(f'{d}/{f}.in'): os.remove(f'{d}/{f}.in')
    for f, place in SONGS.items(): write(f'{ROOT}/src/r42/{f}.in', song_lines(read(f'{ROOT}/src/r42/{f}'), place, hide(driver())))
    images = {}
    for prog in PROGRAMS:
        d = open(f'{ROOT}/port/data/{prog}.bin', 'rb').read(); n = struct.unpack_from('<I', d)[0]; rel = set(struct.unpack_from(f'<{n}I', d, 4)); want = d[4+4*n:]; img, old = base_image(prog, len(want))
        change = {}
        for i in range(len(want)):
            if want[i] != img[i]: change[i] = want[i]
        images[prog] = dict(size=len(want), changes=change, add=sorted(rel - old), remove=sorted(old - rel)); print(prog, 'bytes changed:', len(change), 'relocations', len(rel - old), len(old - rel))
    json.dump(images, open(f'{ROOT}/port/data/images.json', 'w'), indent=0); print(total, 'tables taken out')

def main():
    if '--take-out' in sys.argv: return take_out()
    missing = [p for p in [packed(x) for x in PROGRAMS] + [f'{ROOT}/game/PACS/R42.BIN'] if not os.path.exists(p)]
    if missing: sys.exit('Copy the files of the game into game/ first. Missing: ' + ', '.join(os.path.relpath(p, ROOT) for p in missing))
    os.makedirs(ROOT + '/ghidra/bin', exist_ok=True); n = 0
    for prog in PROGRAMS:
        d = open(packed(prog), 'rb').read(); name = f'{ROOT}/ghidra/bin/{prog.upper()}'
        if d[28:32] == b'LZ91': open(name + '.unp.exe', 'wb').write(unlzexe.build(*unlzexe.unpack(d)))
        else: open(name + '.exe', 'wb').write(d)
        img, _ = load(prog); syms = symbols(prog); s = f'{ROOT}/src/{prog}'
        for f in sorted(os.listdir(s)):
            if f.endswith('.c.in'): write(f'{s}/{f[:-3]}', filled(prog, read(f'{s}/{f}'), img, syms)); n += 1
    for f, place in SONGS.items(): write(f'{ROOT}/src/r42/{f}', song_lines(read(f'{ROOT}/src/r42/{f}.in'), place, show(driver()))); n += 1
    for prog, x in json.load(open(f'{ROOT}/port/data/images.json')).items():
        img, rel = base_image(prog, x['size'])
        for i, v in x['changes'].items(): img[int(i)] = v
        rel = sorted((rel | set(x['add'])) - set(x['remove'])); open(f'{ROOT}/port/data/{prog}.bin', 'wb').write(struct.pack(f'<I{len(rel)}I', len(rel), *rel) + bytes(img)); n += 1
    print(f'{n} files written')
if __name__ == '__main__': main()
