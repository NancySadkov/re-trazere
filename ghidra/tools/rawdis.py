import sys
from capstone import *
d=open(sys.argv[1],'rb').read(); a=int(sys.argv[2],16); n=int(sys.argv[3])
for i,x in enumerate(Cs(CS_ARCH_X86,CS_MODE_16).disasm(d[a:a+n*8],a)):
    if i<n: print('%04x %s %s'%(x.address,x.mnemonic,x.op_str))
