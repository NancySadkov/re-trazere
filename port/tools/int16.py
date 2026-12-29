#!/usr/bin/env python3
"""Finds the places where a computation gives another result with an int of 32 bits than with the 16 bits of Borland C.

  python port/tools/int16.py [PROGRAM...] [--fix] [--module NAME]      PROGRAM: leggo select legpic intro lboot common s00 r42; default all

Every expression of 16 bits gets the range that its value can have in 32 bits. Sums, products and bit operations may leave the 16 bits: a cast
or an assignment cuts them again. It matters where the value is compared, tested, divided, shifted to the right or made longer: there an
expression that can lie outside its 16-bit type needs a cast. --fix writes the casts into the sources; on DOS they change nothing.
Subscripts are not looked at: the address of a[x - 1] is right without a cast, also for x = 0."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import clangast
from clangast import ROOT
INF = 1 << 40
RANGE = {'unsigned char': (0, 255), 'signed char': (-128, 127), 'char': (-128, 127), '_Bool': (0, 1), 'int': (-32768, 32767), 'unsigned int': (0, 65535), 'short': (-32768, 32767), 'unsigned short': (0, 65535)}
NAME = {'int': 'int16_t', 'unsigned int': 'uint16_t', 'short': 'int16_t', 'unsigned short': 'uint16_t'}
LONG = {'long', 'unsigned long'}
def ty(n):
    t = n.get('type', {}); q = t.get('desugaredQualType', t.get('qualType', '')); q = re.sub(r'\b(const|volatile|register)\b', '', q).strip()
    return 'int' if q.startswith('enum ') else q
def show(iv): return '..'.join(str(x) if abs(x) < INF else ('-' if x < 0 else '') + 'inf' for x in iv)
class Module:
    def __init__(s, path, prog):
        s.path = path; s.src = open(path, encoding='utf-8', newline='').read(); s.found = []; s.fn = ''; s.functions = 0
        t = clangast.parse(path, ['-fsigned-char', f'-I{ROOT}/src/{prog}'])
        for f in clangast.functions(t, path): s.fn = f['name']; s.functions += 1; s.stmt(f)
    # a place where the exact value counts
    def need(s, n, why):
        iv = s.val(n); t = ty(n); r = RANGE.get(t)
        if t in NAME and (iv[0] < r[0] or iv[1] > r[1]): s.found.append((n, t, iv, why, s.fn)); return r
        return iv
    def test(s, n): return s.need(n, 'tested')
    def stmt(s, n):
        k = n.get('kind', ''); c = [x for x in n.get('inner', ()) if x]
        if k in ('IfStmt', 'WhileStmt'): s.test(c[0]); [s.stmt(x) for x in c[1:]]
        elif k == 'DoStmt': s.stmt(c[0]); s.test(c[1])
        elif k == 'ForStmt':
            i, _, cond, inc, body = n['inner']; [s.stmt(x) for x in (i, inc, body) if x.get('kind')]
            if cond.get('kind'): s.test(cond)
        elif k == 'SwitchStmt': s.need(c[0], 'switch'); s.stmt(c[1])
        elif k == 'CaseStmt': [s.stmt(x) for x in c[1:]]
        elif k.endswith('Expr') or k.endswith('Operator') or k.endswith('Literal'): s.val(n)
        else: [s.stmt(x) for x in c]
    def val(s, n):
        if '_iv' not in n: n['_iv'] = s.val1(n)
        return n['_iv']
    def val1(s, n):
        k = n['kind']; c = [x for x in n.get('inner', ()) if x and x.get('kind')]; t = ty(n); full = RANGE.get(t, (-INF, INF))
        if k == 'IntegerLiteral': return (int(n['value']),)*2
        if k == 'CharacterLiteral': return (n['value'],)*2
        if k in ('ParenExpr', 'ConstantExpr'): return s.val(c[0])
        if k == 'UnaryExprOrTypeTraitExpr': return (0, 65535)
        if k == 'DeclRefExpr' and n.get('referencedDecl', {}).get('kind') == 'EnumConstantDecl': return (0, 32767)
        if k in ('ImplicitCastExpr', 'CStyleCastExpr'):
            ck = n['castKind']; ft = ty(c[0])
            if ck in ('LValueToRValue', 'NoOp'): iv = s.val(c[0]); return iv if ck == 'NoOp' and (k == 'ImplicitCastExpr' or full[0] <= iv[0] and iv[1] <= full[1]) else full
            if ck == 'IntegralCast':
                if t in LONG and ft in NAME: iv = s.need(c[0], 'made longer'); return iv if t == 'long' or iv[0] >= 0 else full
                iv = s.val(c[0])
                if t in LONG: return iv if ft not in LONG else full
                if k == 'CStyleCastExpr' or t not in NAME or ft in LONG or n.get('_assign'): return iv if full[0] <= iv[0] and iv[1] <= full[1] else full
                return iv                               # the compiler for 32 bits does not have this step
            if ck == 'IntegralToBoolean': return s.test(c[0]) and (0, 1)
            if ck == 'IntegralToPointer': s.need(c[0], 'address'); return full
            s.val(c[0]); return full
        if k == 'UnaryOperator':
            o = n['opcode']; iv = s.val(c[0])
            if o == '!': s.test(c[0]); return (0, 1)
            if t not in NAME: return full
            if o == '-': return (-iv[1], -iv[0])
            if o == '~': return (~iv[1], ~iv[0])
            if o == '+': return iv
            return full
        if k == 'BinaryOperator':
            o = n['opcode']; a, b = c
            if o == ',': s.val(a); return s.val(b)
            if o == '=': s.val(a); s.assign(b); return full
            if o in ('&&', '||'): s.test(a); s.test(b); return (0, 1)
            if o in ('<', '>', '<=', '>=', '==', '!='): s.need(a, f'left of {o}'); s.need(b, f'right of {o}'); return (0, 1)
            if t not in NAME:
                s.val(a); s.val(b); return full
            if o in ('/', '%', '>>'):
                x = s.need(a, f'left of {o}'); y = s.need(b, f'right of {o}')
                if o == '>>': return (x[0] >> max(0, min(y[0], 16)), x[1] >> max(0, min(y[0], 16))) if x[0] >= 0 else (min(x[0] >> max(0, min(y[0], 16)), 0), max(x[1] >> max(0, min(y[0], 16)), 0))
                m = max(abs(x[0]), abs(x[1]))
                if o == '/' : d = max(1, min(abs(y[0]), abs(y[1]))) if y[0]*y[1] > 0 else 1; return (0 if x[0] >= 0 and y[0] >= 0 else -(m//d), m//d)
                d = max(abs(y[0]), abs(y[1]), 1) - 1; m = min(m, d); return (0 if x[0] >= 0 else -m, m)
            x, y = s.val(a), s.val(b)
            if ty(a) not in RANGE: return full                  # difference of two addresses
            if o == '+': return x[0]+y[0], x[1]+y[1]
            if o == '-': return x[0]-y[1], x[1]-y[0]
            if o == '*': p = [i*j for i in x for j in y]; return min(p), max(p)
            if o == '<<': m = 1 << max(0, min(y[1], 16)); return min(x[0]*m, x[0]), max(x[1]*m, x[1])
            top = lambda v: (1 << v.bit_length()) - 1
            if o == '&':
                q = [v for v in (x, y) if v[0] >= 0]
                if q: return 0, min(v[1] for v in q)
                return -top(max(abs(x[0]), abs(y[0]))) - 1, max(x[1], y[1])
            if x[0] >= 0 and y[0] >= 0: return (max(x[0], y[0]) if o == '|' else 0), top(max(x[1], y[1]))
            m = top(max(abs(v) - (v < 0) for v in x+y)); return -m-1, m
        if k == 'CompoundAssignOperator':
            o = n['opcode'][:-1]; s.val(c[0])
            if o in ('/', '%', '>>') or ty(c[0]) in LONG:
                s.need(c[1], f'right of {o}=')
                if ty(c[0]) == 'int' and n.get('computeResultType', {}).get('qualType') == 'unsigned int': s.found.append((n, 'unsigned int', (-32768, 65535), 'signed variable, unsigned operation', s.fn))
            else: s.val(c[1])
            return full
        if k == 'ConditionalOperator':
            s.test(c[0]); x, y = s.val(c[1]), s.val(c[2]); return min(x[0], y[0]), max(x[1], y[1])
        if k == 'CallExpr': s.val(c[0]); [s.assign(x) for x in c[1:]]; return full
        for x in c: (s.val if x['kind'].endswith(('Expr', 'Operator', 'Literal')) else s.stmt)(x)
        return full
    def assign(s, n):
        """right side of an assignment, argument: the value is cut to the type in both compilers"""
        if n['kind'] == 'ImplicitCastExpr': n['_assign'] = True
        return s.val(n)
    def place(s, n):
        """begin and end in the text, or None inside a macro"""
        b, e = clangast.pos(n), clangast.pos(n, 'end')
        if b[4] or e[4] or b[0] != s.path.replace('\\', '/'): return None
        return b[2], e[2] + e[3]
    def fix(s):
        raw = s.src.encode('utf-8'); ed = []; left = []
        for n, t, iv, why, fn in s.found:
            while n['kind'] == 'ImplicitCastExpr': n = n['inner'][0]
            p = s.place(n)
            (ed if p else left).append((p, t, n, iv, why, fn))
        ins = {}
        for p, t, n, iv, why, fn in ed: ins.setdefault(p, t)
        out = raw; marks = []
        for (a, b), t in ins.items():
            simple = re.fullmatch(rb'[\w.\->\[\]]+|\(.*\)', raw[a:b]) and raw[a:b].count(b'(') == raw[a:b].count(b')')
            marks += [(a, 1, b-a, f'({NAME[t]})' + ('' if simple else '(')), (b, 0, b-a, '' if simple else ')')]
        for at, _, _, x in sorted(marks, key=lambda m: (-m[0], m[1], m[2])) : out = out[:at] + x.encode() + out[at:]
        open(s.path, 'wb').write(out); return len(ins), left
if __name__ == '__main__':
    a = sys.argv[1:]; fix = '--fix' in a; only = a[a.index('--module')+1] if '--module' in a else None; progs = [x for x in a if x in ('leggo', 'select', 'legpic', 'intro', 'lboot', 'common', 's00', 'r42')] or ['leggo', 'select', 'legpic', 'intro', 'lboot', 'common', 's00', 'r42']
    total = count = 0
    for prog in progs:
        paths = [f'{ROOT}/src/common/{m}.c' for m in ('dos', 'pac', 'picture', 'vga')] if prog == 'common' else [p for p in clangast.modules(prog) if os.path.exists(p)]
        for p in paths:
            if only and os.path.basename(p) != only + '.c': continue
            m = Module(p, 'select' if prog == 'common' else prog); total += len(m.found); count += m.functions
            for n, t, iv, why, fn in m.found:
                q = m.place(n); b = clangast.pos(n); print(f"{prog}/{os.path.basename(p)}:{b[1]} {fn}: {why}, {NAME[t]} {show(iv)}: " + (' '.join(m.src.encode()[q[0]:q[1]].decode().split())[:100] if q else 'MACRO ' + m.src.split('\n')[b[1]-1].strip()[:110]))
            if fix: print(m.fix()[0], 'casts in', p)
    print(total, 'places in', count, 'functions')
