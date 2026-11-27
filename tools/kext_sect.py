import struct, sys, hashlib
kc = open(sys.argv[1], 'rb').read()
kaddr = int(sys.argv[2], 16); segname, sectname, out = sys.argv[3], sys.argv[4], sys.argv[5]
def segs(off):
    ncmds = struct.unpack_from('<I', kc, off + 16)[0]; p = off + 32; r = []
    for _ in range(ncmds):
        cmd, size = struct.unpack_from('<II', kc, p)
        if cmd == 0x19:
            name = kc[p+8:p+24].rstrip(b'\0').decode()
            vm, vs, fo, fs = struct.unpack_from('<QQQQ', kc, p + 24)
            nsect = struct.unpack_from('<I', kc, p + 64)[0]
            for i in range(nsect):
                s = p + 72 + i * 80
                r.append((name, kc[s:s+16].rstrip(b'\0').decode(), *struct.unpack_from('<QQ', kc, s + 32)))
            r.append((name, None, vm, fs, fo))
        p += size
    return r
top = [x for x in segs(0) if x[1] is None]
def v2o(v):
    for name, _, vm, fs, fo in top:
        if vm <= v < vm + fs: return fo + v - vm
for seg, sect, addr, size in [x[:4] for x in segs(v2o(kaddr)) if x[1] is not None]:
    if seg == segname and sect == sectname:
        data = kc[v2o(addr):v2o(addr) + size]
        open(out, 'wb').write(data)
        print(hex(addr), size, hashlib.sha256(data).hexdigest(), data[:16].hex())
