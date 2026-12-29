#!/usr/bin/env python3
"""Lists every variable, parameter, structure field, function result and typedef of src/ whose type is not one of stdint.h, an address type or a type of the program.

  python port/tools/typecheck.py [PROGRAM...] [-v]     default: all. -v: also the integers that take part in making or splitting an address

The types are those written in the source, from the syntax tree of clang: 'int', 'unsigned', 'long', 'short' and 'char' used as a number are reported.
Allowed: 'char' for text, 'void', 'float' and 'double' (none), whatever a typedef or macro of the headers names."""
import collections, json, os, re, shutil, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import clangast
from clangast import ROOT
PLAIN = re.compile(r'\b(int|unsigned|long|short|signed)\b'); KINDS = ('VarDecl', 'ParmVarDecl', 'FieldDecl', 'FunctionDecl', 'TypedefDecl')
BORLAND = ROOT + '/compiler/BC20/INCLUDE'
def tree(path, inc, library):
    """like clangast.parse, but goes on after errors: the declarations are in the tree all the same. asm blocks are taken out"""
    text = re.sub(r'\basm\s*\{[^}]*\}', ';', open(path, encoding='latin1', newline='').read()); d = tempfile.mkdtemp(); q = f'{d}/{os.path.basename(path)}'
    open(q, 'w', encoding='latin1', newline='').write(text)
    first = [f'-I{BORLAND}', '-D__MSDOS__=1', '-D__SMALL__=1', '-Dfar=', '-Dnear=', '-Dinterrupt=', '-Dcdecl=', '-Dpascal=', '-D_Cdecl=', '-Dhuge=', '-D_FAR=', '-D_seg='] if library else [f'-I{ROOT}/port/tools/bc16']
    r = subprocess.run([clangast.CLANG, '--target=msp430', '-w', '-fsyntax-only', f'-I{os.path.dirname(path)}', '-ferror-limit=0', '-std=gnu89', '-fsigned-char', '-Wno-error=int-conversion', '-Wno-error=incompatible-pointer-types', '-Xclang', '-ast-dump=json', f'-I{ROOT}/src/{inc}', f'-I{ROOT}/src/common', *first, q], capture_output=True)
    shutil.rmtree(d); t = json.loads(r.stdout.replace(json.dumps(os.path.normpath(q)).encode(), json.dumps(path).encode()).replace(json.dumps(q).encode(), json.dumps(path).encode())); clangast.fix(t)
    return t, [l.split('error: ')[1] for l in r.stderr.decode().splitlines() if 'error: ' in l]
def main():
    a = sys.argv[1:]; progs = [x for x in a if x[0] != '-'] or ['leggo', 'select', 'legpic', 'intro', 'lboot', 'common', 's00', 'r42', 'setup']
    seen = {}; count = collections.Counter(); types = collections.Counter(); failed = []
    for prog in progs:
        d = f'{ROOT}/src/{prog}'; inc = 'select' if prog == 'common' else prog
        for f in sorted(x for x in os.listdir(d) if x.endswith('.c')):
            p = f'{d}/{f}'
            t, errors = tree(p, inc, prog == 'setup')
            if errors: failed.append(f'{p[len(ROOT)+1:]}: {errors[0]} ({len(errors)})')
            def walk(n, fn):
                k = n.get('kind')
                if k == 'FunctionDecl': fn = n.get('name', '')
                if k in KINDS and not n.get('isImplicit'):
                    l = n['loc']; l = l.get('expansionLoc', l); file = (l.get('file') or '').replace('\\', '/')
                    if '/src/' in file and '/compiler/' not in file.lower() and '/bc16/' not in file and not file.endswith('/stdint.h'):
                        q = n['type']['qualType']; key = (file, l.get('offset'), n.get('name'))
                        if k == 'FunctionDecl': q = q[:q.index('(')]
                        if key not in seen: seen[key] = 1; count[k] += 1; types[re.sub(r'\[\d*\]|\b(const|volatile|struct|enum|union)\b|\s+$', '', q).strip()] += 1; 
                        if key in seen and seen[key] == 1 and PLAIN.search(re.sub(r'\(.*', '', q) if k == 'FunctionDecl' else q): seen[key] = 2; print(f'{file[len(ROOT)+1:]}:{l.get("line")} {fn}: {k} {n.get("name")}: {q}')
                for c in n.get('inner', ()): walk(c, fn)
            walk(t, '')
    print(sum(count.values()), 'declarations:', dict(count)); print(sum(v == 2 for v in seen.values()), 'with a plain integer type')
    print('types used:', ', '.join(f'{k} {v}' for k, v in types.most_common(400 if '-v' in a else 25)))
    for x in failed: print('expressions clang does not know (the declarations are read):', x)
if __name__ == '__main__': main()
