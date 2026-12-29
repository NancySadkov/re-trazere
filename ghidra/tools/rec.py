"""Recursive-descent helper: rec.py exe codeEnd [seedfile] -> prints indirect sites, gaps. Module use too."""
import sys, struct, os, warnings
from capstone import *
from capstone.x86 import *
class Rec:
    def __init__(s, path, end, seg=0, raw=False):
        d = open(path, 'rb').read(); s.img = d if raw else d[struct.unpack_from('<H', d, 8)[0]*16:]
        s.end = end; s.c = Cs(CS_ARCH_X86, CS_MODE_16); s.c.detail = True
        s.ins = {}; s.own = bytearray(end); s.funcs = set(); s.ind = {}; s.bad = []; s.xr = {}
    def go(s, seeds):
        w = list(seeds); s.funcs |= set(seeds)
        while w:
            a = w.pop()
            while 0 <= a < s.end and a not in s.ins:
                x = next(s.c.disasm(s.img[a:a+15], a, 1), None)
                if x is None: s.bad.append(a); break
                if s.own[a]: s.bad.append(a); break
                s.ins[a] = x
                for k in range(a, min(s.end, a+x.size)): s.own[k] = 1
                n = a+x.size; m = x.mnemonic; op = x.operands[0] if x.operands else None
                if m in ('ret', 'retf', 'iret', 'iretd'): break
                if m.startswith('j') or m.startswith('loop') or m == 'call':
                    if op is not None and op.type == X86_OP_IMM:
                        t = op.imm & 0xffff; s.xr.setdefault(t, []).append(a)
                        if m == 'call': s.funcs.add(t)
                        w.append(t)
                    elif m in ('call', 'jmp'): s.ind[a] = x
                    if m == 'jmp': break
                elif m in ('lcall', 'ljmp'):
                    s.ind[a] = x
                    if m == 'ljmp': break
                a = n
    def gaps(s):
        r = []; g = None
        for i in range(s.end+1):
            if i < s.end and not s.own[i]:
                if g is None: g = i
            elif g is not None: r.append((g, i-1)); g = None
        return r
    def line(s, x): return '%04x %-14s %s %s' % (x.address, x.bytes.hex(), x.mnemonic, x.op_str)
    def before(s, a, n):
        ks = sorted(k for k in s.ins if a-40 <= k <= a)[-n:]
        return [s.line(s.ins[k]) for k in ks]
def loadseeds(f):
    return [int(l.split()[0], 16) for l in open(f) if l.strip() and not l.startswith('#')] if os.path.exists(f) else []
if __name__ == '__main__':
    r = Rec(sys.argv[1], int(sys.argv[2], 16), raw='raw' in sys.argv)
    r.go([0]+(loadseeds(sys.argv[3]) if len(sys.argv) > 3 else []))
    print('code', sum(r.own), 'of', r.end, 'funcs', len(r.funcs), 'bad', [hex(b) for b in r.bad])
    for a in sorted(r.ind): print('IND', ' | '.join(l.split(None, 2)[0]+' '+l.split(None, 2)[2] for l in r.before(a, 6)))
    print('GAPS', ' '.join('%04x-%04x' % g for g in r.gaps()))
