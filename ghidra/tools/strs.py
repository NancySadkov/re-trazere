import sys,re,struct
d=open(sys.argv[1],'rb').read(); h=struct.unpack('<H',d[8:10])[0]*16; m=d[h:]; n=int(sys.argv[2]) if len(sys.argv)>2 else 6
for x in re.finditer(rb'[\x20-\x7e]{%d,}'%n,m): print('%05x %s'%(x.start(),x.group().decode()))
