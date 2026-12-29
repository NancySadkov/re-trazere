"""Match OMF library/obj code against an unpacked MZ. Fixup bytes are wildcards.
usage: omfmatch.py exe codeEndHex lib... [-o out.tsv]"""
import sys, struct, re
def recs(d, p=0, page=None):
    while p < len(d):
        t = d[p]
        if t == 0xF1: return
        n = struct.unpack_from('<H', d, p+1)[0]; yield t, d[p+3:p+3+n-1], p
        p += 3+n
        if t in (0x8A, 0x8B):
            if page is None: return
            p = (p+page-1)//page*page
def modules(d):
    out = []; page = None; p = 0
    if d[0] == 0xF0: page = struct.unpack_from('<H', d, 1)[0]+3; p = page
    cur = None
    for t, b, _ in recs(d, p, page):
        if t == 0x80: cur = {'name': b[1:1+b[0]].decode('latin1'), 'names': [''], 'segs': [None], 'pubs': [], 'data': {}, 'mask': {}}; last = None; out.append(cur); continue
        if cur is None: continue
        def idx(q): return ((b[q] & 0x7f) << 8 | b[q+1], q+2) if b[q] & 0x80 else (b[q], q+1)
        if t == 0x96:
            q = 0
            while q < len(b): cur['names'].append(b[q+1:q+1+b[q]].decode('latin1')); q += 1+b[q]
        elif t == 0x98:
            q = 3 if b[0] >> 5 else 6
            if not b[0] >> 5: q = 1+3
            else: q = 1
            ln = struct.unpack_from('<H', b, q)[0]; ni, q = idx(q+2); ci, q = idx(q)
            cur['segs'].append((cur['names'][ni], cur['names'][ci], ln))
        elif t == 0x90:
            g, q = idx(0); s, q = idx(q)
            if s == 0: q += 2
            while q < len(b):
                nm = b[q+1:q+1+b[q]].decode('latin1'); q += 1+b[q]; o = struct.unpack_from('<H', b, q)[0]; _, q = idx(q+2); cur['pubs'].append((s, o, nm))
        elif t == 0xA0:
            s, q = idx(0); o = struct.unpack_from('<H', b, q)[0]; q += 2; last = (s, o)
            if s < len(cur['segs']):
                L = cur['segs'][s][2]; dat = cur['data'].setdefault(s, bytearray(L)); m = cur['mask'].setdefault(s, bytearray(b'\1'*L))
                dat[o:o+len(b)-q] = b[q:]; m[o:o+len(b)-q] = bytes(len(b)-q)
        elif t == 0xA2: last = None
        elif t == 0x9C and last:
            q = 0; s, o = last
            while q < len(b):
                if b[q] & 0x80:
                    loc = b[q] >> 2 & 0xf; off = (b[q] & 3) << 8 | b[q+1]; q += 2; f = b[q]; q += 1
                    if not f & 0x80 and (f >> 4 & 7) < 3: _, q = idx(q)
                    elif not f & 0x80 and (f >> 4 & 7) == 3: q += 2
                    if not f & 8: _, q = idx(q)
                    if not f & 4: q += 2
                    n = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2}.get(loc, 2)
                    for k in range(n):
                        if s in cur['mask'] and o+off+k < len(cur['mask'][s]): cur['mask'][s][o+off+k] = 1
                else:
                    D = b[q] & 0x40; me = b[q] >> 2 & 7; q += 1
                    if D and me < 3 or not D: 
                        if D or me < 3: _, q = idx(q)
                        else: q += 2
    return out
def match(img, mods, minfix=8):
    r = []
    for m in mods:
        for s, dat in m['data'].items():
            if m['segs'][s][1].upper() != 'CODE' or len(dat) < 6: continue
            mk = m['mask'][s]
            if sum(1 for x in mk if not x) < minfix: r.append((m, s, None)); continue
            pat = b''.join(b'.' if k else re.escape(bytes([c])) for c, k in zip(dat, mk))
            hits = [x.start() for x in re.finditer(b'(?=' + pat + b')', img, re.S)]
            r.append((m, s, hits))
    return r
if __name__ == '__main__':
    a = sys.argv[1:]; out = None
    if '-o' in a: i = a.index('-o'); out = a[i+1]; del a[i:i+2]
    d = open(a[0], 'rb').read(); h = struct.unpack_from('<H', d, 8)[0]*16; img = d[h:h+int(a[1], 16)]
    for l in a[2:]:
        res = match(img, modules(open(l, 'rb').read())); ok = [(m, s, x) for m, s, x in res if x]
        print('%-40s modules %4d matched %4d bytes %6d' % (l, len(res), len(ok), sum(len(m['data'][s]) for m, s, x in ok)))
        if out:
            with open(out, 'w') as f:
                for m, s, x in ok:
                    for h0 in x:
                        for ps, o, nm in m['pubs']:
                            if ps == s: f.write('%04x\t%s\t%s\t%d%s\n' % (h0+o, nm, m['name'], len(m['data'][s]), '\tAMBIG' if len(x) > 1 else ''))
