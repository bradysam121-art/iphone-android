#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-iphone-android}
. tools/env.sh
. tools/host.sh
vm_run sh tools/vm-build.sh
[ -d m1n1 ] || git clone https://github.com/OrchardLinux/m1n1.git m1n1
cd m1n1
git checkout -q 77d828dadeab3c5083a83fa0f70a5bdb02e663ea
git submodule update --init
git reset -q --hard
git clean -fdq
git apply ../boot/m1n1.patch
make -j$(host_ncpu) CHAINLOADING=1 USE_CLANG=1 ARCH=aarch64-none-elf TOOLCHAIN=$LLVM LLDDIR=$LLD build/m1n1-idevice.macho build/monitor-stub.macho
cp build/m1n1-idevice.macho build/monitor-stub.macho ../out/
cd ..
sh tools/build-mesa.sh
ls -l out/Image.gz out/t8015-d201.dtb out/ispprobe.ko out/powervr-t8015.ko out/mesa/libgallium_dri.so out/hx-touchd out/m1n1-idevice.macho out/monitor-stub.macho
echo "build done"
