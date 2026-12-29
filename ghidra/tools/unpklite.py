"""Unpack a PKLITE'd MZ by running its stub in Unicorn at two load segments;
words that differ by the load delta are relocations."""
import struct, sys
from unicorn import *
from unicorn.x86_const import *

def run(d, base):
    h = struct.unpack('<14H', d[:28]); hdr = h[4]*16
    end = (h[2]-1)*512 + (h[1] or 512) if h[1] else h[2]*512
    mu = Uc(UC_ARCH_X86, UC_MODE_16); mu.mem_map(0, 0x110000)
    psp = base-0x10
    mu.mem_write(psp*16, b'\xcd\x20' + struct.pack('<H', 0x9fff))
    mu.mem_write(base*16, d[hdr:end])
    for i in range(h[3]):
        o, s = struct.unpack('<HH', d[h[12]+4*i:h[12]+4*i+4]); a = (base+s)*16+o
        v = struct.unpack('<H', mu.mem_read(a, 2))[0]; mu.mem_write(a, struct.pack('<H', (v+base) & 0xffff))
    for r, v in ((UC_X86_REG_CS, (base+h[11]) & 0xffff), (UC_X86_REG_SS, base+h[7]), (UC_X86_REG_SP, h[8]),
                 (UC_X86_REG_DS, psp), (UC_X86_REG_ES, psp), (UC_X86_REG_AX, 0)):
        mu.reg_write(r, v)
    st = {'far': None, 'n': 0}
    def intr(mu, no, u):
        print('int %02x ax=%04x' % (no, mu.reg_read(UC_X86_REG_AX))); mu.emu_stop()
    mu.hook_add(UC_HOOK_INTR, intr)
    hist = []
    def code(mu, a, sz, u):
        st['n'] += 1
        cs, ip = mu.reg_read(UC_X86_REG_CS), mu.reg_read(UC_X86_REG_IP)
        if st['far'] is None or st['far'] != cs:
            hist.append((cs, ip, mu.reg_read(UC_X86_REG_SS), mu.reg_read(UC_X86_REG_SP), st['n'])); st['far'] = cs
            # third segment change = jump into the program
            if len(hist) > 1: print('  cs change', ['%04x' % x for x in hist[-1]])
            if len(hist) > 2: mu.emu_stop()
    mu.hook_add(UC_HOOK_CODE, code)
    cs = (base+h[11]) & 0xffff
    try: mu.emu_start(cs*16+h[10] & 0xfffff, 0xfffffff, count=60000000)
    except UcError as e: print('err', e, hex(mu.reg_read(UC_X86_REG_CS)), hex(mu.reg_read(UC_X86_REG_IP)))
    return hist[-1], bytes(mu.mem_read(base*16, 0xA0000-base*16-0x2000)), h

if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    A, B = 0x1000, 0x1101
    (c1, i1, s1, p1, _), m1, h = run(d, A)
    (c2, i2, s2, p2, _), m2, _ = run(d, B)
    memlen = h[5]*16 + len(d) - h[4]*16
    stack = (s1-A)*16 + p1
    lim = min(stack-0x40, len(m1), len(m2)) if stack > 0x1000 else memlen
    diff = [i for i in range(lim) if m1[i] != m2[i]]
    rel = []; bad = []; k = 0
    ds = set(diff); done = set()
    for i in diff:
        if i in done: continue
        for a in (i, i-1):
            if a >= 0 and (struct.unpack_from('<H', m2, a)[0]-struct.unpack_from('<H', m1, a)[0]) & 0xffff == B-A:
                rel.append(a); done |= {a, a+1}; break
        else: bad.append(i)
    img = bytearray(m1[:lim])
    for a in rel: struct.pack_into('<H', img, a, (struct.unpack_from('<H', img, a)[0]-A) & 0xffff)
    img = bytes(img).rstrip(b'\0'); img += b'\0' * (-len(img) % 16)
    print('entry %04x:%04x ss:sp %04x:%04x image %#x lim %#x relocs %d bad %d %s' % (c1-A, i1, s1-A, p1, len(img), lim, len(rel), len(bad), [hex(x) for x in bad[:8]]))
    hsz = (28+4*len(rel)+511) & ~511; tot = hsz+len(img)
    o = struct.pack('<14H', 0x5a4d, tot % 512, (tot+511)//512, len(rel), hsz//16, max(0, (stack-len(img)+15)//16), 0xffff, s1-A, p1, 0, i1, c1-A, 28, 0)
    o += b''.join(struct.pack('<HH', a & 15, a >> 4) for a in rel)
    open(sys.argv[2], 'wb').write(o.ljust(hsz, b'\0')+img)
