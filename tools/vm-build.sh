#!/bin/sh
set -e
W=$(pwd)
K=$HOME/linux
C=b182e732cf6a2b6771200a205a8675d57df1f3f3
if [ ! -d $K/.git ]; then
  git init -q $K
  git -C $K remote add origin https://github.com/OrchardLinux/linux.git
fi
cd $K
if [ "$(git rev-parse -q --verify HEAD)" != $C ]; then
  git fetch --depth 1 origin $C
  git checkout -q -f FETCH_HEAD
fi
git reset -q --hard
git clean -fdq
git apply $W/kernel/orchard-linux.patch
cp $W/kernel/config .config
rm -rf firmware
mkdir firmware
cp -r $W/apple/brcm $W/apple/apple firmware/
make LLVM=1 ARCH=arm64 olddefconfig
make LLVM=1 ARCH=arm64 -j$(nproc) Image.gz dtbs
cp arch/arm64/boot/Image.gz arch/arm64/boot/dts/apple/t8015-d20.dtb arch/arm64/boot/dts/apple/t8015-d201.dtb arch/arm64/boot/dts/apple/t8015-d21.dtb arch/arm64/boot/dts/apple/t8015-d211.dtb arch/arm64/boot/dts/apple/t8015-d22.dtb arch/arm64/boot/dts/apple/t8015-d221.dtb $W/out/
cd $W/touch
[ -d mxml-3.1 ] || curl -L https://github.com/michaelrsweet/mxml/releases/download/v3.1/mxml-3.1.tar.gz | tar xz
if [ "$(uname -m)" = aarch64 ]; then X=; else X=aarch64-linux-gnu-; fi
(cd mxml-3.1 && ./configure --disable-shared ${X:+--host=aarch64-linux-gnu} >/dev/null && make libmxml.a)
make CC=${X}gcc AR=${X}ar LDFLAGS="-static -Lmxml-3.1 -Lmtfw"
cp hx-touchd $W/out/
