#!/usr/bin/env python3
"""Builds SETUP.EXE for build.py: small model, linked with Borland's C0S.OBJ and CS.LIB, no fixed addresses.

  python scripts/build.py setup            changed modules, then link -> build/setup/SETUP.EXE + SETUP.MAP, then compare the code
  python scripts/build.py setup -c mod...  compile only these and show their messages
  -o DIR    other output directory
  --full    with FULL_INSTALL: the installation as before the binary patches of the original (default directory build/setup_full)"""
import sys, os, re, glob, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dos import run, ROOT
SRC = ROOT + '/src/setup'
FLAGS = '-c -ms -G -O -Z -y -w -I. -ID:\\INCLUDE'                     # -y is needed for the original's code: without line numbers the compiler joins equal ends of branches

def modules(): return [l.split()[0] for l in open(SRC + '/modules.txt') if l.strip() and l[0] != '#']

def stage(out):
    os.makedirs(out, exist_ok=True)
    for f in glob.glob(SRC + '/*.*') + [ROOT + '/src/common/stdint.h']:
        d = open(f, 'rb').read().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'); t = out + '/' + os.path.basename(f)
        if not os.path.exists(t) or open(t, 'rb').read() != d: open(t, 'wb').write(d)

def compile(out, only=(), full=False):
    flags = FLAGS + (' -DFULL_INSTALL=1' if full else ''); heads = b''.join(open(f, 'rb').read() for f in sorted(glob.glob(SRC + '/*.h')) + [ROOT + '/src/common/stdint.h']); todo = []; bad = []
    for m in modules():
        asm = os.path.exists(f'{SRC}/{m}.asm'); k = hashlib.md5(flags.encode() + (b'' if asm else heads) + open(f'{SRC}/{m}.{"asm" if asm else "c"}', 'rb').read()).hexdigest(); st = f'{out}/{m}.md5'
        if m in only or not only and not (os.path.exists(st) and open(st).read() == k and os.path.exists(f'{out}/{m}.obj')): todo.append((m, asm, k, st))
    for m, asm, k, st in todo:
        for e in ('obj', 'log', 'md5'):
            if os.path.exists(f'{out}/{m}.{e}'): os.remove(f'{out}/{m}.{e}')
    if todo: run(out, [(f'tasm /mx {m}.asm' if asm else f'bcc {flags} {m}.c') + f' > {m}.log' for m, asm, k, st in todo], 600, 'CMP')
    for m, asm, k, st in todo:
        log = open(f'{out}/{m}.log', encoding='latin1').read() if os.path.exists(f'{out}/{m}.log') else 'Fatal: no log'
        msgs = [l.strip() for l in log.split('\n') if re.search(r'\*?Error|Warning|Fatal', l) and not re.search(r'(messages|Error).*None', l)]
        if msgs: print('\n'.join(f'{m}: {x}' for x in msgs[:40]))
        if os.path.exists(f'{out}/{m}.obj') and not any(re.search('Error|Fatal', x) for x in msgs): open(st, 'w').write(k)
        else: bad.append(m)
    return bad

def link(out):
    objs = modules()
    with open(out + '/SETUP.RSP', 'w', newline='\r\n') as f:
        f.write('D:\\LIB\\C0S.OBJ +\n' + ' +\n'.join('+'.join(objs[i:i+7]) for i in range(0, len(objs), 7)) + '\nSETUP.EXE\nSETUP.MAP\nD:\\LIB\\CS.LIB\n')
    for e in ('EXE', 'MAP'):
        if os.path.exists(f'{out}/SETUP.{e}'): os.remove(f'{out}/SETUP.{e}')
    run(out, ['tlink /s /c @SETUP.RSP > link.log'], 200, 'LNK')
    log = open(out + '/link.log', encoding='latin1').read() if os.path.exists(out + '/link.log') else 'no log'
    if re.search('Error|Undefined|Fixup|Warning|no log', log): print(log)
    return os.path.exists(out + '/SETUP.EXE') and not re.search('Error|Undefined|Fixup', log)

def main(a):
    full = '--full' in a; out = os.path.join(ROOT, a[a.index('-o')+1]) if '-o' in a else ROOT + '/build/setup' + ('_full' if full else ''); stage(out)
    if '-c' in a: return 1 if compile(out, [x for x in a[a.index('-c')+1:] if x[0] != '-'], full) else 0
    bad = compile(out, (), full)
    if bad: print('not compiled:', bad); return 1
    if not link(out): return 1
    import setup_code
    print(f'SETUP: {os.path.getsize(out + "/SETUP.EXE")} bytes'); setup_code.check_linked(out, setup_code.compare(out, full=full))
    return 0
