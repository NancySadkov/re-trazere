"""Generate maps/types/LEGGO_words.types (Item, Word constants) from the tables in LEGGO's data segment."""
import re
d=open('bin/LEGGO.unp.exe','rb').read(); h=int.from_bytes(d[8:10],'little')*16; D=d[h+0x24bf0:]
def words(a,lim):
    o=[]
    while a<lim and 0<D[a]<32: n=D[a]; o.append(D[a+1:a+1+n].split(b'\xff')[0].decode('latin1')); a+=n+1
    return o,a
W,e1=words(0x5844,0x5e98); I,e2=words(0x5e98,0x61c0)
ident=lambda s:re.sub(r'\W+','_',s.replace("'s ",' ').replace("'",'')).strip('_').upper()
def uniq(names):
    seen={}; out=[]
    for i,n in names:
        k=n; 
        if k in seen: k=f'{n}_{i:02X}'
        seen[k]=1; out.append((i,k))
    return out
L=['enum\tWord\t1\t\tindex into word_list (find_word)']
L+=[f'c\tW_{n}\t0x{i:02x}\t{W[i]}' for i,n in uniq([(i,ident(w)) for i,w in enumerate(W) if ident(w)])]
L+=['enum\tItem\t1\t\titem number, index into item_defs; name taken from its two item_word_list indices']
items=[]
RUNES='FORWARD SURROUND MISSILE CONTINUOUS DAMAGE HEALING DISPELL SPEED PARALYZE ANTIMAGE THRALL MAKE_WEAPON TELEPORT REGENERATION DISRUPT VIVIFY'.split()
def spell(i): # built-in rune program i (item_spell_ptrs, DS:84ba)
    p=int.from_bytes(D[0x84ba+2*i:0x84bc+2*i],'little'); return [RUNES[c] for c in D[p:p+20].split(b'\xff')[0]]
def note(r): # items of flags type 20h cast spell param&1fh and have param>>5 charges
    return f' (casts {" ".join(spell(r[5]&31))}, {r[5]>>5} charge{"s" if r[5]>>5!=1 else ""})' if r[4]&0x30==0x20 else ''
def scroll(r):
    q=spell(r[5]&31); e=[x for x in q if x not in('FORWARD','SURROUND')][0]; return 'SCROLL_'+e+('_AROUND' if 'SURROUND' in q and 'FORWARD' not in q else '')
for n in range(1,256):
    r=D[0x61c0+8*n:0x61c0+8*n+8]
    if 0x61c0+8*n>=0x6758: break
    a,b=r[2],r[3]; f=lambda k:I[k] if k<len(I) and all(32<=ord(c)<127 for c in I[k]) else ''
    t=f(a)+' '+f(b); items.append((n,scroll(r) if ident(t)=='SCROLL' and r[4]&0x30==0x20 else ident(t) or 'UNNAMED',t.strip()+note(r)))
u=dict(uniq([(n,k) for n,k,_ in items])); L+=['c\tITEM_NONE\t0\tempty inventory place']+[f'c\tITEM_{u[n]}\t0x{n:02x}\t{t.strip()}' for n,_,t in items]
L+=['enum\tItemSpell\t1\t\tbuilt-in rune programs of items, index into item_spell_ptrs (ItemType.param & 1fh)']+[f'c\tISPELL_{i:02X}\t0x{i:02x}\t{" ".join(spell(i))}' for i in range(32)]
open('maps/types/LEGGO_words.types','w',newline='\n').write('\n'.join(L)+'\n')
if __name__=='__main__':
    print(hex(e1),len(W),hex(e2),len(I),len(items)); print(' '.join(f'{n:x}={u[n]}' for n,_,_ in items)); print(' '.join(f'{i:x}={w}' for i,w in enumerate(W))); print(' '.join(f'{i:x}={w}' for i,w in enumerate(I)))
