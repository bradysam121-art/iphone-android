#!/bin/sh
set -e
cd "$(dirname "$0")/../out"
SIZE=$(($1 * 512))
B=$((SIZE / 4096))
truncate -s "$SIZE" gpt.img
L=$(sudo losetup --show -f -b 4096 gpt.img)
sudo sgdisk -Z "$L" >/dev/null 2>&1 || true
sudo sgdisk -a 256 -n 1:0:+4M -c 1:misc -n 2:0:+16M -c 2:metadata -n 3:0:+8G -c 3:super -n 4:0:0 -c 4:userdata -t 1:8300 -t 2:8300 -t 3:8300 -t 4:8300 "$L"
sudo sgdisk -p "$L"
sudo losetup -d "$L"
dd if=gpt.img of=gpt-primary.bin bs=4096 count=6 status=none
dd if=gpt.img of=gpt-backup.bin bs=4096 skip=$((B - 5)) status=none
rm gpt.img
echo "backup lba $((B - 5))"
