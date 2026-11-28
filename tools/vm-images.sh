#!/bin/sh
set -e
rm -f out/odm.img out/metadata.img
mkfs.erofs -b 4096 --all-root -T 0 out/odm.img android/odm
[ $(stat -c %s out/odm.img) -le 520192 ]
truncate -s 520192 out/odm.img
sh tools/mkramdisk.sh out/init_boot.img out/vendor_boot.img android/ramdisk/fstab.iphone8 remote_boot/firmware/apple/pmp-t8015.bin out/ramdisk.gz
truncate -s 16M out/metadata.img
mkfs.ext4 -q -b 4096 -L metadata out/metadata.img
