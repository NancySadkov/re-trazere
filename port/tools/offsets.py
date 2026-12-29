#!/usr/bin/env python3
"""Finds 16-bit integers that hold an address (an offset in a segment) but are not declared as Offset (src/common/address.h).

  python port/tools/offsets.py [PROGRAM...] [--fix] [-v]     default: all but setup. -v: why

Start: whatever is the offset of MK_FP / FARPTR, is cast to a pointer, comes from FP_OFF / DATA_OFFSET / OFFSET_IN, or is called ...offset.... From there
along assignments, arguments, results and 'address + number' to all other variables, arguments, fields and results. NOT lists what only looks like one."""
import collections, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import typecheck
from clangast import ROOT
NOT = {l.split('#')[0].strip() for l in open(os.path.dirname(os.path.abspath(__file__)) + '/offsets.txt', encoding='utf-8')} if os.path.exists(os.path.dirname(os.path.abspath(__file__)) + '/offsets.txt') else set()
INT = re.compile(r'^(?:const |volatile |register )*(u?int16_t|Offset)((?: \*)?)((?:\[\d*\])*)$')
def strip(n):
    while n.get('kind') in ('ImplicitCastExpr', 'ParenExpr', 'ConstantExpr') or n.get('kind') == 'CStyleCastExpr' and not pointer(n) and not pointer(n['inner'][0]): n = n['inner'][0]
    return n
def qt(n): return n.get('type', {}).get('desugaredQualType', n.get('type', {}).get('qualType', ''))
def constant(n): return n.get('kind') not in ('DeclRefExpr', 'MemberExpr', 'CallExpr', 'ArraySubscriptExpr') and all(constant(c) for c in n.get('inner', ())) or n.get('kind') == 'DeclRefExpr' and n['referencedDecl']['kind'] == 'EnumConstantDecl'
def pointer(n): return '*' in qt(n) or '[' in qt(n)
class Unit:
    def __init__(s, prog, tree, g): s.prog, s.g, s.id = prog, g, {}; s.fn = None; s.scan(tree, None, None); s.walk(tree)
    def decl(s, n, key):
        s.id[n['id']] = key; m = INT.match(n['type']['qualType'].split('(')[0].strip() if n['kind'] == 'FunctionDecl' else n['type']['qualType'])
        l = n['loc']; l = l.get('expansionLoc', l); f = (l.get('file') or '')
        if not m or '/src/' not in f or f.endswith(('stdint.h', '/address.h')): return
        s.g.where[key].add((f, l['offset'], n.get('name'), n['kind'])); s.g.type[key].add(m[1])
        if re.search(r'(^|_)offsets?(_|$)', n.get('name') or '') and n['kind'] != 'FunctionDecl': s.g.seed(key, 'name')
    def scan(s, n, fn, rec):
        k = n.get('kind')
        if k == 'FunctionDecl':
            static = n.get('storageClass') == 'static'; f = (n['loc'].get('file') or n['loc'].get('expansionLoc', {}).get('file') or '')
            fn = (s.prog, n['name']); s.decl(n, fn + ('result',))
            for i, p in enumerate(c for c in n.get('inner', ()) if c['kind'] == 'ParmVarDecl'): s.decl(p, fn + (i,))
        elif k == 'RecordDecl': rec = n.get('name') or n['id']; s.last = n['id'], rec
        elif k == 'TypedefDecl': pass
        elif k == 'FieldDecl':
            l = n['loc']; l = l.get('expansionLoc', l); s.decl(n, (os.path.basename(os.path.dirname(l.get('file') or '')), 'field', l.get('file'), l.get('offset')))
        elif k == 'VarDecl':
            l = n['loc']; l = l.get('expansionLoc', l)
            s.decl(n, (s.prog, 'local', l.get('file'), l.get('offset')) if fn else (s.prog, 'global', n['name']))
        for c in n.get('inner', ()): s.scan(c, fn, rec)
    def base(s, n):
        """the declarations that hold the address in the expression"""
        n = strip(n); k = n.get('kind')
        if k == 'DeclRefExpr': return [s.id[n['referencedDecl']['id']]] if n['referencedDecl']['id'] in s.id and not pointer(n) else []
        if k == 'MemberExpr': return [s.id[n['referencedMemberDecl']]] if n.get('referencedMemberDecl') in s.id and not pointer(n) else []
        if k == 'ArraySubscriptExpr': return s.array(n['inner'][0])
        if k == 'UnaryOperator' and n['opcode'] == '*': return s.array(n['inner'][0])
        if k == 'UnaryOperator' and n['opcode'] in ('++', '--'): return s.base(n['inner'][0])
        if k == 'BinaryOperator' and n['opcode'] in ('+', '-'):
            a, b = (s.base(c) for c in n['inner'])
            if n['opcode'] == '-': return a
            if a and b: s.g.both.add((tuple(a), tuple(b))); return []
            other = n['inner'][0 if b else 1]
            return a or b if constant(other) else []
        if k == 'BinaryOperator' and n['opcode'] in ('=', ','): return s.base(n['inner'][-1])
        if k == 'CompoundAssignOperator': return s.base(n['inner'][0])
        if k == 'ConditionalOperator': return s.base(n['inner'][1]) + s.base(n['inner'][2])
        if k == 'CallExpr':
            f = strip(n['inner'][0]); r = f.get('referencedDecl', {}); return [s.id[r['id']]] if r.get('id') in s.id else []
        return []
    def array(s, n):
        n = strip(n); k = n.get('kind')
        if k == 'BinaryOperator' and n['opcode'] in ('+', '-'): return s.array(n['inner'][0])
        if k == 'UnaryOperator' and n['opcode'] in ('++', '--'): return s.array(n['inner'][0])
        if k == 'UnaryOperator' and n['opcode'] == '&': return s.base(n['inner'][0])
        if k == 'ArraySubscriptExpr': return s.array(n['inner'][0])
        i = n.get('referencedDecl', {}).get('id') if k == 'DeclRefExpr' else n.get('referencedMemberDecl') if k == 'MemberExpr' else None
        return [s.id[i]] if i in s.id else []
    def offset(s, n):
        """is the value of the expression an address made from a pointer?"""
        n = strip(n); k = n.get('kind')
        if k == 'CStyleCastExpr' and not pointer(n) and pointer(n['inner'][0]): return True
        if k == 'UnaryOperator' and n['opcode'] == '*':
            c = strip(n['inner'][0]); return c.get('kind') == 'CallExpr' and strip(c['inner'][0]).get('referencedDecl', {}).get('name') == 'fp_off'
        if k == 'BinaryOperator' and n['opcode'] in ('+', '-'): return s.offset(n['inner'][0]) and not (n['opcode'] == '-' and s.offset(n['inner'][1]))
        if k == 'ConditionalOperator': return s.offset(n['inner'][1]) or s.offset(n['inner'][2])
        return False
    def flow(s, keys, value, elem=False):
        if pointer(value) and not elem:
            v = s.array(value)
        else:
            if s.offset(value):
                for k in keys: s.g.seed(k, 'made from a pointer')
            v = s.base(value)
        for a in keys:
            for b in v: s.g.edge[a].add(b); s.g.edge[b].add(a)
    def walk(s, n):
        k = n.get('kind'); inner = n.get('inner', ())
        if k == 'FunctionDecl': s.fn = n['id']
        if k == 'CallExpr' and inner:
            f = strip(inner[0]).get('referencedDecl', {}); name = f.get('name')
            if name == 'MK_FP':
                for b in s.base(inner[2]): s.g.seed(b, 'MK_FP')
            elif f.get('id') in s.id or name:
                for i, a in enumerate(inner[1:]):
                    s.flow([(s.prog, name, i)], a)
        if k == 'CStyleCastExpr' and pointer(n) and not pointer(inner[0]):
            for b in s.base(inner[0]): s.g.seed(b, 'cast to a pointer')
        if k == 'VarDecl' and inner and n['id'] in s.id and inner[-1].get('kind', '').endswith(('Expr', 'Operator', 'Literal')): s.flow([s.id[n['id']]], inner[-1])
        if k == 'BinaryOperator' and n['opcode'] == '=': s.flow(s.base(inner[0]) if not pointer(inner[0]) else s.array(inner[0]), inner[1])
        if k == 'ReturnStmt' and inner and s.fn in s.id: s.flow([s.id[s.fn]], inner[0])
        for c in inner: s.walk(c)
class Graph:
    def __init__(s): s.edge = collections.defaultdict(set); s.where = collections.defaultdict(set); s.type = collections.defaultdict(set); s.why = {}; s.both = set()
    def seed(s, k, why): s.why.setdefault(k, why)
    def name(s, k):
        w = s.where.get(k); n = next(iter(w))[2] if w else '?'
        f = sorted(w)[0][0].split('/src/')[1] if w else ''
        return f'{k[0]}:{k[1]}()' if k[-1] == 'result' else f'{k[0]}:{k[1]}.{n}' if isinstance(k[-1], int) and k[1] not in ('field', 'local') else f'{f}:{n}'
def main():
    a = sys.argv[1:]; g = Graph(); unread = {}
    for prog in [x for x in a if x[0] != '-'] or ['leggo', 'select', 'legpic', 'intro', 'lboot', 's00', 'r42']:
        d = f'{ROOT}/src/{prog}'; files = [f'{d}/{f}' for f in sorted(os.listdir(d)) if f.endswith('.c')]
        if prog in ('leggo', 'select', 'legpic', 'intro', 'lboot'): files += [f'{ROOT}/src/common/{f}' for f in sorted(os.listdir(f'{ROOT}/src/common')) if f.endswith('.c')]
        for p in files:
            t, e = typecheck.tree(p, prog, False)
            unread.setdefault(p, []).append(e[:2])
            Unit(prog, t, g)
    for p, e in unread.items():
        if all(e): print('not read without errors:', p, e[0])
    # signed ones are distances and counters that go below 0
    bad = {k for k in g.where if g.name(k) in NOT or 'int16_t' in g.type[k]}
    todo = [k for k in g.why if k in g.where and k not in bad]; done = set(todo)
    while todo:
        k = todo.pop()
        for b in g.edge[k]:
            if b not in done and b not in bad and b in g.where: done.add(b); g.why.setdefault(b, 'from ' + g.name(k)); todo.append(b)
    out = [k for k in done if k in g.where and g.type[k] != {'Offset'}]; edits = collections.defaultdict(dict)
    for k in sorted(out, key=g.name):
        print(f'{g.name(k):60} {"/".join(sorted(g.type[k])):16} {g.why[k] if "-v" in a else ""}')
        for f, o, n, kind in g.where[k]: edits[f][o] = n
    print(len(out), 'integers that hold an address are not declared as Offset;', sum(g.type[k] == {'Offset'} for k in g.where), 'are')
    if '--fix' in a:
        for f, e in edits.items(): fix(f, e)
def fix(f, e):
    s = open(f, 'rb').read().decode('latin1')
    for o in sorted(e, reverse=True):
        assert s[o:].startswith(e[o] or ''), (f, o, e[o])
        i = o; depth = 0
        while i and not (depth == 0 and s[i-1] in ';{}(' ) and not (depth == 0 and s[i-1] == ',' and re.match(r'\s*(?:(?:register|static|extern|const|volatile|near|far)\s+)*(u?int16_t|Offset)\b', s[i:o])): i -= 1
        # i: start of the declaration (after ; { } ( or the comma of an argument)
        head = s[i:o]; m = re.search(r'\b(u?int16_t|Offset)\b', head)
        if not m: print('by hand:', f, s[:o].count('\n') + 1, e[o]); continue
        if m[1] == 'Offset': continue
        rest = head[m.end():]; tail = s[o:]
        j = o; depth = 0
        function = re.match(r'\w+\s*\(', s[o:])
        while not function and not (depth == 0 and s[j] in ';,)'): depth += s[j] in '([{'; depth -= s[j] in ')]}'; j += 1
        arg = i and s[i-1] in '(,' 
        if not arg and not function and (',' in re.sub(r'\([^)]*\)|\{[^}]*\}', '', rest) or s[j] == ',' ): print('by hand:', f, s[:o].count('\n') + 1, e[o]); continue
        s = s[:i+m.start()] + 'Offset' + s[i+m.end():]
    open(f, 'wb').write(s.encode('latin1'))
if __name__ == '__main__': main()
