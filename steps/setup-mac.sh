#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-ip8}
brew install lima git python3 make libirecovery llvm@22 lld@22 rustup blacktop/tap/ipsw
export PATH=/opt/homebrew/opt/rustup/bin:$PATH
rustup default stable
rustup target add aarch64-unknown-none-softfloat
mkdir -p out apple
if [ ! -x palera1n ]; then
  curl -L -o palera1n https://github.com/palera1n/palera1n/releases/download/v2.4/palera1n-macos-arm64
  chmod +x palera1n
fi
[ -d remote_boot ] || git clone https://github.com/HoolockLinux/remote_boot
git -C remote_boot -c url.https://github.com/.insteadOf=git@github.com: submodule update --init --recursive
(cd remote_boot && ./remoteboot.sh build && ./remoteboot.sh firmware)
limactl list -q | grep -qx "$VM" || limactl create --name="$VM" --tty=false tools/lima.yaml
limactl start "$VM"
limactl shell "$VM" sudo apt-get update
limactl shell "$VM" sudo DEBIAN_FRONTEND=noninteractive apt-get install -y build-essential clang lld llvm flex bison bc libssl-dev libelf-dev cpio lz4 mkbootimg gdisk erofs-utils e2fsprogs file git python3 curl
echo "setup done"
