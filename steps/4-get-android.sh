#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-iphone-android}
. tools/host.sh
Z=out/cf-16968706.zip
if [ ! -f $Z ]; then
  P=https://ci.android.com/builds/submitted/16968706/aosp_cf_arm64_only_phone-userdebug/latest/aosp_cf_arm64_only_phone-img-16968706.zip
  U=$(curl -sL "$P" | grep -o 'https://storage.googleapis.com[^"]*' | head -1 | sed 's/\\u0026/\&/g')
  curl -L -o $Z.part "$U"
  mv $Z.part $Z
fi
unzip -o $Z super.img init_boot.img vendor_boot.img -d out
vm_run sh tools/vm-images.sh
python3 tools/simg2img.py out/super.img out/super.raw
O=$(python3 tools/odm-offset.py out/super.raw | awk '{print $1}')
dd if=out/odm.img of=out/super.raw bs=4096 seek=$((O / 4096)) conv=notrunc
curl -L -o out/rd.zip https://nightly.link/HoolockLinux/HoolockRD/workflows/build/master/initramfs.gz.zip
unzip -o out/rd.zip -d out
sh boot/mkpayload.sh
echo "android done"
