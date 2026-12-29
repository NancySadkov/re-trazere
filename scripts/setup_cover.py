#!/usr/bin/env python3
"""Which code of the original SETUP.EXE do the scenarios of setup_check.py run?

  python scripts/setup_cover.py [SCENARIO..] [-v]     default: all; -v: also every place that was not reached. Result also in build/setup_cover.json
Each scenario runs once more, with INT 3 at the start of every piece of code (after a jump, call or return, and at each target of a jump);
SKGATE.COM puts the byte back when it is reached. Only the functions of the program and of the PKWARE library, not Borland's.
Not inside run_encrypted_checksum: the interrupt vectors are overwritten there."""
import sys, os, re, glob, json, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import ROOT
from slots import slot
import setup_check as c, setup_full
from setup_code import modules, md, original_functions, ORIGINAL
PKWARE = 0xa970; PATCHED = 'configure_options_full', 'run_configuration', 'check_original_disk', 'write_config_file'

def places():
    """{function: [offsets]}"""
    r = {}; f = None
    for l in open(ROOT + '/ghidra/out/SETUP.asm', encoding='latin1'):
        m = re.match(r'; ==== (\S+) @(\w+):(\w+)', l)
        if m: f = m[1]; base = (int(m[2], 16) - 0x1000)*16; first = True; r[f] = set(); inside[f] = set(); continue
        m = re.match(r'  ([0-9a-f]{4}) (\S+)\s*(\S*)', l)
        if not m or not f: continue
        o = base + int(m[1], 16); inside[f].add(o)
        if first: r[f].add(o)
        first = m[2][0] == 'J' or m[2] in ('CALL', 'CALLF', 'LOOP')
        t = re.search(r'LAB_(\w{4})_(\w{4})', l)
        if t: targets.append((f, (int(t[1], 16) - 0x1000)*16 + int(t[2], 16)))
    for f, t in targets:
        if t in inside[f]: r[f].add(t)
    own = {n.lower().lstrip('_') for x in glob.glob(ROOT + '/build/setup_full/*.OBJ') for m in modules(open(x, 'rb').read()) for _, _, n in m['pubs']}
    return {f: sorted(v if f != 'run_encrypted_checksum' else [min(v)]) for f, v in r.items() if v and (min(v) >= PKWARE or f.lower().lstrip('_') in own)}
inside = {}; targets = []
def restored(p):
    """the same for ORIGINAL.EXE of setup_full.py: the listing has the changed code of four functions"""
    d = open(setup_full.original(), 'rb').read(); d = d[struct.unpack('<H', d[8:10])[0]*16:]; starts = sorted(x[0] for x in original_functions().values()); r = dict(p)
    for f in PATCHED:
        a = original_functions()[f.upper()][0]; b = min(x for x in starts if x > a); v = {a}; code = list(md().disasm(d[a:b], a))
        for i, k in enumerate(code):
            if k.mnemonic[0] == 'j' or k.mnemonic in ('call', 'loop'): v.add(k.address + k.size)
            if k.mnemonic[0] == 'j' and k.op_str[:2] == '0x': v.add(int(k.op_str, 16))
        r[f] = sorted(v & {k.address for k in code})
    return r

def main(a):
    v = '-v' in a; names = [x for x in a if x[0] != '-'] or [os.path.basename(f)[:-4] for f in sorted(glob.glob(c.DIR + '/*.txt'))]; p = restored(places()); out = c.TMP + '/cover'; os.makedirs(out, exist_ok=True); reached = set(); c.gate()
    exes = {}
    for full in (False, True):
        all = sorted(x for y in (p if full else places()).values() for x in y); d = bytearray(open(setup_full.original() if full else ORIGINAL, 'rb').read()); h = struct.unpack('<H', d[8:10])[0]*16; old = bytes(d[h+x] for x in all)
        for x in all: d[h+x] = 0xcc
        f = f'{out}/COVER{int(full)}.EXE'; open(f, 'wb').write(d)
        exes[full] = f, struct.pack('<H', len(all)) + b''.join(struct.pack('<H', x if x < PKWARE else x - PKWARE) for x in all) + old + bytes(x >= PKWARE for x in all), all
    for n in names:
        o = c.scenario(f'{c.DIR}/{n}.txt'); f, table, all = exes[o['full']]
        for _, _, spec in o['disk']: c.disk_files(o, f, spec)
        with slot('emulator'): r = c.play(f, o, f'{out}/run', 0, table)
        q = f'{out}/run/drive/COVER.OUT'; m = open(q, 'rb').read() if os.path.exists(q) else b''; new = {x for x, y in zip(all, m) if y == 2}; print(f'{n}: {len(new)} places, {len(new - reached)} new' + ('' if r['ended'] and m else '   DID NOT END')); sys.stdout.flush(); reached |= new
    all = [x for y in p.values() for x in y]; reached &= set(all)
    never = [f for f, y in p.items() if min(y) not in reached]
    print(f'{len(p) - len(never)} of {len(p)} functions ran, {len(reached)} of {len(all)} places'); print('never:', ' '.join(never))
    for f, y in p.items():
        k = [x for x in y if x not in reached]
        if f not in never and k: print(f'   {f}: {len(k)} of {len(y)} not reached' + (': ' + ' '.join('%04x' % x for x in k) if v else ''))
    json.dump(dict(never=never, missing={f: ['%04x' % x for x in y if x not in reached] for f, y in p.items()}), open(ROOT + '/build/setup_cover.json', 'w'), indent=1)
if __name__ == '__main__': main(sys.argv[1:])
