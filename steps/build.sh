#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-ip8}
limactl shell "$VM" sh tools/vm-build.sh
[ -d m1n1 ] || git clone https://github.com/OrchardLinux/m1n1.git m1n1
cd m1n1
git checkout -q 77d828dadeab3c5083a83fa0f70a5bdb02e663ea
git submodule update --init
git reset -q --hard
git clean -fdq
git apply ../m1n1.patch
B=$(brew --prefix)
PATH=$B/opt/rustup/bin:$PATH make -j$(sysctl -n hw.ncpu) CHAINLOADING=1 USE_CLANG=1 ARCH=aarch64-none-elf TOOLCHAIN=$B/opt/llvm@22/bin/ LLDDIR=$B/opt/lld@22/bin/ build/m1n1-idevice.macho build/monitor-stub.macho
cp build/m1n1-idevice.macho build/monitor-stub.macho ../out/
cd ..
ls -l out/Image.gz out/t8015-d201.dtb out/hx-touchd out/m1n1-idevice.macho out/monitor-stub.macho
echo "build done"
