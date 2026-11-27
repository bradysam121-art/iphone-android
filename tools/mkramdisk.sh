#!/bin/sh
set -e
IB=$(realpath "$1")
VB=$(realpath "$2")
FSTAB=$(realpath "$3")
PMP=$(realpath "$4")
OUT=$(realpath -m "$5")
T=$(mktemp -d)
unpack_bootimg --boot_img "$IB" --out "$T/ib" >/dev/null
unpack_bootimg --boot_img "$VB" --out "$T/vb" >/dev/null
mkdir "$T/rd"
cd "$T/rd"
for r in "$T/vb/vendor_ramdisk00" "$T/ib/ramdisk"; do
  case "$(file -b "$r")" in
    *LZ4*) lz4 -dc "$r" ;;
    *gzip*) zcat "$r" ;;
    *) cat "$r" ;;
  esac | sudo cpio -idm 2>/dev/null
done
for f in first_stage_ramdisk/system/etc/fstab.cf.*; do sudo cp "$FSTAB" "$f"; done
sudo rm -rf lib/modules/*
sudo mkdir -p lib/firmware/apple first_stage_ramdisk/lib/firmware/apple vendor/firmware
sudo cp "$PMP" lib/firmware/apple/pmp-t8015.bin
sudo find . | sudo cpio -o -H newc 2>/dev/null | gzip -9 > "$OUT"
cd /
sudo rm -rf "$T"
ls -l "$OUT"
