#!/bin/sh
cd "$(dirname "$0")/.." || exit 1
[ -f out/odm.img ] || exit 0
T=$(mktemp -d)
G="python3 tools/ip8.py get"
D='for d in nvme0n1 asp0n1; do [ -b /dev/${d}p3 ] && break; done; '
$G "${D}dd if=/dev/\${d}p3 bs=4096 count=256" "$T/head.bin" || { rm -rf "$T"; exit 0; }
set -- $(python3 tools/odm-offset.py "$T/head.bin" 2>/dev/null)
O=$1
Z=$2
if [ -z "$O" ] || [ "$Z" -lt 520192 ]; then
  echo "odm: not found"
  rm -rf "$T"
  exit 0
fi
B=$((O / 4096))
$G "${D}dd if=/dev/\${d}p3 bs=4096 skip=$B count=127" "$T/odm.bin"
if cmp -s "$T/odm.bin" out/odm.img; then
  echo "odm: up to date"
  rm -rf "$T"
  exit 0
fi
python3 -c 'import sys
for f in sys.argv[1:]:
    b=open(f,"rb").read()
    assert len(b)==520192 and b[1024:1028]==bytes.fromhex("e2e1f5e0")' "$T/odm.bin" out/odm.img || { echo "odm: skipped"; rm -rf "$T"; exit 0; }
python3 tools/ip8.py put out/odm.img /tmp/odm.img >/dev/null
$G 'cat /tmp/odm.img' "$T/check.bin"
if cmp -s "$T/check.bin" out/odm.img; then
  $G "${D}dd if=/tmp/odm.img of=/dev/\${d}p3 bs=4096 seek=$B; sync; dd if=/dev/\${d}p3 bs=4096 skip=$B count=127" "$T/after.bin"
  cmp -s "$T/after.bin" out/odm.img && echo "odm: updated" || echo "odm: write failed"
else
  echo "odm: upload failed"
fi
rm -rf "$T"
