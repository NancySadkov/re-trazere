"""Report what is still generic. usage: symcheck.py KEY [file.c]   (default out/KEY.c); -s = totals only, -l = also the lines with the numbers and offsets
Not counted: 0-9, moves by whole bytes (<< 0x18), and 10h, 80h, ffh, ffffh, 7fh, fh, f0h, which are masks of a byte, a sign or half a byte in most places; tools/small.py lists these."""
import re,sys
a=[x for x in sys.argv[1:] if x not in('-s','-l')]; brief='-s' in sys.argv; key=a[0]; f=a[1] if len(a)>1 else f'out/{key}.c'
s=open(f,encoding='utf-8',errors='replace').read(); sig=set()
import glob
for g in glob.glob(f'maps/sigs/{key}*.sig'):
    cur=None
    for l in open(g,encoding='utf-8'):
        t=l.rstrip('\n').split('\t')
        if t[0]=='F': cur=t[1].replace('1000:','')
        if t[0] in 'rp' and cur: sig.add(cur)
consts={l.split('\t')[1] for g in glob.glob('maps/types/*.types') for l in open(g,encoding='utf-8') if l[:2]=='c\t'}
tot=dict.fromkeys('nosig local param extraout in_ raw_global raw_offset number'.split(),0); n=0
for p in re.split(r'\n(?=/\* \S+ @[0-9a-f]+:[0-9a-f]+ \*/)',s):
    m=re.match(r'\s*/\* (\S+) @(?:1000:)?([0-9a-f:]+) \*/',p)
    if not m: continue
    n+=1; b=re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"])*"','',p,flags=re.S)
    b=re.sub(r'(?m)^  [\w ]+[ *]\w+ ?((?:\[\d+\])+);$','',b) # array declarations
    b=re.sub(r"(?<=[*+-] )'\\([nrt])'",lambda m:{'n':'0x0a','r':'0x0d','t':'0x09'}[m[1]],b); b=re.sub(r"'\\(x[0-9a-f]{2})'",r'0\1',b) # x * '\n' = x * 10
    b=re.sub(r'(<<|>>) (0x18|24)\b',r'\1 8',b) # moves by whole bytes
    r={'local':set(re.findall(r'\b(?:[a-z]{1,5}Var\d+|local_\w+|[a-z]*Stack_?[0-9a-f]+|apu?\w+Stack\w+)\b',b)),'param':set(re.findall(r'\bparam_\d+\b',b)),'extraout':set(re.findall(r'\bextraout_\w+',b)),
     'in_':set(re.findall(r'(?<![.>])\b(?:in|unaff)_\w+',b)),'raw_global':set(re.findall(r'\b(?:_?DAT_\w+|[a-z]*Ram[0-9a-f]+|UNK_\w+|PTR_\w+)\b',b))-consts,
     'raw_offset':set(re.findall(r'\*\)\(+\w+ \+ (?:0x)?[0-9a-f]+\)|\b\w+\[0x[0-9a-f]+\]|\*\)\(+\(?\w+\)?\w* \+ -?0x[0-9a-f]+\)',b)),
     'number':{x for x in re.findall(r"(?<![\w'.])(0x[0-9a-f]{2,}|\d{2,})\b",b) if int(x,0)>9 and x not in('0x10','0x80','0xff','0xffff','0x7f','0xf','0xf0','16')}}
    r['nosig']=set() if m.group(2) in sig else {'!'}
    for k,v in r.items(): tot[k]+=len(v)
    if not brief and any(r.values()): print(m.group(2),m.group(1),' '.join(f"{k}:{','.join(sorted(v)[:12])}" for k,v in r.items() if v))
    if '-l' in sys.argv:
        w=r['number']|r['raw_offset']|r['raw_global']
        for l in b.split('\n'):
            if any(re.search(r'(?<!\w)'+re.escape(x)+r'(?!\w)',l) for x in w): print('     ',l.strip())
print('TOTAL',key,n,'functions',tot,'FAILED %d'%len(re.findall(r'(?m)^// FAILED',s)) if '\n// FAILED' in s else '')
