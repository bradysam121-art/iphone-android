import struct, sys

src = sys.argv[1]
name = sys.argv[2] if len(sys.argv) > 2 else "odm_a"
f = open(src, "rb")
head = f.read(28)
if struct.unpack_from("<I", head, 0)[0] == 0xED26FF3A:
    magic, major, minor, fhs, chs, blk, tb, tc, cs = struct.unpack("<IHHHHIIII", head)
    f.seek(fhs)
    data = b""
    while len(data) < (1 << 20):
        ctype, _, csz, _ = struct.unpack("<HHII", f.read(12))
        f.seek(chs - 12, 1)
        n = csz * blk
        if ctype == 0xCAC1:
            data += f.read(n)
        elif ctype == 0xCAC2:
            data += f.read(4) * (n // 4)
        elif ctype == 0xCAC3:
            data += b"\0" * n
        else:
            f.read(4)
else:
    f.seek(0)
    data = f.read(1 << 20)
g = data[4096:8192]
assert struct.unpack_from("<I", g, 0)[0] == 0x616C4467
mms = struct.unpack_from("<I", g, 40)[0]
h = data[4096 * 3:4096 * 3 + mms]
hs = struct.unpack_from("<I", h, 8)[0]
ts = struct.unpack_from("<I", h, 76)[0]
t = h[hs:hs + ts]
po, pn, psz = struct.unpack_from("<III", h, 80)
eo, en, esz = struct.unpack_from("<III", h, 92)
for i in range(pn):
    p = t[po + i * psz:po + (i + 1) * psz]
    if p[:36].split(b"\0")[0].decode() != name:
        continue
    fe, ne = struct.unpack_from("<II", p, 40)
    assert ne == 1
    ns, tt, td = struct.unpack_from("<QIQ", t, eo + fe * esz)
    print(td * 512, ns * 512)
    sys.exit(0)
sys.exit("not found")
