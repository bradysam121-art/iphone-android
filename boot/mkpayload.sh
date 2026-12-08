#!/bin/sh
set -e
cd "$(dirname "$0")/../out"
D="t8015-d20.dtb t8015-d201.dtb t8015-d21.dtb t8015-d211.dtb t8015-d22.dtb t8015-d221.dtb"
printf 'chosen.bootargs=console=tty0 hl_rd=shell panic=0 loglevel=7\n' > linux-bootargs.txt
sed 's/androidboot.lcd_density=326/androidboot.lcd_density=401/' ../boot/bootargs.txt > bootargs-plus.txt
sed 's/androidboot.lcd_density=326/androidboot.lcd_density=458/' ../boot/bootargs.txt > bootargs-x.txt
sed -e 's/androidboot.lcd_density=326/androidboot.lcd_density=320/' -e 's|soc/259cc0000.nvme|soc/208040000.block|' ../boot/bootargs.txt > bootargs-mini4.txt
cat m1n1-idevice.macho linux-bootargs.txt $D Image.gz initramfs.gz > linux.macho
cat m1n1-idevice.macho ../boot/bootargs.txt $D Image.gz ramdisk.gz > android.macho
cat m1n1-idevice.macho bootargs-plus.txt $D Image.gz ramdisk.gz > android-plus.macho
cat m1n1-idevice.macho bootargs-x.txt $D Image.gz ramdisk.gz > android-x.macho
sed -e 's/androidboot.hardware.egl=angle/androidboot.hardware.egl=mesa/' -e 's/androidboot.opengles.version=196609/androidboot.opengles.version=196608/' -e 's/loglevel=7 /loglevel=7 cma=128M /' ../boot/bootargs.txt > bootargs-gpu.txt
sed 's/androidboot.lcd_density=326/androidboot.lcd_density=401/' bootargs-gpu.txt > bootargs-plus-gpu.txt
cat m1n1-idevice.macho bootargs-gpu.txt $D Image.gz ramdisk.gz > android-gpu.macho
cat m1n1-idevice.macho bootargs-plus-gpu.txt $D Image.gz ramdisk.gz > android-plus-gpu.macho
cat m1n1-idevice.macho linux-bootargs.txt t7000-j96.dtb t7000-j97.dtb Image-4k.gz initramfs.gz > linux-mini4.macho
cat m1n1-idevice.macho bootargs-mini4.txt t7000-j96.dtb t7000-j97.dtb Image-4k.gz ramdisk.gz > android-mini4.macho
ls -l linux.macho android.macho android-plus.macho android-gpu.macho android-plus-gpu.macho android-x.macho linux-mini4.macho android-mini4.macho
