"""Second pass over the exported C (after scripts/Dump.java): names for the numbers Ghidra cannot show as constants.
usage: constnames.py <outDir> KEY [-n]      rewrites <outDir>/KEY.c and KEY.seg.c      (-n: check only, write nothing)
1. Shared tails: a function that jumps or falls into another function shows the same lines without the constants (Ghidra keeps them per function).
   They are copied from the owner when the line is the same and every number equals the constant.
2. maps/KEY.expr, one replacement per line (tab):  address[,address...] or *  <TAB>  old text  <TAB>  new text
   Every occurrence in these functions is replaced. Both texts are evaluated with the constants, structs and variables of maps/ and must be equal
   for random values of the locals; "ERR" lines tell what does not match. "~old text" = not checked (say why in a # line)."""
import re,sys,glob,random,os,subprocess
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from cexpr import Header,equal
out,key=sys.argv[1:3]; write='-n' not in sys.argv
NUM=r"(?<![\w'.])(?:0x[0-9a-f]+|\d+)\b"; H=Header(key); C=H.const; err=0
def bad(*a):
    global err; err+=1; print('ERR expr',key,*a)
def funcs(s):
    """text before the first function, [address, text]..."""
    p=re.split(r'(?=^/\* \S+ @[0-9a-f]+:[0-9a-f]+ \*/$)',s,flags=re.M)
    return p[0],[[re.match(r'/\* \S+ @([0-9a-f:]+)',x).group(1).replace('1000:',''),x] for x in p[1:]]
# ---- which functions run into which others (from the assembly)
owner={}; body={}
for m in re.finditer(r'^; ==== (\S+) @([0-9a-f:]+)(.*?)(?=^; ====|\Z)',open(f'{out}/{key}.asm',encoding='utf-8').read(),re.S|re.M):
    a=m.group(2).replace('1000:',''); body[a]=[l for l in m.group(3).split('\n')[1:] if l and l[0]!=';']; owner[m.group(1)]=a
    for l in body[a]:
        if l[0]!=' ': owner[l.rstrip(':')]=a
order=list(body); runs={}
for i,a in enumerate(order):
    t={owner[x] for x in re.findall(r'^  \w+ J\w+ (?:short )?(\w+)$','\n'.join(body[a]),re.M) if x in owner}
    if body[a] and not re.match(r'  \w+ (RET|JMP|IRET)',body[a][-1]) and i+1<len(order): t.add(order[i+1])
    runs[a]=t-{a}
def reach(a):
    s=set(); todo=[a]
    while todo:
        for x in runs.get(todo.pop(),()):
            if x not in s: s.add(x); todo.append(x)
    return s-{a}
TOK=re.compile(r"\s+|\w+|'(?:\\.|[^'])*'|\"(?:\\.|[^\"])*\"|.",re.S)
isnum=lambda t:re.fullmatch(NUM,t)
def val(t): return int(t,0) if isnum(t) else C.get(t)
def norm(l):
    """tokens of a line and its pattern with all numbers and constants blanked; pointer casts are ignored"""
    t=[x for x in TOK.findall(l) if not x.isspace()]
    return t,' '.join('#' if isnum(x) or x in C else x for x in t)
def lines(f):
    """code lines of a function: number, text, tokens, (pattern, values)"""
    com=False
    for i,l in enumerate(f.split('\n')):
        com=com or '/*' in l
        if com: com='*/' not in l; continue
        t,p=norm(l)
        if '#' in p: yield i,l,t,(p,tuple(val(x) for x in t if x in C or isnum(x)))
def tails(fs):
    txt=dict(map(tuple,fs)); n=0; memo={a:list(lines(x)) for a,x in fs}
    for f in fs:
        own=[]
        for a in reach(f[0]):
            d={}
            for i,l,t,k in memo.get(a,()): d.setdefault(k,[]).append(t)
            own.append(d)
        if not own: continue
        ls=f[1].split('\n'); seen={}; mine={}
        for i,l,t,k in memo[f[0]]: mine[k]=mine.get(k,0)+1
        for i,l,t,k in memo[f[0]]:
            j=seen[k]=seen.get(k,-1)+1; js=[q for q,x in enumerate(t) if isnum(x)]
            if not js: continue
            c=set()
            for d in own:
                g=d.get(k)
                if not g: continue
                if len({tuple(u[q] for q in js) for u in g})==1: c.add(tuple(g[0][q] for q in js))
                elif len(g)==mine[k]: c.add(tuple(g[j][q] for q in js)) # same number of such lines: same order
                else: c|={None}
            c={x for x in c if x is None or any(y in C for y in x)}
            if len(c)!=1 or None in c: continue
            new=iter(next(iter(c))); ls[i]=re.sub(NUM,lambda m:next(new),l); n+=1
        f[1]='\n'.join(ls)
    return n
def pattern(old):
    """old text as a regular expression: any white space, access marks of KEY.seg.c allowed"""
    r=''
    for t in TOK.findall(old): r+=r'\s*' if t.isspace() else re.escape(t)+(r'(?:@[\w?]+@)?' if t in '*[.' or t=='>' else '')
    return (r'(?<![\w.])' if re.match(r'\w',old) else '')+r+(r'(?!\w)' if re.search(r'\w$',old) else '')
def marked(m,new):
    """keeps an access mark: it goes to the first access of the new text (the outermost one)"""
    k=re.findall(r'@[\w?]+@',m.group()); 
    if not k: return new
    p=re.match(r'\*(?=\()',new) or re.search(r'->(?!.*->)|\.(?!.*\.)|\[(?!.*\[)',new) or re.match('',new)
    return new[:p.end()]+k[-1]+new[p.end():]
table=[]; fn=f'maps/{key}.expr'
if os.path.exists(fn):
    for n,l in enumerate(open(fn,encoding='utf-8'),1):
        l=l.rstrip('\r\n'); t=l.split('\t')
        if not l.strip() or l[0]=='#': continue
        if len(t)<3: bad('line',n,'needs three fields'); continue
        table.append((n,t[0].split(','),t[1].lstrip('~'),t[2],t[1][0]!='~'))
for f in (f'{out}/{key}.c',f'{out}/{key}.seg.c'):
    if not os.path.exists(f): continue
    main=not f.endswith('.seg.c'); pre,fs=funcs(open(f,encoding='utf-8',newline='').read().replace('\r','')); nt=tails(fs); at=dict((x[0],x) for x in fs); nr=0; done=set()
    for n,ads,old,new,chk in table:
        p=re.compile(pattern(old)); hit=0
        for x in (fs if ads==['*'] else [at[a] for a in ads if a in at]):
            head,sep,b=x[1].partition('\n{\n'); b2,k=p.subn(lambda m:marked(m,new),b)
            if not k:
                if ads!=['*'] and main: bad(f'line {n}: not found in {x[0]}: {old}')
                continue
            hit+=k; x[1]=head+sep+b2
            if chk and main and (n,x[0] if ads!=['*'] else 0) not in done:
                done.add((n,x[0] if ads!=['*'] else 0)); why=equal(H,old,new,head+sep+b)
                if why: bad(f'line {n} @{x[0]}: {why}: {old} -> {new}')
        nr+=hit
        if ads==['*'] and not hit and main: bad(f'line {n}: not found anywhere: {old}')
        if main and len(at)>=len(order):
            for a in ads:
                if a!='*' and a not in at: bad(f'line {n}: no function {a}')
    if write: open(f,'w',encoding='utf-8',newline='\n').write(pre+''.join(x[1] for x in fs))
    if main: print(f'NAMES {key} {nt} lines of shared tails, {nr} replacements, {err} errors')
