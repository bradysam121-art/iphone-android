#!/bin/sh
set -e
cd "$(dirname "$0")/../out"
printf 'chosen.bootargs=console=tty0 hl_rd=shell panic=0 loglevel=7\n' > linux-bootargs.txt
cat m1n1-idevice.macho linux-bootargs.txt t8015-d20.dtb t8015-d201.dtb Image.gz initramfs.gz > linux.macho
cat m1n1-idevice.macho ../boot/bootargs.txt t8015-d20.dtb t8015-d201.dtb Image.gz ramdisk.gz > android.macho
ls -l linux.macho android.macho
