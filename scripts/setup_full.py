"""The installation of SETUP for setup_check.py: the original EXE without its binary patches, archives and floppy disks.

original()          build/setup_full/ORIGINAL.EXE: ghidra/bin/SETUP.unp.exe with the code of four functions as before the patches. All other bytes
                    are the original ones. In run_configuration the end of the original is still there; the lost piece in front of it
                    (14f8-154a) is the code of `build.py setup --full`, with the addresses of the original
archive(members)    a .TZF file: PKZIP 1 headers with the mark TWRX, packed by implode of the original (in Unicorn)
make_disk, read_disk    images of FAT12 floppy disks"""
import os, sys, struct, hashlib, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import ROOT
from setup_code import image, map_symbols, original_functions, md, ORIGINAL
OUT = ROOT + '/build/setup_full'; REBUILD = OUT + '/SETUP.EXE'; RESTORED = OUT + '/ORIGINAL.EXE'
LOST = 0x14f8, 0x154c                                                                        # of run_configuration

def original():
    """the restored EXE. The code comes from the --full build; what is behind its fixups is taken by name"""
    d = bytearray(open(ORIGINAL, 'rb').read()); head = struct.unpack('<H', d[8:10])[0]*16; org = {k: v[0] for k, v in original_functions().items()}; new = image(REBUILD); sy = map_symbols(OUT); at = lambda n: sy[n][0]*16 + sy[n][1]
    def put(o, code): d[head+o:head+o+len(code)] = code
    def call(o, name): return b'\xe8' + (org[name] - o - 3 & 0xffff).to_bytes(2, 'little')
    f = at('CONFIGURE_OPTIONS_FULL'); g = org['CONFIGURE_OPTIONS_FULL']; k = bytearray(new[f+0x119f-g:f+0x11aa-g]); i = k.index(0xe8); assert (int.from_bytes(k[i+1:i+3], 'little') + f + 0x119f - g + i + 3 & 0xffff) == at('CHOOSE_INSTALL_DRIVES')
    k[i:i+3] = call(0x119f + i, 'CHOOSE_INSTALL_DRIVES'); put(0x119f, k)
    put(org['CHECK_ORIGINAL_DISK'], new[at('CHECK_ORIGINAL_DISK'):][:1])
    f = at('WRITE_CONFIG_FILE') - org['WRITE_CONFIG_FILE']; put(0x34a3, new[f+0x34a3:f+0x34a6])
    # run_configuration: assembled again from the addresses of the original; the same instructions as in the --full build
    c = bytearray(); here = lambda: LOST[0] + len(c); word = lambda v: (v & 0xffff).to_bytes(2, 'little')
    def checksum(size, routine, result): c.extend(b'\x33\xc0\x50\xb8' + word(size) + b'\x50\xb8' + word(routine) + b'\x50'); c.extend(call(here(), 'RUN_ENCRYPTED_CHECKSUM')); c.extend(b'\x83\xc4\x06\xa3' + word(result))
    c += call(here(), 'CHECK_ORIGINAL_DISK'); c += b'\x0b\xc0'; c += bytes((0x74, 0x14ea - here() - 2 & 255))
    checksum(0x27, 0x252, 0x46dc); checksum(0x62, 0x279, 0x46e2)
    c += call(here(), 'COMPUTE_ROUTE_FINGERPRINT'); c += b'\xa3' + word(0x46da); c += call(here(), 'CONFIGURE_OPTIONS_FULL')
    c += b'\xb8' + word(sy['TITLE_COPYING'][1]) + b'\x50\xb8' + word(sy['TEXT_COPYING'][1]) + b'\x50'
    c += call(here(), 'SHOW_SCREEN_TEXT'); c += b'\x90'*(0x1547 - here()) + b'\x83\x3e' + word(0xb6) + b'\x04'; assert here() == LOST[1], hex(here())
    assert d[head+LOST[1]-1:head+LOST[1]+2] == b'\x04\x75\x18'                               # cmp dest_media, 4 and jne are the original's
    a = at('RUN_CONFIGURATION') + LOST[0] - org['RUN_CONFIGURATION']; codes = lambda x: [i.mnemonic for i in md().disasm(bytes(x), 0) if i.mnemonic != 'nop']
    assert codes(c) == codes(new[a:a + LOST[1] - LOST[0] - 12]), 'run_configuration of the --full build is another one'       # 12: the NOPs
    put(LOST[0], c); os.makedirs(OUT, exist_ok=True)
    if not os.path.exists(RESTORED) or open(RESTORED, 'rb').read() != d: open(RESTORED, 'wb').write(d)
    return RESTORED

def data(name):
    """offset of an initialised variable: the same in both programs"""
    return map_symbols(OUT)[name.upper()][1]
def functions():
    """name -> (offset in the original, in the rebuild)"""
    sy = map_symbols(OUT); return {k: (v[0], sy[k][0]*16 + sy[k][1]) for k, v in original_functions().items() if k in sy}

# ---- archives
_packer = None
def implode(text, mode=1, dictionary=4096):
    global _packer
    d = ROOT + '/tmp/setup_check/packed'; os.makedirs(d, exist_ok=True); f = f'{d}/{hashlib.md5(text).hexdigest()}_{mode}_{dictionary}'
    if os.path.exists(f): return open(f, 'rb').read()
    import setup_units as u
    p = _packer = _packer or u.Program(False, OUT); p.fresh(); p.input, p.place, p.output, p.chunk = text, 0, bytearray(), 4096; p.u.mem_write(u.WORK*16, bytes(0xa000)); p.u.mem_write(0x5800*16, struct.pack('<2H', mode, dictionary))
    r = p.call('implode', (u.STOP, 0x10, u.STOP, 0x20, u.WORK, 0, 0x5800, 0, 0x5800, 2), True); assert r == 0, r
    open(f, 'wb').write(p.output); return bytes(p.output)

def content(kind, size):
    """text, zeros, random or a file of game/ (its first bytes, 0: all)"""
    if kind == 'text': r = random.Random(size); w = 'the of dungeon room door key rune spell potion sword Trazere guild '.split(' '); t = ''.join(r.choice(w) + r.choice((' ', ' ', '\r\n')) for _ in range(size//3 + 2)); return t[:size].encode()
    if kind == 'zeros': return bytes(size)
    if kind == 'random': return random.Random(size).randbytes(size)
    d = open(f'{ROOT}/game/{kind}', 'rb').read(); return d[:size or None]

MODES = dict(stored=None, binary=0, ascii=1)
def archive(members):
    """members: (name, method, size, kind), method: stored, binary or ascii (/1024 .. dictionary size) or a number for the header"""
    import zlib
    r = b''
    for name, method, size, kind in members:
        text = content(kind, size); m, _, dic = method.partition('/'); extra = b''
        if m == 'extra': extra = b'\1\2\3\4'; m = 'stored'
        if m.isdigit(): number, packed = int(m), text
        else: number, packed = (0, text) if m == 'stored' else (6, implode(text, MODES[m], int(dic or 4096)))
        r += b'TWRX' + struct.pack('<5H3L2H', 10, 0, number, 0x6000, 0x1a21, zlib.crc32(text), len(packed), len(text), len(name), len(extra)) + name.encode() + extra + packed
    return r + b'PK\1\2'

# ---- floppy disks: KB: (cylinders, sectors, sectors per cluster, entries of the root, sectors of a FAT, media byte)
FORMATS = {360: (40, 9, 2, 112, 2, 0xfd), 720: (80, 9, 2, 112, 3, 0xf9), 1200: (80, 15, 1, 224, 7, 0xf9), 1440: (80, 18, 1, 224, 9, 0xf0)}
def layout(kb): cyl, sec, per, root, fat, media = FORMATS[kb]; data = 1 + 2*fat + root//16; return cyl*2*sec, per, root, fat, media, data, (cyl*2*sec - data)//per
def make_disk(kb, files, label=None, free=None):
    """files: {name: bytes}; free: only so many KB stay free (the other clusters are marked bad)"""
    total, per, root, fat, media, first, clusters = layout(kb); cyl, sec = FORMATS[kb][:2]; img = bytearray(total*512); f = [0]*(clusters + 2); f[0] = 0xf00 | media; f[1] = 0xfff; entries = []; c = 2
    img[:62] = b'\xeb\x3c\x90MSDOS5.0' + struct.pack('<HBHBHHBHHHLL', 512, per, 1, 2, root, total, media, fat, sec, 2, 0, 0) + b'\0\0\x29' + b'\x34\x12\x34\x12' + b'NO NAME    ' + b'FAT12   '; img[510:512] = b'\x55\xaa'
    entry = lambda n, attr, start, size: n + bytes([attr]) + bytes(10) + struct.pack('<HHHL', 0x6000, 0x1a21, start, size)
    if label: entries.append(entry(label.ljust(11).encode(), 8, 0, 0))
    for n, d in files.items():
        k = -(-len(d) // (per*512)); stem, _, ext = n.partition('.'); entries.append(entry((stem.ljust(8) + ext.ljust(3)).encode(), 0x20, c if k else 0, len(d))); o = (first + (c-2)*per)*512; img[o:o+len(d)] = d
        for i in range(k): f[c] = c + 1 if i < k - 1 else 0xfff; c += 1
    assert c <= len(f), f'too much for a disk of {kb} KB'
    if free is not None:
        for i in range(c + free*1024//(per*512), len(f)): f[i] = 0xff7
    b = bytearray(fat*512)
    for i, v in enumerate(f): o = i*3//2; w = b[o] | b[o+1] << 8; w = w & 0xf | v << 4 if i & 1 else w & 0xf000 | v; b[o:o+2] = w.to_bytes(2, 'little')
    img[512:512+fat*512] = b; img[512+fat*512:512+2*fat*512] = b; o = (1 + 2*fat)*512; e = b''.join(entries); img[o:o+len(e)] = e
    assert len(img) == total*512; return bytes(img)
def read_disk(img):
    """{name: bytes, directories None, 'label': ..}"""
    kb = len(img)//1024; total, per, root, fat, media, first, clusters = layout(kb); b = img[512:]; r = {}
    def chain(c):
        d = b''
        while 2 <= c < 0xff0: d += img[(first + (c-2)*per)*512:][:per*512]; w = b[c*3//2] | b[c*3//2+1] << 8; c = w >> 4 if c & 1 else w & 0xfff
        return d
    def folder(d, path):
        for i in range(0, len(d), 32):
            e = d[i:i+32]
            if not e[0]: break
            if e[0] == 0xe5 or e[0] == 0x2e or e[11] == 15: continue
            n = path + e[:8].decode('cp437').rstrip() + ('.' + e[8:11].decode('cp437').rstrip() if e[8:11].strip() else ''); start, size = struct.unpack('<HL', e[26:32])
            if e[11] & 8: r['label'] = e[:11]
            elif e[11] & 16: r[n] = None; folder(chain(start), n + '/')
            else: r[n] = chain(start)[:size]
    folder(img[(1 + 2*fat)*512:first*512], ''); return r

if __name__ == '__main__': print(original())
