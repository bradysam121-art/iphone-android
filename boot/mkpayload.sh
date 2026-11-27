#!/bin/sh
set -e
cd "$(dirname "$0")/../out"
D="t8015-d20.dtb t8015-d201.dtb t8015-d21.dtb t8015-d211.dtb"
printf 'chosen.bootargs=console=tty0 hl_rd=shell panic=0 loglevel=7\n' > linux-bootargs.txt
sed 's/androidboot.lcd_density=326/androidboot.lcd_density=401/' ../boot/bootargs.txt > bootargs-plus.txt
cat m1n1-idevice.macho linux-bootargs.txt $D Image.gz initramfs.gz > linux.macho
cat m1n1-idevice.macho ../boot/bootargs.txt $D Image.gz ramdisk.gz > android.macho
cat m1n1-idevice.macho bootargs-plus.txt $D Image.gz ramdisk.gz > android-plus.macho
ls -l linux.macho android.macho android-plus.macho
