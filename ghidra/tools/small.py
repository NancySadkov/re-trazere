"""Lines of an exported C file with small numbers that symcheck.py does not count.   usage: small.py out/KEY.c [x]     (2-9; with x: 10h, 80h, ffh, ffffh, 7fh, fh, f0h)"""
import re,sys
s=open(sys.argv[1],encoding='utf-8').read(); big=len(sys.argv)>2
P=r"0x10|0x80|0xff|0xffff|0x7f|0xf|0xf0|16" if big else r"[2-9]"
n=0
for p in re.split(r'\n(?=/\* \S+ @[0-9a-f]+:[0-9a-f]+ \*/)',s):
    m=re.match(r'\s*/\* (\S+) @(?:1000:)?([0-9a-f:]+) \*/',p)
    if not m: continue
    b=re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"])*"','',p,flags=re.S); b=re.sub(r'(?m)^  [\w ]+[ *]\w+ ?((?:\[\w+\])+);$','',b)
    L=[]
    for l in b.split('\n'):
        t=re.sub(r"(>>|<<) (\w+)",r'\1',l); t=re.sub(r"(-1 <|\+ -1|- 1\b)",'',t)
        if re.search(r"(?<![\w'.])("+P+r")\b(?!')",t): L.append(l.strip()); n+=1
    if L: print(m[2],m[1]); print('\n'.join('   '+x for x in L))
print(n)
