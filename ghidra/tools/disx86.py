import sys,struct
from capstone import *
d=open(sys.argv[1],'rb').read(); h=struct.unpack('<H',d[8:10])[0]*16; m=d[h:]
seg=int(sys.argv[2],16); a=int(sys.argv[3],16); n=int(sys.argv[4])
c=Cs(CS_ARCH_X86,CS_MODE_16)
for i,x in enumerate(c.disasm(m[seg*16+a:seg*16+a+n*8],a)):
    if i>=n: break
    print('%04x:%04x %-14s %s %s'%(seg,x.address,x.bytes.hex(),x.mnemonic,x.op_str))
