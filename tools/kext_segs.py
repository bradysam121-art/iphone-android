import struct, sys
kc = open(sys.argv[1], 'rb').read()
kaddr = int(sys.argv[2], 16)
def segs(buf, off):
    ncmds = struct.unpack_from('<I', buf, off + 16)[0]
    p = off + 32
    out = []
    for _ in range(ncmds):
        cmd, size = struct.unpack_from('<II', buf, p)
        if cmd == 0x19:
            name = buf[p+8:p+24].rstrip(b'\0').decode()
            vm, vs, fo, fs = struct.unpack_from('<QQQQ', buf, p + 24)
            nsect = struct.unpack_from('<I', buf, p + 64)[0]
            secs = []
            for i in range(nsect):
                s = p + 72 + i * 80
                sn = buf[s:s+16].rstrip(b'\0').decode()
                sa, ss = struct.unpack_from('<QQ', buf, s + 32)
                secs.append((sn, sa, ss))
            out.append((name, vm, vs, fo, fs, secs))
        p += size
    return out
ks = segs(kc, 0)
def v2o(v):
    for n, vm, vs, fo, fs, _ in ks:
        if vm <= v < vm + fs:
            return fo + v - vm
for s in segs(kc, v2o(kaddr)):
    print(s[0], hex(s[1]), hex(s[2]))
    for sn, sa, ss in s[5]:
        print('   ', sn, hex(sa), hex(ss))
