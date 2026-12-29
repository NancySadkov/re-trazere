"""tabs.py exe codeEnd dsParaHex outSeeds tab:n ... ; merges table targets into the seed file"""
import sys, struct
f, ds, out = sys.argv[1], int(sys.argv[2], 16)*16, sys.argv[3]
d = open(f, 'rb').read(); m = d[struct.unpack_from('<H', d, 8)[0]*16:]
old = {l.split()[0]: l for l in open(out) if l.strip() and l[0] != '#'}
for t in sys.argv[4:]:
    if ':' in t:
        b, n = t.split(':')
        for i in range(int(n)):
            v = '%04x' % struct.unpack_from('<H', m, ds+int(b, 16)+2*i)[0]; old.setdefault(v, '%s tab_%s_%d\n' % (v, b, i))
    else: old.setdefault(t, t+'\n')
open(out, 'w').write('# entry points reached only indirectly (tables, vectors, pointer args)\n'+''.join(old[k] for k in sorted(old)))
