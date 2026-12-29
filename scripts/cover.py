"""Code coverage of the original LEGGO.EXE for scripts/lockstep.py: basic blocks from ghidra/out/LEGGO.asm, collected hits in build/cover.json, reports. See doc/lockstep.md."""
import bisect, json, os, re, struct, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); STORE = ROOT + '/build/cover.json'; CODE_END = 0xca30; ASM = ROOT + '/ghidra/out/LEGGO.asm'      # lsprog.py changes these for the other programs
JCC = re.compile(r'(J(?!MP)\w+|LOOP\w*) '); ENDS = re.compile(r'(JMP|RET|RETF|IRET)\b')

class Block:
    def __init__(s, at, func, text): s.at, s.func, s.text, s.n, s.label, s.note = at, func, text, 1, '', ''

def blocks(skip=()):
    """[Block] sorted by address. Starts: function heads, labels, the instruction behind a jump or return. skip: (start, end) of variables in the code segment"""
    r = {}; base = 0; seen = set(); func = '?'; heads = {}; new = True; label = note = ''; cur = None
    for l in open(ASM, encoding='latin1'):
        l = l.rstrip()
        m = re.match(r'; ==== (\w+) @([0-9a-f]+):([0-9a-f]+)', l)
        if m: func = m[1]; base = (int(m[2], 16) - 0x1000)*16; heads[base + int(m[3], 16)] = func; new = True; label = note = ''; continue
        if l.startswith(';'): note = note or l[1:].strip(); continue
        m = re.match(r'(\w+):$', l)
        if m: new = True; label = m[1]; continue
        m = re.match(r'  ([0-9a-f]{4}) (.*)', l)
        if not m: continue
        at = base + int(m[1], 16); t = m[2]
        if at in seen: cur = None; new = True; label = ''; continue                      # Ghidra prints some code in two functions
        seen.add(at)
        if new or cur is None: cur = r[at] = Block(at, func, t); cur.label = label; cur.note = note if at in heads else ''; new = False; label = ''
        else: cur.n += 1
        if JCC.match(t + ' ') or ENDS.match(t): new = True
    for at, f in heads.items():
        if at in r: r[at].func = f
    return [b for a, b in sorted(r.items()) if a < CODE_END and not any(x <= a < y for x, y in skip)]

def table(bl, img, sites):
    """LSGATE.COV: count, addresses, original bytes. Blocks that begin with a stop of the harness are counted there"""
    a = [b.at for b in bl if b.at not in sites]; return struct.pack(f'<H{len(a)}H', len(a), *a) + bytes(img[x] for x in a)

def hits(bl, image, cb, sites, site_offset):
    """addresses of executed blocks: the INT 3 is gone, or the harness stop there was reached"""
    s = {x: cb[site_offset + i*8 + 6] for i, x in enumerate(sites)}; return [b.at for b in bl if (s[b.at] if b.at in s else image[b.at] != 0xcc)]

def load():
    try: return json.load(open(STORE))
    except FileNotFoundError: return {'scenarios': {}, 'blocks': {}}

def merge(name, found, complete):
    """replaces the hits of scenario name, or adds to them when the run did not reach its end"""
    import msvcrt
    os.makedirs(os.path.dirname(STORE), exist_ok=True)
    with open(STORE + '.lock', 'a+b') as lock:
        while True:
            lock.seek(0)
            try: msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1); break
            except OSError: time.sleep(.05)
        d = load(); b = {k: set(v) for k, v in d['blocks'].items()}
        if complete:
            for v in b.values(): v.discard(name)
        for x in found: b.setdefault('%04x' % x, set()).add(name)
        d['blocks'] = {k: sorted(v) for k, v in sorted(b.items()) if v}; n = sum(name in v for v in b.values()); d['scenarios'][name] = {'blocks': n, 'complete': bool(complete), 'time': time.strftime('%Y-%m-%d %H:%M')}
        t = STORE + f'.{os.getpid()}'
        with open(t, 'w') as f: json.dump(d, f, indent=0)
        for i in range(100):
            try: os.replace(t, STORE); break
            except OSError: time.sleep(.05)                    # somebody reads it
        else: raise OSError('cannot replace ' + STORE)
    return n

def exists(name): n = name.split('@')[0]; return os.path.isfile(f'{ROOT}/scripts/scenarios/{n}.txt')

def report(bl, where=None, missing=False, by_scenario=False, every=False):
    """prints the figures. where: LO-HI or part of a function name"""
    d = load(); names = [n for n in sorted(d['scenarios']) if every or exists(n)]; ok = set(names); hit = {int(k, 16): ok & set(v) for k, v in d['blocks'].items()}
    m = re.fullmatch(r'([0-9a-fA-F]+)-([0-9a-fA-F]+)', where or '')
    if m: bl = [b for b in bl if int(m[1], 16) <= b.at <= int(m[2], 16)]
    elif where: bl = [b for b in bl if where in b.func]
    if not bl: print('no blocks there'); return
    pc = lambda a, n: f'{100*a/n:5.1f}%' if n else '  -  '
    if by_scenario:
        print('blocks  only here  scenario'); own = {n: 0 for n in names}; all_ = dict(own)
        for b in bl:
            h = hit.get(b.at, ())
            for n in h: all_[n] += 1; own[n] += len(h) == 1
        for n in sorted(names, key=lambda x: -all_[x]): print(f'{all_[n]:6} {own[n]:10}  {n}' + ('' if d['scenarios'][n]['complete'] else '   (last run did not reach its end)'))
    else:
        f = {}
        for b in bl: f.setdefault(b.func, []).append(b)
        for n, l in sorted(f.items(), key=lambda x: x[1][0].at if missing else (sum(bool(hit.get(b.at)) for b in x[1]) / len(x[1]), x[1][0].at)):
            k = sum(bool(hit.get(b.at)) for b in l)
            if missing and k == len(l): continue
            print(f'{pc(k, len(l))} {k:4} of {len(l):4}  {l[0].at:04x} {n}' + (f'   ; {l[0].note[:110]}' if missing and l[0].note and not k else ''))
            if missing and k:
                for b in l:
                    if not hit.get(b.at): print(f'             {b.at:04x} {b.label + ": " if b.label and not b.label.startswith("LAB_") else ""}{b.text}   ({b.n} instructions)')
    k = sum(bool(hit.get(b.at)) for b in bl); i = sum(b.n for b in bl); j = sum(b.n for b in bl if hit.get(b.at)); fs = {b.func for b in bl}; fh = {b.func for b in bl if hit.get(b.at)}
    print(f'TOTAL {pc(k, len(bl))} of blocks ({k} of {len(bl)}), {pc(j, i)} of instructions ({j} of {i}), {len(fh)} of {len(fs)} functions entered, {len(names)} scenarios')
