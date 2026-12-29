"""Every indirect jump must be a recovered switch; report decompiler warnings that hide code."""
import re,glob,os,collections
for f in sorted(f for f in glob.glob('out/*.c') if not f.endswith('.seg.c')):      # KEY.seg.c is the same C as KEY.c, without an .asm
    p=os.path.basename(f)[:-2]; asm=open(f'out/{p}.asm').read(); c=open(f).read()
    cf=dict(re.findall(r'(?ms)^/\* (\S+) @\S+ \*/(.*?)(?=^/\* \S+ @|\Z)',c)); bad=[]; ok=0
    for b in re.split(r'(?m)^; ==== ',asm)[1:]:
        nm=b.split()[0]
        for m in re.finditer(r'(?m)^  (\w{4}) JMP (word ptr .*|[ABCDS][XI](=>.*)?)$',b):
            if 'switch(' in cf.get(nm,''): ok+=1
            else: bad.append(m.group(1)+' '+nm)
    w=collections.Counter(k for k in ('Removing unreachable','Bad instruction','Could not recover','indirect jump as call','Do nothing block','overlaps instruction','offcut') for _ in range(c.count(k)))
    print(p,'switches ok',ok,'NOT:',bad,dict(w))
