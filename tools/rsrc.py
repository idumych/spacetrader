import struct, sys, collections
def parse(path):
    d = open(path,'rb').read()
    doff, moff, dlen, mlen = struct.unpack('>IIII', d[:16])
    m = d[moff:moff+mlen]
    tl_off, nl_off = struct.unpack('>HH', m[24:28])
    tl = m[tl_off:]
    n = struct.unpack('>H', tl[:2])[0] + 1
    res = collections.OrderedDict()
    for i in range(n):
        t, cnt, ref = struct.unpack('>4sHH', tl[2+i*8:10+i*8])
        for j in range(cnt+1):
            rid, noff, attr_off = struct.unpack('>hHI', tl[ref+j*12:ref+j*12+8])
            off = attr_off & 0xffffff
            name = None
            if noff != 0xffff:
                p = nl_off+noff; name = m[p+1:p+1+m[p]].decode('mac_roman')
            ln = struct.unpack('>I', d[doff+off:doff+off+4])[0]
            res[(t.decode('mac_roman'), rid)] = (name, d[doff+off+4:doff+off+4+ln])
    return res
if __name__ == '__main__':
    r = parse(sys.argv[1])
    c = collections.Counter(t for t,_ in r)
    print(c)
