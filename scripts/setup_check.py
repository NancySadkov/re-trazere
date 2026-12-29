#!/usr/bin/env python3
"""Runs the original and the rebuilt SETUP.EXE with the same keys, each in its own headless DOSBox-X, and compares them.

  python scripts/setup_check.py [SCENARIO..] [-v]     default: all of scripts/scenarios/setup; -v prints the screens
  --rebuild EXE     default build/setup/SETUP.EXE       --a EXE     default ghidra/bin/SETUP.unp.exe
  --units           instead: single functions in the Python PC (setup_units.py)
SETUP runs under SKGATE.COM (scripts/scenarios/setup/skgate.asm). Compared are: the text screen with cursor and video mode whenever a key is
asked for and at the end, the sequence of all DOS calls with file names, written data and results, a sum of the screen at each of them,
the exit code and all files afterwards. game/ is never touched: the drive is a new directory.

A scenario has one command per line, # starts a comment:
  machine NAME      DOSBox machine type (svga_s3); cycles N (20000); memory KB: free memory left to SETUP (all)
  args TEXT         command line
  keys KEY..        characters, "text", or enter esc back space up down left right home end altx f1; KEY*3 three times
  fail CALL [skip N] [times N] code N | short N | critical N [ah H]     DOS function (hex) fails; times 0: always; critical: int 24h with
                    this AH (1b: writing, FAT) comes first; dos LINE: a DOS command before the start
  file NAME TEXT    file on the drive before; readonly NAME; remove NAME; dir NAME
  screen TEXT       must have been on a screen (blanks count as one)
  exit N            exit code (1)
For the installation (setup_full.py; scenarios full_*):
  full              original with its patches taken back, and the --full build; the original disk is in drive A
  original DRIVE [skip N] [code HEX]    drive with the original disk (none: no such disk); N checks fail first; error in the other drives (4)
  disk DRIVE KB [label=TEXT] [free=KB] FILE..   a floppy disk; several for one drive: keys swap:a2 puts the second one in. dist1, dist2: the
                    distribution disks (DI1.QPZ, LEGEND01..03.TZF / DI2.QPZ, 04, 05); an archive by its name; NAME=TEXT; SETUP.EXE
  member ARCHIVE NAME METHOD SIZE KIND    contents of an archive instead of the usual ones: setup_full.archive, setup_full.content
  installed N       so many files, on all disks, must have the name and the contents of a member of the archives
  damage ARCHIVE OFFSET HEX; cut ARCHIVE LENGTH
  limit KB          so much is free for data of SETUP; program PATH    default C:\\SETUP.EXE
  poke NAME+OFFSET VALUE  changes an initialised variable at the first key; also as a key: poke:NAME+OFFSET=VALUE. VALUE: hex bytes, @NAME+OFFSET
                    (an address), 'text' (with a 0 at the end, _ for a blank); several with commas
  keys now:KEY      a key that is there when the program only looks (Alt-X while it copies); after:N now:KEY: at the N+1st look (N up to 255)
  keys call:FUNCTION(ARGS)    calls a function of SETUP; "text", number or @NAME+OFFSET"""
import sys, os, re, glob, shutil, struct, subprocess, time, shlex, threading
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import run, ROOT, EMU
from slots import slot
from lockstep import end_with_me
import setup_full
DIR = ROOT + '/scripts/scenarios/setup'; TMP = ROOT + '/tmp/setup_check'; TIMEOUT = 120
KEYS = dict(enter=[13], esc=[27], back=[8], space=[32], tab=[9], up=[0xff, 0x48], down=[0xff, 0x50], left=[0xff, 0x4b], right=[0xff, 0x4d], home=[0xff, 0x47], end=[0xff, 0x4f], altx=[0xff, 0x2d], f1=[0xff, 0x3b])
NO_RESULT = {0x1a, 0x48, 0x4a, 0x35, 0x25, 0x62, 0x2a, 0x2c, 0x51, 0x52, 0x34}                 # results are addresses (1a: none), sizes of the program, or the time

def gate():
    os.makedirs(TMP, exist_ok=True); src = open(DIR + '/skgate.asm', 'rb').read().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'); com = TMP + '/SKGATE.COM'; asm = TMP + '/SKGATE.ASM'
    if not os.path.exists(com) or not os.path.exists(asm) or open(asm, 'rb').read() != src:
        open(asm, 'wb').write(src)
        for f in (com, TMP + '/SKGATE.OBJ'):
            if os.path.exists(f): os.remove(f)
        run(TMP, ['tasm /mx /m2 skgate.asm > gate.log', 'tlink /t skgate.obj >> gate.log'], 100)
        if not os.path.exists(com): print(open(TMP + '/gate.log').read()); sys.exit(2)
    return com

def scenario(path):
    o = dict(machine='svga_s3', cycles=20000, memory=0, args='', keys=[], fail=[], file=[], readonly=[], remove=[], dir=[], screen=[], exit=1, dos=[], full=False, original=None, disk=[], member={}, damage=[], cut=[], limit=0, installed=-1, program='C:\\SETUP.EXE', actions=[])
    for l in open(path):
        w = shlex.split(l, comments=True, posix=False) if '"' in l else l.split('#')[0].split()
        if not w: continue
        c, a = w[0], w[1:]
        if c == 'keys':
            for k in a:
                if k.startswith('after:'): o['keys'].append(0x300 + int(k[6:])); continue
                if k.startswith('now:'): o['keys'] += [0x100 | x for x in KEYS.get(k[4:].lower()) or [ord(k[4:])]]; continue
                if re.match('(swap|poke|call):', k): o['actions'].append(k); o['keys'].append(0x200 + len(o['actions']) - 1); continue
                m = re.fullmatch(r'(.+)\*(\d+)', k); n = int(m[2]) if m and k[0] != '"' else 1; k = m[1] if n > 1 or (m and k[0] != '"') else k
                o['keys'] += (KEYS[k.lower()] if k.lower() in KEYS else [ord(x) for x in (k[1:-1] if k[0] == '"' else k)])*n
        elif c == 'fail':
            f = dict(skip=0, times=1, how=0, code=0); ah = 0x1b; i = 1
            while i < len(a):
                if a[i] == 'ah': ah = int(a[i+1], 16)
                elif a[i] in ('code', 'short', 'critical'): f['how'] = ('code', 'short', 'critical').index(a[i]); f['code'] = int(a[i+1])
                else: f[a[i]] = int(a[i+1])
                i += 2
            if f['how'] == 2: f['code'] |= ah << 8
            o['fail'].append((int(a[0], 16), f['how'], f['skip'], f['times'], f['code']))
        elif c == 'file': o['file'].append((a[0], ' '.join(a[1:]).strip('"')))
        elif c in ('readonly', 'remove', 'dir'): o[c] += a
        elif c == 'screen': o['screen'].append(' '.join(l.split('#')[0].split()[1:]))
        elif c == 'dos': o['dos'].append(l.split(None, 1)[1].strip())
        elif c == 'args': o['args'] = ' '.join(a)
        elif c == 'full': o['full'] = True; o['original'] = o['original'] or (0, 0, 4)
        elif c == 'original': w = dict(zip(a[1::2], a[2::2])); o['original'] = ({'none': 0xfe}.get(a[0], ord(a[0].lower()[0]) - 97), int(w.get('skip', 0)), int(w.get('code', '4'), 16))
        elif c == 'disk': o['disk'].append((a[0].lower(), int(a[1]), a[2:]))
        elif c == 'member': o['member'].setdefault(a[0], []).append((a[1], a[2], int(a[3]), a[4]))
        elif c == 'damage': o['damage'].append((a[0], int(a[1]), bytes.fromhex(a[2])))
        elif c == 'cut': o['cut'].append((a[0], int(a[1])))
        elif c == 'poke': o['actions'].append(f'poke:{a[0]}={a[1]}'); o['keys'].insert(0, 0x200 + len(o['actions']) - 1)
        elif c in o: o[c] = type(o[c])(a[0])
        else: sys.exit(f'{path}: unknown command {c}')
    return o

ARCHIVES = {                                                             # name, method, bytes, kind: sizes around the blocks of 2000h and 4000h bytes
    'LEGEND01.TZF': [('ENGINE.BIN', 'binary', 20000, 'LEGGO.EXE'), ('README.TXT', 'ascii', 9000, 'text'), ('EMPTY.DAT', 'stored', 0, 'zeros')],
    'LEGEND02.TZF': [('A8191.PAC', 'stored', 8191, 'random'), ('A8192.PAC', 'stored', 8192, 'random'), ('A8193.PAC', 'extra', 8193, 'random'), ('P4095.PAC', 'binary/1024', 4095, 'text'), ('P4096.PAC', 'ascii/2048', 4096, 'text'), ('P4097.PAC', 'binary', 4097, 'text')],
    'LEGEND03.TZF': [('Z16384.PAC', 'binary', 16384, 'zeros'), ('R16385.PAC', 'binary', 16385, 'random'), ('ONE.PAC', 'stored', 1, 'text')],
    'LEGEND04.TZF': [('ROOM1.ROM', 'ascii', 12288, 'text'), ('ROOM2.ROM', 'ascii/1024', 700, 'text')],
    'LEGEND05.TZF': [('SPIT.VOC', 'binary/2048', 30000, 'SELECT.EXE'), ('NOEXT', 'stored', 33, 'text')]}
def disk_files(o, exe, spec):
    """(files, label, free KB) of a disk command"""
    r = {}; label = free = None
    def tzf(n):
        d = bytearray(setup_full.archive(o['member'].get(n) or ARCHIVES[n]))
        for m, at, b in o['damage']:
            if m == n: d[at:at+len(b)] = b
        for m, k in o['cut']:
            if m == n: d = d[:k]
        return bytes(d)
    for x in spec:
        n, eq, v = x.partition('=')
        if n == 'label': label = v.replace('_', ' ')
        elif n == 'free': free = int(v)
        elif n in ('dist1', 'dist2'): k = int(n[4]); r[f'DI{k}.QPZ'] = b'1'; r.update((a, tzf(a)) for a in (list(ARCHIVES)[:3] if k == 1 else list(ARCHIVES)[3:]))
        elif n[0] == '-': r.pop(n[1:], None)
        elif n == 'SETUP.EXE': r[n] = open(exe, 'rb').read()
        else: r[n] = v.encode() if eq else tzf(n)
    return r, label, free
def place(x): n, _, k = x[1:].partition('+'); return setup_full.data(n) + int(k or 0)      # @NAME+OFFSET
def value(x): return struct.pack('<H', place(x)) if x[0] == '@' else x[1:-1].replace('_', ' ').encode() + b'\0' if x[0] == "'" else bytes.fromhex(x)
def action(a, side):
    kind, _, a = a.partition(':')
    if kind == 'swap': c = f' /C Z:\\SYSTEM\\IMGSWAP {a[0]} {a[1:]} >NUL'.encode(); return bytes([1, len(c)]) + c + b'\r'
    if kind == 'poke': n, v = a.split('='); n, _, k = n.partition('+'); v = b''.join(value(x) for x in re.findall(r"'[^']*'|[^,]+", v)); return b'\2' + struct.pack('<HB', setup_full.data(n) + int(k or 0), len(v)) + v
    n, args = re.fullmatch(r'(\w+)\((.*)\)', a).groups(); at = setup_full.functions()[n.upper()][side]; r = []
    for x in re.findall(r'"[^"]*"|[-@+\w]+', args):
        if x[0] == '"': t = x[1:-1].encode() + b'\0'; t += b'\0'*(len(t) % 2); r.append(bytes([1, len(t)]) + t)
        else: r.append(b'\0' + struct.pack('<H', place(x) if x[0] == '@' else int(x, 0) & 0xffff))
    source = ' '.join(open(f, encoding='utf-8').read() for f in glob.glob(ROOT + '/src/setup/*.c'))
    if not re.search(r'\bpascal ' + n + r'\(', source): r.reverse()                                        # C: the last argument first
    return b'\3' + struct.pack('<HB', at, len(r)) + b''.join(r)

def play(exe, o, out, side=0, cover=None):
    """the log and the files. cover: contents of COVER.BIN"""
    for f in glob.glob(out + '/**/*', recursive=True): os.chmod(f, 0o666)                 # else read-only files stay
    for i in range(50):                                                      # Windows may need a moment to let go of the files
        shutil.rmtree(out, ignore_errors=True)
        if not os.path.exists(out): break
        time.sleep(.1)
    d = out + '/drive'; os.makedirs(d); shutil.copyfile(exe, d + '/SETUP.EXE'); shutil.copyfile(gate(), d + '/SKGATE.COM')
    shutil.copyfile(ROOT + '/game/LEGEND.CFG', d + '/LEGEND.CFG'); os.chmod(d + '/LEGEND.CFG', 0o666)
    for n, t in o['file']: os.makedirs(os.path.dirname(d + '/' + n), exist_ok=True); open(d + '/' + n, 'w', newline='').write(t)
    for n in o['remove']: os.remove(d + '/' + n)
    for n in o['dir']: os.makedirs(d + '/' + n, exist_ok=True)
    for n in o['readonly']: os.chmod(d + '/' + n, 0o444)
    os.makedirs(out + '/d')                                              # DRIVE_D in dos lines
    if cover: open(d + '/COVER.BIN', 'wb').write(cover)
    mounts = {}
    for i, (drive, kb, spec) in enumerate(o['disk']):
        f, label, free = disk_files(o, exe, spec); n = f'{out}/{drive}{len(mounts.get(drive, [])) + 1}.img'; open(n, 'wb').write(setup_full.make_disk(kb, f, label, free)); mounts.setdefault(drive, []).append(n)
    prot = o['original'] or (0xff, 0, 4); limit = (o['limit']*64 + 0x1010 + dgroup(exe)) if o['limit'] else 0; entries = [action(a, side) for a in o['actions']]; table = b''
    tail = (' ' + o['args'] if o['args'] else '').encode()
    body = (bytes([len(tail)]) + tail + b'\r' + struct.pack('<H', len(o['fail'])) + b''.join(struct.pack('<BBHHH', *f) for f in o['fail']) + struct.pack('<%dH' % (len(o['keys'])+1), *o['keys'], 0)); at = 24 + len(body); k = at + 2*len(entries)
    for e in entries: table += struct.pack('<H', k); k += len(e)
    assert k <= 6000, 'too many keys'
    open(d + '/SKGATE.IN', 'wb').write(struct.pack('<BBHHH16s', prot[0], prot[2], prot[1], limit, at, o['program'].encode()) + body + table + b''.join(entries))
    with open(out + '/dosbox.conf', 'w') as f:
        f.write(f'[sdl]\noutput = surface\n[dosbox]\nmachine = {o["machine"]}\nmemsize = 4\nfastbioslogo = true\nstartbanner = false\nquit warning = false\n[cpu]\ncore = normal\ncputype = 386\ncycles = fixed {o["cycles"]}\n'
                f'[mixer]\nnosound = true\n[speaker]\npcspeaker = false\n[dos]\nxms = false\nems = false\numb = false\nfloppy drive data rate limit = 0\nnetwork redirector = false\n[autoexec]\nmount c "{d}"\n' + ''.join(f'imgmount {k} ' + ' '.join(f'"{n}"' for n in v) + ' -t floppy\n' for k, v in mounts.items()) + 'c:\n' + ''.join(x.replace('DRIVE_D', out + '/d') + '\n' for x in o['dos']) + 'cls\n' + (f'loadfix -{o["memory"]} skgate\n' if o['memory'] else 'skgate\n') + 'echo done > c:\\ended.flg\n')
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy'); env.pop('HARNPORT', None)
    p = subprocess.Popen([EMU, '-noconsole', '-conf', out + '/dosbox.conf'], cwd=out, env=env, creationflags=0x08000000 if os.name == 'nt' else 0, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        end_with_me(p); t = time.time() + TIMEOUT; flag = d + '/ENDED.FLG'
        while not os.path.exists(flag) and time.time() < t and p.poll() is None: time.sleep(.05)
        ended = os.path.exists(flag); time.sleep(.1)
    finally:
        p.terminate()
        try: p.wait(5)
        except Exception: p.kill()
    log = open(d + '/SKGATE.LOG', 'rb').read() if os.path.exists(d + '/SKGATE.LOG') else b''; r = []; i = 0
    while i + 3 <= len(log): n = log[i+1] | log[i+2] << 8; r.append((chr(log[i]), log[i+3:i+3+n])); i += 3 + n
    files = {}
    for f in glob.glob(d + '/**/*', recursive=True):
        n = os.path.relpath(f, d).upper().replace('\\', '/')
        if n not in ('SETUP.EXE', 'SKGATE.COM', 'SKGATE.IN', 'SKGATE.LOG', 'ENDED.FLG', 'COVER.BIN', 'COVER.OUT'): files[n] = open(f, 'rb').read() if os.path.isfile(f) else None
    for v in mounts.values():
        for n in v: files.update((os.path.basename(n)[:-4].upper() + ':' + k, x) for k, x in setup_full.read_disk(open(n, 'rb').read()).items() if k != 'SETUP.EXE'); os.remove(n)
    return dict(log=r, files=files, ended=ended)
def dgroup(exe):
    """paragraph of the data segment, from the map; 64 KB behind it starts the far heap"""
    return int(re.search(r'^ ([0-9A-F]{5})H .* _DATA ', open(os.path.dirname(exe) + '/SETUP.MAP').read(), re.M)[1], 16) >> 4 if os.path.basename(exe) == 'SETUP.EXE' else 0xbb0

def text(screen): return '\n'.join(screen[8+i*160:8+i*160+160:2].decode('cp437').translate({i: '.' for i in range(32)}).rstrip() for i in range(25))
def show(k, d):
    if k == 'D':
        ax, bx, cx, s, r, f, crit = struct.unpack('<7H', d[:14]); t = d[14:]; t = t if ax >> 8 == 0x40 else t.rstrip(b'\0')
        return f'DOS {ax:04x} BX={bx:04x} CX={cx:04x} {t[:60]!r} -> {r:04x}{" carry" if f else ""}{f" critical error answer {crit & 255}" if crit != 0xffff else ""}, screen sum {s:04x}'
    if k in 'KE': ax, m, c, h = struct.unpack('<4H', d[:8]); return ('key %02x' % (ax & 255) if k == 'K' else 'end, exit code %02x' % (ax & 255)) + f', mode {m & 255:x}, cursor {c:04x} shape {h:04x}'
    return f'{k} {d.hex()}'
def comparable(k, d):
    if k != 'D': return d
    v = list(struct.unpack('<7H', d[:14])); f = v[0] >> 8
    if f in NO_RESULT: v[1] = v[2] = 0; v[4] = 0
    if f not in (0x3e, 0x3f, 0x40, 0x42, 0x44, 0x45, 0x46, 0x57): v[1] = 0                                        # BX, CX: whatever was left in them
    if f not in (0x3c, 0x3f, 0x40, 0x42, 0x4e, 0x57) and v[0] != 0x4301: v[2] = 0
    if f == 0x2f or f == 0x56 and not v[5]: v[4] = 0                                                            # AL as it was
    if f in (0x19, 0x1a, 0x1c, 0x2f, 0x0e, 0x30): v[4] = v[4] & 255 if f != 0x30 else v[4]
    if f not in (0x25, 0x33, 0x35, 0x3d, 0x42, 0x43, 0x44, 0x4c, 0x57): v[0] &= 0xff00                              # AL is no argument there
    t = d[14:]
    return tuple(v), t if f == 0x40 else t.split(b'\0')[0]

def called(o, log):
    """results of called functions: nothing for void, a pointer only as 0 or not"""
    source = '\n'.join(open(f, encoding='utf-8').read() for f in glob.glob(ROOT + '/src/setup/*.c')); names = [re.match(r'call:(\w+)', a)[1] + ' without answer'*(a.startswith('call:message_box') and a.endswith(',0)')) for a in o['actions'] if a[:5] == 'call:']; r = []
    for k, d in log:
        if k == 'R' and names:
            n = names.pop(0); t = re.search(r'^(?=\w)((?:static )?[\w ]+?\*?) ?(?:pascal )?' + n + r'\(', source, re.M); t = t[1].strip() if t else 'void'; v = struct.unpack('<H', d)[0]
            v = 0 if t[:4] == 'void' else v != 0 if t[-1:] == '*' else v & 255 if t == 'char' else v; d = struct.pack('<H', v)
        r.append((k, d))
    return r

def check(name, exes, verbose=False):
    path = name if os.path.exists(name) else f'{DIR}/{name}.txt'; name = os.path.splitext(os.path.basename(path))[0]; o = scenario(path); bad = []; r = [None, None]
    if o['full']: exes = setup_full.original(), setup_full.REBUILD
    for _, _, spec in o['disk']: disk_files(o, exes[0], spec)                  # packs the files here: not in two threads
    def side(i): r[i] = play(exes[i], o, f'{TMP}/{name}_{"ab"[i]}', i)
    with slot('emulator'):
        t = [threading.Thread(target=side, args=(i,)) for i in (0, 1)]
        for x in t: x.start()
        for x in t: x.join()
    a, b = r
    if a is None or b is None: return ['did not run'], None
    a['log'], b['log'] = called(o, a['log']), called(o, b['log'])
    for x, n in ((a, 'original'), (b, 'rebuild')):
        if not x['ended']: bad.append(f'{n} did not end' + (f': last {show(*x["log"][-1])}' if x['log'] else ''))
    for i, (x, y) in enumerate(zip(a['log'], b['log'])):
        if x[0] != y[0] or comparable(*x) != comparable(*y):
            bad.append(f'record {i}: original {show(*x)}\n      rebuild  {show(*y)}')
            if x[0] in 'KE' and y[0] in 'KE': bad += [f'      row {j}: {p!r}\n           {q!r}' for j, (p, q) in enumerate(zip(text(x[1]).split('\n'), text(y[1]).split('\n'))) if p != q][:5]
            if len(bad) > 8: break
    if len(a['log']) != len(b['log']): bad.append(f'{len(a["log"])} records in the original, {len(b["log"])} here')
    for n in sorted(set(a['files']) | set(b['files'])):
        if a['files'].get(n, 0) != b['files'].get(n, 0): p, q = (x["files"].get(n, 'missing') for x in (a, b)); bad.append(f'file {n}: {len(p or "")}/{len(q or "")} bytes, {p[:200] if p else p!r} / {q[:200] if q else q!r}')
    screens = [d for k, d in a['log'] if k in 'KE']; seen = ' '.join(' '.join(text(d).split()) for d in screens)
    seen = re.sub(r'[^\x20-\x7e]', ' ', seen); seen = ' '.join(seen.split())
    for t in o['screen']:
        if t not in seen: bad.append(f'never on the screen: {t}')
    if o['installed'] >= 0:
        have = [(n.split('/')[-1].split(':')[-1], x) for n, x in a['files'].items()]; n = sum((m[0], setup_full.content(m[3], m[2])) in have for k in ARCHIVES for m in o['member'].get(k) or ARCHIVES[k])
        if n != o['installed']: bad.append(f'{n} files installed, expected {o["installed"]}')
    x = next((d for k, d in a['log'] if k == 'X'), None); code = x[0] if x else None
    if code != o['exit']: bad.append(f'exit code {code}, expected {o["exit"]}')
    for i, f in enumerate(o['fail']):
        if not any(k == 'D' and d[1] == f[0] for k, d in a['log']): bad.append(f'no DOS call {f[0]:02x}: the failure was not used')
    if verbose:
        for k, d in a['log']: print(show(k, d)); k in 'KE' and print(text(d))
    return bad, dict(screens=len(screens), calls=sum(k == 'D' for k, d in a['log']), cfg=a['files'].get('LEGEND.CFG'), files=len(a['files']))

if __name__ == '__main__':
    a = sys.argv[1:]; sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    if '--units' in a: import setup_units; sys.exit(setup_units.main([x for x in a if x != '--units']))
    opt = lambda n, d: (lambda i: (a.pop(i), a.pop(i))[1])(a.index(n)) if n in a else d
    exes = opt('--a', ROOT + '/ghidra/bin/SETUP.unp.exe'), opt('--rebuild', ROOT + '/build/setup/SETUP.EXE'); v = '-v' in a; a = [x for x in a if x != '-v']; wrong = 0
    names = a or [os.path.basename(f)[:-4] for f in sorted(glob.glob(DIR + '/*.txt'))]; gate()
    for n in names:
        bad, info = check(n, exes, v); wrong += bool(bad)
        print(f'{n}: ' + ('EQUAL' if not bad else 'DIFFERENT') + (f', {info["screens"]} screens, {info["calls"]} DOS calls, {info["files"]} files, LEGEND.CFG {(info["cfg"] or b"none").decode("latin1").split()}' if info else '')); [print('   ' + x) for x in bad]
        sys.stdout.flush()
    print(f'{len(names) - wrong} of {len(names)} scenarios equal'); sys.exit(1 if wrong else 0)
