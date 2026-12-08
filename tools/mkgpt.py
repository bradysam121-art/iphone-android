"""Writes the phone's partition table: the same bytes that sgdisk wrote on a
loop device with 4096-byte sectors, without root and without a loop device.

    python3 tools/mkgpt.py SIZE [--out DIR] [--guids-from GPT-PRIMARY.BIN]

SIZE is /sys/block/nvme0n1/size (512-byte units). Writes DIR/gpt-primary.bin
(blocks 0-5: protective MBR, header, entries) and DIR/gpt-backup.bin (the
last 5 blocks: entries, header), DIR being out/ by default, and prints
"backup lba N" last. The partitions, as sgdisk -a 256 made them:

    1 misc 4 MiB, 2 metadata 16 MiB, 3 super 8 GiB, 4 userdata the rest

all type 8300 (Linux filesystem), each starting on a 1 MiB boundary. A disk
too small to keep more than 1000 KiB for userdata after super is refused
(sgdisk put userdata into the gap before misc there).

The disk and partition GUIDs are random, as with sgdisk. --guids-from takes
them from an existing gpt-primary.bin instead, so that two tables can be
compared byte for byte.
"""
import os, struct, sys, uuid, zlib

BS = 4096                       # the phone's NVMe block size
NENT, ESZ = 128, 128            # partition entries and their size
EBLK = NENT * ESZ // BS         # blocks the entries take: 4
ALIGN = 256                     # sgdisk -a 256: 1 MiB
LINUX_FS = uuid.UUID('0fc63daf-8483-4772-8e79-3d69d8477de4')
PARTS = [('misc', 4 << 20), ('metadata', 16 << 20), ('super', 8 << 30), ('userdata', 0)]


def chs(lba):
    # sgdisk's LBA to CHS with 255 heads and 63 sectors a track; past the
    # 1024th cylinder FF FF FF
    if lba >= 255 * 63 * 1024:
        return b'\xff\xff\xff'
    c, r = divmod(lba, 255 * 63)
    h, s = divmod(r, 63)
    return bytes([h, (s + 1) | ((c >> 2) & 0xc0), c & 0xff])


def mbr(blocks):
    m = bytearray(BS)
    n = min(blocks - 1, 0xffffffff)
    m[446:462] = b'\x00' + chs(1) + b'\xee' + chs(blocks - 1) + struct.pack('<II', 1, n)
    m[510:512] = b'\x55\xaa'
    return bytes(m)


def header(cur, other, first, last, disk, ents_lba, ents_crc):
    h = struct.pack('<8sIIIIQQQQ16sQIII', b'EFI PART', 0x10000, 92, 0, 0, cur, other,
                    first, last, disk.bytes_le, ents_lba, NENT, ESZ, ents_crc)
    h = h[:16] + struct.pack('<I', zlib.crc32(h)) + h[20:]
    return h + bytes(BS - len(h))


def guids_from(path):
    with open(path, 'rb') as f:
        d = f.read(6 * BS)
    if len(d) < 6 * BS or d[BS:BS + 8] != b'EFI PART':
        sys.exit('%s: not a gpt-primary.bin' % path)
    disk = uuid.UUID(bytes_le=d[BS + 56:BS + 72])
    ents = d[2 * BS:]
    return disk, [uuid.UUID(bytes_le=ents[i * ESZ + 16:i * ESZ + 32]) for i in range(len(PARTS))]


def main(argv):
    if not argv or not argv[0].isdigit():
        sys.exit('usage: mkgpt.py SIZE [--out DIR] [--guids-from GPT-PRIMARY.BIN]')
    blocks, tail = divmod(int(argv[0]) * 512, BS)
    out = argv[argv.index('--out') + 1] if '--out' in argv else \
        os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'out')
    if '--guids-from' in argv:
        disk, pg = guids_from(argv[argv.index('--guids-from') + 1])
    else:
        disk, pg = uuid.uuid4(), [uuid.uuid4() for _ in PARTS]

    first = 2 + EBLK                    # 6
    last = blocks - EBLK - 2            # the last block a partition may use
    back_ents = blocks - 1 - EBLK       # the backup entries, then the header
    ents = bytearray(NENT * ESZ)
    rows = []
    start = first
    for i, (name, size) in enumerate(PARTS):
        start = -(-start // ALIGN) * ALIGN
        end = start + size // BS - 1 if size else last
        # userdata must have the space at the end of the disk, and more of it
        # than the 1000 KiB gap before misc: on a smaller disk sgdisk put
        # userdata into that gap; this refuses instead
        if end > last or (not size and end - start + 1 <= ALIGN - first):
            sys.exit('the disk is too small: %d blocks of 4096 bytes' % blocks)
        ents[i * ESZ:(i + 1) * ESZ] = struct.pack('<16s16sQQQ72s', LINUX_FS.bytes_le, pg[i].bytes_le,
                                                  start, end, 0, name.encode('utf-16-le'))
        rows.append((i + 1, start, end, name))
        start = end + 1
    ents = bytes(ents)
    crc = zlib.crc32(ents)

    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, 'gpt-primary.bin'), 'wb') as f:
        f.write(mbr(blocks) + header(1, blocks - 1, first, last, disk, 2, crc) + ents)
    with open(os.path.join(out, 'gpt-backup.bin'), 'wb') as f:
        # and, as dd copied it from the image, the part of a block after the
        # last whole one when SIZE is not a multiple of 8 (zeros, unused)
        f.write(ents + header(blocks - 1, 1, first, last, disk, back_ents, crc) + bytes(tail))

    print('disk: %d blocks of 4096 bytes, GUID %s' % (blocks, str(disk).upper()))
    print('Number  Start (block)    End (block)  Size        Code  Name')
    for n, s, e, name in rows:
        print('%4d  %14d  %14d  %8.1f MiB  8300  %s' % (n, s, e, (e - s + 1) * BS / 2**20, name))
    print('backup lba %d' % (blocks - 5))


if __name__ == '__main__':
    main(sys.argv[1:])
