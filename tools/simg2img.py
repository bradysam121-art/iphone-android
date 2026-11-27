import struct, sys

src, dst = sys.argv[1], sys.argv[2]
f = open(src, 'rb')
magic, major, minor, fhs, chs, blk, total_blks, total_chunks, csum = struct.unpack('<IHHHHIIII', f.read(28))
assert magic == 0xed26ff3a
f.seek(fhs)
o = open(dst, 'wb')
for _ in range(total_chunks):
    ctype, _r, csz, tsz = struct.unpack('<HHII', f.read(12))
    f.seek(chs - 12, 1)
    n = csz * blk
    if ctype == 0xCAC1:
        left = n
        while left:
            b = f.read(min(left, 1 << 22))
            o.write(b)
            left -= len(b)
    elif ctype == 0xCAC2:
        fill = f.read(4)
        if fill == b'\0\0\0\0':
            o.seek(n, 1)
        else:
            chunk = fill * (1 << 20)
            left = n
            while left:
                k = min(left, len(chunk))
                o.write(chunk[:k])
                left -= k
    elif ctype == 0xCAC3:
        o.seek(n, 1)
    elif ctype == 0xCAC4:
        f.read(4)
o.truncate(total_blks * blk)
o.close()
