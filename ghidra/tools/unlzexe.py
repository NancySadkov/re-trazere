"""Unpack LZEXE 0.91 MZ executables, rebuilding a normal MZ with relocations.

usage: python unlzexe.py in.exe out.exe
"""
import struct
import sys


def unpack(d):
    h = struct.unpack('<14H', d[:28])
    assert h[0] == 0x5A4D and d[28:32] == b'LZ91', 'not LZEXE 0.91'
    hdr = h[4] * 16
    cs = h[11]
    info = hdr + cs * 16
    ip, rcs, sp, ss, csize, inc, dsize, _chk = struct.unpack('<8H', d[info:info + 16])

    # compressed stream occupies the csize paragraphs before the stub
    p = info - csize * 16
    assert p >= hdr
    out = bytearray()
    bits = d[p] | d[p + 1] << 8
    p += 2
    n = 16

    def bit():
        nonlocal bits, n, p
        b = bits & 1
        n -= 1
        if n == 0:
            bits = d[p] | d[p + 1] << 8
            p += 2
            n = 16
        else:
            bits >>= 1
        return b

    while True:
        if bit():
            out.append(d[p])
            p += 1
            continue
        if not bit():
            ln = bit() << 1
            ln |= bit()
            ln += 2
            off = d[p] - 0x100
            p += 1
        else:
            lo, hi = d[p], d[p + 1]
            p += 2
            off = (lo | ((hi & 0xF8) << 5)) - 0x2000
            ln = (hi & 7) + 2
            if ln == 2:
                ln = d[p]
                p += 1
                if ln == 0:
                    break
                if ln == 1:
                    continue  # segment normalisation marker
                ln += 1
        assert len(out) + off >= 0, 'bad back reference'
        for _ in range(ln):
            out.append(out[off])

    # relocation table (0.91 format) at stub offset 0x158
    rel = []
    q = info + 0x158
    addr = 0
    while True:
        s = d[q]
        q += 1
        if s == 0:
            s = d[q] | d[q + 1] << 8
            q += 2
            if s == 0:
                addr += 0xFFF0
                continue
            if s == 1:
                break
        addr += s
        rel.append(addr)
    return out, rel, (ip, rcs, sp, ss), h, (csize, inc, dsize)


def build(img, rel, regs, h, sizes):
    ip, cs, sp, ss = regs
    csize, inc, dsize = sizes
    hsz = (28 + 4 * len(rel) + 511) & ~511
    total = hsz + len(img)
    # original min alloc: memory above the unpacked image needed for bss+stack
    need = max(ss * 16 + sp, len(img))
    minalloc = (need - len(img) + 15) // 16
    o = bytearray(struct.pack('<14H', 0x5A4D, total % 512, (total + 511) // 512, len(rel),
                              hsz // 16, minalloc, h[6], ss, sp, 0, ip, cs, 28, 0))
    for a in rel:
        o += struct.pack('<HH', a & 0xF, a >> 4) if a >> 4 < 0x10000 else b'\0' * 4
    o += b'\0' * (hsz - len(o))
    return bytes(o + img)


if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    img, rel, regs, h, sizes = unpack(d)
    bad = [a for a in rel if a + 1 >= len(img)]
    print('%s: image %#x bytes, %d relocs (%d out of range), entry %04x:%04x stack %04x:%04x' % (
        sys.argv[1], len(img), len(rel), len(bad), regs[1], regs[0], regs[3], regs[2]))
    open(sys.argv[2], 'wb').write(build(img, rel, regs, h, sizes))
