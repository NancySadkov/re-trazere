"""The syntax tree of a module as clang sees it for a machine with 16-bit int and 16-bit pointers (target msp430), with source positions."""
import json, os, subprocess, sys
ROOT = os.path.abspath(os.path.dirname(__file__) + '/../..').replace('\\', '/')
CLANG = os.environ.get('CLANG', os.path.expanduser('~/d/code/emsdk/upstream/bin/clang.exe'))
def parse(path, extra=()):
    r = subprocess.run([CLANG, '--target=msp430', '-w', '-Wno-error=int-conversion', '-Wno-error=incompatible-pointer-types', '-fsyntax-only', '-ferror-limit=50', '-Xclang', '-ast-dump=json', f'-I{ROOT}/src/common', f'-I{ROOT}/port/tools/bc16', *extra, path], capture_output=True)
    if r.returncode: sys.stderr.write(r.stderr.decode()[:3000]); raise SystemExit(f'{path}: errors')
    t = json.loads(r.stdout); fix(t); return t
def fix(t):
    """clang leaves out file and line where they are those of the location before: fill them in, in the order of the dump"""
    st = [None, None]
    def loc(l):
        if not l: return
        if 'spellingLoc' in l or 'expansionLoc' in l:
            loc(l.get('spellingLoc')); loc(l.get('expansionLoc')); return
        if 'offset' not in l: return
        if 'file' in l: st[0] = l['file'].replace('\\', '/')
        if 'line' in l: st[1] = l['line']
        l['file'], l['line'] = st
    def walk(n):
        loc(n.get('loc')); r = n.get('range')
        if r: loc(r.get('begin')); loc(r.get('end'))
        for c in n.get('inner', ()): walk(c)
    sys.setrecursionlimit(20000); walk(t)
def pos(n, e='begin'):
    """(file, line, offset, token length, in a macro)"""
    l = n['range'][e]; m = 'expansionLoc' in l
    if m: l = l['expansionLoc']
    return l.get('file'), l.get('line'), l.get('offset'), l.get('tokLen'), m
def functions(t, path):
    p = path.replace('\\', '/')
    for n in t['inner']:
        if n['kind'] == 'FunctionDecl' and any(c.get('kind') == 'CompoundStmt' for c in n.get('inner', ())) and (n['loc'].get('file') or n['loc'].get('expansionLoc', {}).get('file')) == p: yield n
def modules(prog):
    d = f'{ROOT}/src/{prog}'
    if prog in ('s00', 'r42'): return [f'{d}/{f}' for f in sorted(os.listdir(d)) if f.endswith('.c') and f != 'unused.c']
    return [f'{d}/{l.split()[0]}.c' for l in open(f'{d}/modules.txt') if l.strip() and l[0] != '#' and l.split()[1] in 'AB']
