#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-ip8}
B=$(brew --prefix)
brew install lima git python3 make libirecovery llvm@22 lld@22 rustup blacktop/tap/ipsw
[ "$(uname -m)" = arm64 ] || brew install qemu
export PATH=$B/opt/rustup/bin:$PATH
rustup default stable
rustup target add aarch64-unknown-none-softfloat
mkdir -p out apple
if [ ! -x palera1n ]; then
  if [ "$(uname -m)" = arm64 ]; then P=palera1n-macos-arm64; else P=palera1n-macos-x86_64; fi
  curl -L -o palera1n https://github.com/palera1n/palera1n/releases/download/v2.4/$P
  chmod +x palera1n
fi
[ -d remote_boot ] || git clone https://github.com/HoolockLinux/remote_boot
git -C remote_boot -c url.https://github.com/.insteadOf=git@github.com: submodule update --init --recursive
(cd remote_boot && ./remoteboot.sh build && ./remoteboot.sh firmware)
if ! limactl list -q | grep -qx "$VM"; then
  limactl create --name="$VM" --tty=false --cpus=$(sysctl -n hw.ncpu) --memory=$(( $(sysctl -n hw.memsize) / 2147483648 )) tools/lima.yaml
fi
limactl start "$VM"
limactl shell "$VM" sudo apt-get update
limactl shell "$VM" sudo DEBIAN_FRONTEND=noninteractive apt-get install -y build-essential clang lld llvm flex bison bc libssl-dev libelf-dev cpio lz4 mkbootimg gdisk erofs-utils e2fsprogs file git python3 curl
if [ "$(limactl shell "$VM" uname -m)" != aarch64 ]; then
  limactl shell "$VM" sudo DEBIAN_FRONTEND=noninteractive apt-get install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu
fi
echo "setup done"
