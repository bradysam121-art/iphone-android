#!/bin/sh
# Step 1 on a Linux computer. It installs nothing by itself except the ipsw
# tool (into bin/) and the Rust target: it says which packages are missing.
set -e
cd "$(dirname "$0")/.."
. tools/env.sh
. tools/host.sh
[ "$HOST" = linux ] || { echo "this is the Linux setup; on a Mac run steps/1-setup-mac.sh"; exit 1; }
# the touch helper is an arm64 Linux program: a cross compiler with its C library unless this computer is arm64
if [ "$(uname -m)" = aarch64 ]; then XGCC=gcc; else XGCC=aarch64-linux-gnu-gcc; fi
M=
for t in git python3 make clang ld.lld llvm-objcopy irecovery lsusb xxd curl unzip zip perl rustup cargo \
         flex bison bc cpio lz4 gzip file mkfs.erofs mkfs.ext4 unpack_bootimg sgdisk $XGCC; do
  command -v $t >/dev/null 2>&1 || M="$M $t"
done
if [ -n "$M" ]; then
  echo "missing:$M"
  echo "Debian or Ubuntu: sudo apt-get install git python3 make clang lld llvm irecovery usbutils xxd curl unzip zip perl rustup"
  echo "    build-essential flex bison bc libssl-dev libelf-dev libusb-1.0-0-dev pkg-config cpio lz4 file erofs-utils e2fsprogs mkbootimg gdisk gcc-aarch64-linux-gnu libc6-dev-arm64-cross"
  exit 1
fi
if ! command -v ipsw >/dev/null 2>&1; then
  case "$(uname -m)" in
    x86_64) A=x86_64; S=aba04831dec476a08354fb317946e8f002d8d05e50eecbfa3a29a146ff34b3de ;;
    *) echo "install ipsw 3.1.752 or newer: https://github.com/blacktop/ipsw"; exit 1 ;;
  esac
  mkdir -p bin
  curl -fL -o bin/ipsw.tar.gz https://github.com/blacktop/ipsw/releases/download/v3.1.752/ipsw_3.1.752_linux_$A.tar.gz
  echo "$S  bin/ipsw.tar.gz" | sha256sum -c -
  tar xzf bin/ipsw.tar.gz -C bin ipsw
  rm bin/ipsw.tar.gz
  . tools/env.sh
fi
rustup default stable
rustup target add aarch64-unknown-none-softfloat
mkdir -p out apple
[ -d remote_boot ] || git clone https://github.com/HoolockLinux/remote_boot
git -C remote_boot -c url.https://github.com/.insteadOf=git@github.com: submodule update --init --recursive
(cd remote_boot && ./remoteboot.sh build && ./remoteboot.sh firmware)
echo "setup done"
