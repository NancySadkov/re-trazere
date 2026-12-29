"""Names for DOS/BIOS function numbers and VGA/PIT/PIC/keyboard ports, taken from the listings -> maps/sigs/<KEY>_hw.sig + maps/types/COMMON_hw.types"""
import re,sys
DOS={0x02:'PUTCHAR',0x09:'PRINT',0x0e:'SELECT_DISK',0x19:'GET_DISK',0x1a:'SET_DTA',0x25:'SET_VECTOR',0x2a:'GET_DATE',0x2c:'GET_TIME',0x30:'GET_VERSION',0x33:'BREAK_FLAG',0x35:'GET_VECTOR',0x36:'DISK_FREE',0x39:'MKDIR',0x3a:'RMDIR',0x3b:'CHDIR',0x3c:'CREATE',0x3d:'OPEN',0x3e:'CLOSE',0x3f:'READ',0x40:'WRITE',0x41:'DELETE',0x42:'SEEK',0x43:'FILE_ATTR',0x44:'IOCTL',0x45:'DUP',0x46:'DUP2',0x47:'GET_CWD',0x48:'ALLOC',0x49:'FREE',0x4a:'RESIZE',0x4b:'EXEC',0x4c:'EXIT',0x4d:'EXIT_CODE',0x4e:'FIND_FIRST',0x4f:'FIND_NEXT',0x56:'RENAME',0x57:'FILE_TIME',0x58:'ALLOC_STRATEGY',0x59:'EXT_ERROR',0x5b:'CREATE_NEW'}
VID={0:'SET_MODE',1:'CURSOR_SHAPE',2:'SET_CURSOR',3:'GET_CURSOR',5:'SET_PAGE',6:'SCROLL_UP',7:'SCROLL_DOWN',8:'READ_CHAR',9:'WRITE_CHAR_ATTR',0xa:'WRITE_CHAR',0xb:'SET_BORDER',0xe:'TTY',0xf:'GET_MODE',0x10:'PALETTE',0x11:'FONT',0x12:'ALT_SELECT',0x1a:'DISPLAY_CODE'}
MOUSE={0:'RESET',1:'SHOW',2:'HIDE',3:'GET_STATE',4:'SET_POSITION',5:'PRESS_INFO',7:'X_RANGE',8:'Y_RANGE',0xb:'MOTION',0xc:'SET_HANDLER',0xf:'SPEED'}
PORT={0x3c0:'VGA_ATTR',0x3c2:'VGA_MISC_OUT',0x3c4:'VGA_SEQ',0x3c5:'VGA_SEQ_DATA',0x3c7:'VGA_DAC_READ',0x3c8:'VGA_DAC_WRITE',0x3c9:'VGA_DAC_DATA',0x3ce:'VGA_GC',0x3cf:'VGA_GC_DATA',0x3d4:'VGA_CRTC',0x3d5:'VGA_CRTC_DATA',0x3d8:'CGA_MODE',0x3d9:'CGA_COLOUR',0x3da:'VGA_STATUS',0x20:'PIC_COMMAND',0x21:'PIC_MASK',0x40:'PIT_CH0',0x42:'PIT_CH2',0x43:'PIT_CONTROL',0x60:'KBD_DATA',0x61:'KBD_CONTROL',0x201:'JOYSTICK',0x388:'OPL_INDEX',0x330:'MPU_DATA',0x331:'MPU_COMMAND'}
import struct,glob,os
# segment immediates (they carry relocations); names for the values, per program
SEGS={'LEGGO':{0x1000:'SEG_CODE',0x1ca3:'SEG_STACK_DATA',0x1d47:'SEG_TILES',0x29f4:'SEG_OBJECT_GFX',0x34bf:'SEG_DATA',0x4176:'SEG_BACK_BUFFER',0x4a56:'SEG_HERO_SPRITES'},'SELECT':{0x1000:'SEG_CODE',0x1afd:'SEG_DATA'},'LEGPIC':{0x1000:'SEG_CODE',0x10fb:'SEG_DATA'},'INTRO':{0x1024:'SEG_DATA'},'LBOOT':{0x1024:'SEG_DATA'},'SETUP':{0x1bb0:'SEG_DGROUP'}}
def relocs(key):
    f=[x for x in glob.glob('bin/*.exe') if os.path.basename(x).split('.')[0]==key]
    if not f: return set()
    b=open(sorted(f)[-1],'rb').read(); n,h=struct.unpack_from('<HH',b,6); r=struct.unpack_from('<H',b,24)[0]
    return {struct.unpack_from('<H',b,r+4*i)[0]+16*struct.unpack_from('<H',b,r+4*i+2)[0] for i in range(n)}
consts={}
def add(n,v): consts[n]=v; return n
for key in 'LEGGO SELECT LEGPIC INTRO LBOOT S00 R42 SETUP'.split():
    try: L=open(f'out/{key}.asm',encoding='utf-8').read().split('\n')
    except FileNotFoundError: continue
    done={l.split('\t')[1] for f in glob.glob(f'maps/sigs/{key}*.sig') if not f.endswith('_hw.sig') for l in open(f,encoding='utf-8') if l.startswith('e\t')}; names={k:v for g in glob.glob(f'maps/types/{key}*.types') if not g.endswith('_hw.types') for l in open(g,encoding='utf-8') if l.startswith('c\tSEG_') for k,v in [(l.split('\t')[1],l.split('\t')[2])]}
    # listings of a named project show constants by name: turn them back into numbers
    val={}
    for g in glob.glob('maps/types/COMMON*.types')+glob.glob(f'maps/types/{key}*.types'):
        for l in open(g,encoding='utf-8'):
            c=l.rstrip('\n').split('\t')
            if c[0]=='c': val[c[1]]=int(c[2],16) if c[2][:2].lower()=='0x' else int(c[2])
    L=[re.sub(r'(?<=[, ])[A-Z][A-Z0-9_]{3,}\b',lambda m:hex(val[m.group()]) if m.group() in val else m.group(),l) if l.startswith('  ') else l for l in L]
    rel=relocs(key); segc={}
    out=[]; ins=[]; seg=''
    for l in L:
        h=re.match(r'; ==== \S+ @([0-9a-f]+):',l)
        if h: seg='' if h.group(1)=='1000' else h.group(1)+':'
        m=re.match(r'  ([0-9a-f]{4}) (.*)$',l); ins.append((seg+m.group(1),m.group(2)) if m else (None,l))
    for i,(a,t) in enumerate(ins):
        q=re.match(r'MOV .*,(0x[0-9a-f]{4}|SEG_\w+)$',t) if a else None
        if q and ':' not in a and a not in done:
            v=int(q.group(1),16) if q.group(1)[:2]=='0x' else next((k for k,x in SEGS.get(key,{}).items() if x==q.group(1)),None)
            nx=next((int(b.split(':')[-1],16) for b,_ in ins[i+1:i+4] if b),0)
            if v in SEGS.get(key,{}) and nx-2 in rel: out.append((a,SEGS[key][v])); segc[SEGS[key][v]]=v
        m=re.match(r'INT 0x(21|10|33|16)$',t) if a else None
        if m:
            tab={'21':('DOS',DOS),'10':('VIDEO',VID),'33':('MOUSE',MOUSE),'16':('KBD',{0:'READ',1:'PEEK',2:'SHIFT_STATE'})}[m.group(1)]
            for j in range(i-1,max(i-14,0),-1):
                b,u=ins[j]
                if b is None: 
                    if u.startswith('; ===='): break
                    continue
                if re.match(r'(INT|CALL|J|RET)',u): break
                q=re.match(r'MOV (AH|AX),0x([0-9a-f]+)$',u)
                if q:
                    v=int(q.group(2),16); hi,lo=(v,0) if q.group(1)=='AH' else (v>>8,v&255)
                    if tab[0]=='MOUSE' and q.group(1)=='AX': hi=v
                    if hi in tab[1]:
                        n=tab[0]+'_'+tab[1][hi]
                        if q.group(1)=='AH': out.append((b,add(n,v)))
                        elif tab[0]=='MOUSE': out.append((b,add(n,v)))
                        elif lo==0 and tab[0]!='VIDEO': out.append((b,add(n+('_RDONLY' if hi==0x3d else '_AX'),v)))
                        elif tab[0]=='VIDEO' and hi==0: out.append((b,add(f'VIDEO_SET_MODE_{lo:02X}H',v)))
                        elif hi==0x25 or hi==0x35: out.append((b,add(f'{n}_{lo:02X}H',v)))
                        else: out.append((b,add(f'{n}_{lo:02X}H',v)))
                    break
                if re.match(r'\w+ (AH|AX|AL)\b',u) and not u.startswith(('PUSH','CMP','TEST','OUT')): break
        q=re.match(r'(MOV DX|OUT|IN AL),0x([0-9a-f]+)|OUT 0x([0-9a-f]+),',t) if a else None
        if q:
            v=int(q.group(2) or q.group(3),16)
            if v in PORT and (not t.startswith('MOV') or any(b and re.match(r'(OUT DX|IN A[LX],DX)',u) for b,u in ins[i+1:i+14])): out.append((a,add('PORT_'+PORT[v],v)))
    with open(f'maps/sigs/{key}_hw.sig','w',newline='\n') as f: f.write('# generated by tools/gen_int_equates.py\n'+''.join(f'e\t{a}\t{n}\n' for a,n in dict.fromkeys(out) if a not in done))
    with open(f'maps/types/{key}_hw.types','w',newline='\n') as f: f.write('# generated by tools/gen_int_equates.py: segments\n'+''.join(f'c\t{n}\t0x{v:x}\t\n' for n,v in segc.items() if n not in names or f'{key}_hw' in ''))
    print(key,len(out),len(segc))
with open('maps/types/COMMON_hw.types','w',newline='\n') as f: f.write('# generated by tools/gen_int_equates.py: DOS/BIOS function numbers and I/O ports\n'+''.join(f'c\t{n}\t0x{v:x}\t\n' for n,v in sorted(consts.items())))
