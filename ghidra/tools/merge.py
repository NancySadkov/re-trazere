"""Check maps/agents/LEGGO_*.names for conflicts. Prints clashes; exit data used to write LEGGO_0 overrides."""
import glob,collections,re
at=collections.defaultdict(list); nm=collections.defaultdict(set); st=collections.defaultdict(list); bad=[]
for f in sorted(glob.glob('maps/agents/LEGGO_*.names')):
    p=f[-7]
    for i,l in enumerate(open(f,encoding='utf-8')):
        l=l.rstrip('\n')
        if not l or l[0]=='#': continue
        t=l.split('\t')
        if t[0] not in 'flds' or len(t)<3: bad.append((p,i,l[:80])); continue
        if t[0]=='s': st[t[2]].append((p,t[1],l.count('|'))); continue
        o=t[1].lower(); seg,off=(o.split(':') if ':' in o else ('34bf' if t[0]=='d' else '1000',o))
        k=int(seg,16)*16+int(off,16); at[k].append((p,t[0],t[2],t[3] if len(t)>3 else '',t[4][:70] if len(t)>4 else '')); nm[t[2]].add(k)
print('bad',bad[:5]); print('structs',dict(st))
c=[(k,v) for k,v in sorted(at.items()) if len(set(x[2] for x in v))>1]
print('addr clashes',len(c)); 
for k,v in c: print('%05x'%k,' || '.join('%s:%s[%s]'%(x[0],x[2],x[3]) for x in v))
d=[(n,['%x'%k for k in v]) for n,v in nm.items() if len(v)>1]; print('dup names',len(d),d)
