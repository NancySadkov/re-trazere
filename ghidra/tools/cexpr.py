"""Evaluates expressions of the exported C (16-bit, small pointers) to compare two spellings. Used by constnames.py.
Memory is a hash of address and size, unknown functions are hashes of their arguments, locals get random values."""
import re,random,subprocess,sys,os
from pycparser import c_parser,c_ast
INT={'byte':(1,0),'sbyte':(1,1),'char':(1,1),'uchar':(1,0),'bool':(1,0),'undefined':(1,0),'undefined1':(1,0),'word':(2,0),'uint':(2,0),'ushort':(2,0),'int16':(2,1),'int':(2,1),'short':(2,1),
     'undefined2':(2,0),'dword':(4,0),'ulong':(4,0),'long':(4,1),'int32':(4,1),'undefined4':(4,0),'uint3':(3,0),'uint5':(5,0),'uint6':(6,0),'int5':(5,1),'int6':(6,1),'undefined3':(3,0),'undefined5':(5,0),'undefined6':(6,0),'float':(4,0),'ulonglong':(8,0)}
I=lambda s,g=0:('i',s,g)
class Header:
    def __init__(s,key):
        subprocess.run([sys.executable,'tools/gen_header.py',key],check=True,stdout=subprocess.DEVNULL)
        t=open(f'out/{key}.h',encoding='utf-8').read(); s.const={}; s.types={k:I(*v) for k,v in INT.items()}; s.types['void']=I(1); s.types['code']=('c',); s.fields={}; s.size={}; s.glob={}; s.near={}; s.ftype={}; ds=next(int(l.split()[4],16) for l in open('maps/programs.txt') if l[0]!='#' and l.split()[1:2]==[key])
        for n,v in re.findall(r'^#define (\w+) +(0x[0-9a-f]+|\d+)',t,re.M): s.const[n]=int(v,0)
        for b,n in re.findall(r'^typedef (byte|word) (\w+);',t,re.M): s.types[n]=s.types[b]
        for k,n in re.findall(r'^typedef (struct|union) (\w+) \2;',t,re.M): s.types[n]=('s',n); s.fields[n]={}
        for b,st,n in re.findall(r'^typedef (\w+) (\**)(\w+);  /\*',t,re.M): s.types[n]=s.wrap(b,st,'')
        s.raw=re.findall(r'^(struct|union) (\w+) \{(.*?)^\};',t,re.M|re.S)
        for k,n,b in s.raw:
            pos=0; f={}
            for ty,st,m,ar in re.findall(r'^  ([\w ]+?) (\**)(\w+)((?:\[\w+\])*);',b,re.M):
                y=s.wrap(ty,st,ar); f[m]=(0 if k=='union' else pos,y); s.fields[n]=f; pos=max(pos,s.sz(y)) if k=='union' else pos+s.sz(y)
            s.size[n]=pos
        for ty,st,n,ar,seg,off in re.findall(r'^extern ([\w ]+?) (\**)(\w+)((?:\[\w*\])*);  /\* ([0-9a-f]+):([0-9a-f]+)',t,re.M): s.glob[n]=(int(off,16),s.wrap(ty,st,ar)); s.near[n]=int(seg,16)*16+int(off,16)-ds*16&0xffff
        for ty,st,n in re.findall(r'^([\w ]+?) (\**)(\w+)\(.*\);  /\*',t,re.M): s.ftype[n]=s.wrap(ty,st,'')
        s.parser=c_parser.CParser(); s.pre=''.join(f'typedef int {n};' for n in s.types if n not in('int','char','short','long','void','float'))
    def wrap(s,b,st,ar):
        b=b.replace(' near','').replace(' far','').strip(); y=s.types.get(b,I(2))
        for _ in st: y=('p',y)
        for x in reversed(re.findall(r'\[(\w*)\]',ar)): y=('a',y,int(x,0) if x and not x.isalpha() else 0)
        return y
    def sz(s,y): return y[1] if y[0]=='i' else 2 if y[0]=='p' else y[2]*s.sz(y[1]) if y[0]=='a' else s.size.get(y[1],1) if y[0]=='s' else 1
def cut(v,y):
    if y[0]!='i': return v&0xffff
    v&=(1<<8*y[1])-1
    return v-(1<<8*y[1]) if y[2] and v>>8*y[1]-1 else v
class Ev:
    def __init__(s,H,text,seed,near=False): s.H=H; s.near=near; s.seed=seed; s.loc=locals_of(H,text)
    def h(s,*a): return random.Random(repr((s.seed,)+a)).getrandbits(48)
    def lv(s,n):
        """address and type of an object"""
        k=type(n).__name__
        if k=='ID':
            if n.name in s.loc: return s.h('loc',n.name)&0xffff,s.loc[n.name]
            if n.name in s.H.glob: return (s.H.near[n.name],s.H.glob[n.name][1]) if s.near else s.H.glob[n.name]
            raise ValueError('unknown '+n.name)
        if k=='UnaryOp' and n.op=='*':
            v,y=s.ev(n.expr); return v,y[1] if y[0]=='p' else I(2)
        if k=='ArrayRef':
            v,y=s.ev(n.name); i,_=s.ev(n.subscript); e=y[1] if y[0]=='p' else I(1); return v+i*s.H.sz(e)&0xffff,e
        if k=='StructRef':
            f=n.field.name
            v,y=s.ev(n.name) if n.type=='->' else s.lv(n.name)
            if n.type=='->': y=y[1]
            m=re.fullmatch(r'_(\d+)_(\d+)_',f)
            if m: return v+int(m[1])&0xffff,I(int(m[2]))
            if y[0]!='s' or f not in s.H.fields.get(y[1],{}): return s.h('field',v,f)&0xffff,I(2) # registers returned as one value
            o,t=s.H.fields[y[1]][f]; return v+o&0xffff,t
        if k=='Cast': v,y=s.lv(n.expr); return v,s.ty(n.to_type)
        raise ValueError('no object: '+k)
    def ty(s,t):
        t=t.type; st=''
        while type(t).__name__=='PtrDecl': st+='*'; t=t.type
        return s.H.wrap(' '.join(t.type.names),st,'')
    def load(s,a,y):
        if y[0]=='a': return a,('p',y[1])
        if y[0]=='c': return a,('p',y)
        if y[0]=='s': y=I(s.H.sz(y))
        b=0
        for i in range(s.H.sz(y)): b|=(s.h('mem',a+i&0xffff)&255)<<8*i
        return cut(b,y),y
    def ev(s,n):
        k=type(n).__name__
        if k=='Constant':
            if n.type=='char': return ord(eval(n.value)) if len(eval(n.value))==1 else 0,I(1,1)
            v=int(re.sub(r'[uUlL]+$','',n.value),0); return v,I(2,1) if v<0x8000 else I(2) if v<0x10000 else I(6)
        if k=='ID':
            if n.name in s.H.const: v=s.H.const[n.name]; return v,I(2,1) if v<0x8000 else I(2) if v<0x10000 else I(6)
            if n.name in s.loc and s.loc[n.name][0]!='a': y=s.loc[n.name]; return cut(s.h('val',n.name),I(s.H.sz(y)) if y[0]=='s' else y),y
            return s.load(*s.lv(n))
        if k in('ArrayRef','StructRef'):
            if k=='StructRef' and n.type=='.' and type(n.name).__name__=='FuncCall': return s.h(n.field.name,s.ev(n.name)[0])&0xffff,I(2)
            return s.load(*s.lv(n))
        if k=='Cast': y=s.ty(n.to_type); return cut(s.ev(n.expr)[0],y),y
        if k=='UnaryOp':
            if n.op=='&': v,y=s.lv(n.expr); return v,('p',y)
            if n.op=='*': return s.load(*s.lv(n))
            if n.op=='sizeof': return s.H.sz(s.ty(n.expr) if type(n.expr).__name__=='Typename' else s.ev(n.expr)[1]),I(2)
            v,y=s.ev(n.expr); y=I(max(2,s.H.sz(y)),y[2] if y[0]=='i' else 0)
            return cut({'-':-v,'~':~v,'!':int(not v),'+':v}[n.op],y),y
        if k=='BinaryOp':
            a,x=s.ev(n.left); b,y=s.ev(n.right); o=n.op
            if o in'+-' and x[0]=='p': return (a+(b if o=='+' else -b)*(s.H.sz(x[1]) if y[0]!='p' else 1))&0xffff,x
            if o=='+' and y[0]=='p': return (b+a*s.H.sz(y[1]))&0xffff,y
            if o in('<','>','<=','>=','==','!=','&&','||'): return int(eval(f'a {dict(zip(("&&","||"),("and","or"))).get(o,o)} b')),I(2,1)
            z=I(max(2,s.H.sz(x),s.H.sz(y) if o not in('<<','>>') else 2),int(all(t[0]=='i' and (t[2] or t[1]<2) for t in((x,y) if o not in('<<','>>') else (x,)))))
            if o in('/','%') and not b: b=1
            v={'+':a+b,'-':a-b,'*':a*b,'&':a&b,'|':a|b,'^':a^b}.get(o)
            if v is None: v=a//b if o=='/' else a%b if o=='%' else a<<(b&31) if o=='<<' else a>>(b&31)
            if o in('+','-','*','<<') and v>0xffff and z[1]==2 and all(type(q).__name__ in('Constant','ID','BinaryOp') for q in(n.left,)) and constant(s.H,n): z=I(6) # folded wide masks
            return cut(v,z),z
        if k=='FuncCall':
            f=n.name.name if type(n.name).__name__=='ID' else None; a=[s.ev(x) for x in(n.args.exprs if n.args else [])]
            m=re.fullmatch(r'CONCAT(\d)(\d)',f or '')
            if m: p,q=int(m[1]),int(m[2]); return cut(a[0][0],I(p))<<8*q|cut(a[1][0],I(q)),I(p+q)
            m=re.fullmatch(r'SUB(\d)(\d)',f or '')
            if m: return cut(a[0][0]>>8*a[1][0],I(int(m[2]))),I(int(m[2]))
            m=re.fullmatch(r'([ZS])EXT(\d)(\d)',f or '')
            if m: return a[0][0]&(1<<8*int(m[2]))-1,I(int(m[3]))
            y=s.H.ftype.get(f,I(2)); v=s.h('fn',f or repr(s.ev(n.name)[0]),*[x&0xffffffffffff for x,_ in a]); return cut(v,y if y[0]=='i' else I(2)),y
        if k=='TernaryOp': return s.ev(n.iftrue if s.ev(n.cond)[0] else n.iffalse)
        if k=='Assignment': return s.h('asg',n.op,s.lv(n.lvalue)[0],s.ev(n.rvalue)[0]),I(6)
        if k=='ExprList': return [s.ev(x) for x in n.exprs][-1]
        raise ValueError('cannot evaluate '+k)
def constant(H,n):
    k=type(n).__name__
    return k=='Constant' or k=='ID' and n.name in H.const or k=='BinaryOp' and constant(H,n.left) and constant(H,n.right) or k=='Cast' and constant(H,n.expr)
def locals_of(H,text):
    r={}; hd,_,b=text.partition('\n{\n'); hd=re.sub(r'/\*.*?\*/','',hd,flags=re.S); m=re.search(r'\w+\((.*)\)\s*$',hd,re.S)
    for x in (m[1].split(',') if m else []):
        q=re.match(r'\s*(\w+) (\**)(\w+)((?:\[\w+\])*)\s*$',x)
        if q: r[q[3]]=H.wrap(q[1],q[2],q[4])
    for ty,st,n,ar in re.findall(r'^  (\w+) ?(\**)(\w+) ?((?:\[\w+\])*);$',b.partition('\n  \n')[0],re.M): r[n]=H.wrap(ty,st,ar)
    return r
TOK=re.compile(r"\w+|'(?:\\.|[^'])*'|<<|>>|->|<=|>=|==|!=|&&|\|\||\S")
def equal(H,old,new,text):
    """None when both texts have the same value, else the reason"""
    def go(a,b):
        t=[H.parser.parse(H.pre+'void f(){('+x+');}').ext[-1].body.block_items[0] for x in(a,b)]
        r=[side(t,near) for near in(False,True)] # a variable of another segment: its offset there, or the address seen from the data segment
        return r[0] if all(r) else None
    def side(t,near):
        for seed in range(8):
            e=Ev(H,text,seed,near); (v,x),(w,y)=e.ev(t[0]),e.ev(t[1]); m=(1<<8*max(2,min(6,max(H.sz(x) if x[0]=='i' else 2,H.sz(y) if y[0]=='i' else 2))))-1
            if (v^w)&m and (v^w)&0xffff or (v^w)&m and max(v,w)>0xffff: return f'{v&m:x} is not {w&m:x}'
    if old.startswith('case ') and old[-1:]==':'==new[-1:]: old,new=old[5:-1],new[5:-1]
    why=''
    a,b=TOK.findall(old),TOK.findall(new)
    try: return go(old,new)
    except Exception as x: why=str(x).split('\n')[0][:80] or repr(x)
    i=j=0 # not a complete expression: compare the part that differs
    while i<min(len(a),len(b)) and a[i]==b[i]: i+=1
    while j<min(len(a),len(b))-i and a[-1-j]==b[-1-j]: j+=1
    while i>=0 and j>=0: # widen until both parts are expressions
        try: return go(' '.join(a[i:len(a)-j]),' '.join(b[i:len(b)-j]))
        except Exception as x: why2=str(x)
        if i: i-=1
        elif j: j-=1
        else: break
    return 'cannot be checked ('+why+')'
