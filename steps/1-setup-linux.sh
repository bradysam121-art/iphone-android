#!/bin/sh
# Step 1 on a Linux computer, instead of steps/1-setup-mac.sh. There is no
# VM: steps 3 and 4 run their tools on this computer. This step installs no
# system packages: it names the missing ones and stops. It fetches the ipsw
# tool into bin/ and palera1n (each checked against its published SHA-256),
# adds the Rust target, and builds remote_boot as the Mac setup does.
# start.sh then runs palera1n and remote_boot through sudo: on Linux they
# need root for the phone's USB device.
set -e
cd "$(dirname "$0")/.."
. tools/env.sh
. tools/host.sh
[ "$HOST" = linux ] || { echo "this is the Linux setup; on a Mac run steps/1-setup-mac.sh"; exit 1; }

# the touch helper is a static arm64 Linux program: on any other processor
# it needs a cross compiler with its C library
if [ "$(uname -m)" = aarch64 ]; then X=; else X=aarch64-linux-gnu-; fi
M=
for t in git python3 make gcc clang ld.lld llvm-strip curl tar unzip xxd perl rustup pkg-config \
         flex bison bc cpio lz4 gzip file realpath truncate sha256sum sudo \
         mkfs.erofs mkfs.ext4 unpack_bootimg irecovery lsusb meson ninja ${X}gcc zip script ip nc; do
  command -v "$t" >/dev/null 2>&1 || M="$M $t"
done
for p in libusb-1.0 libelf openssl; do
  pkg-config --exists "$p" 2>/dev/null || M="$M $p(headers)"
done
# the GPU build (tools/build-mesa.sh) makes a Python venv and needs Meson 1.4 or newer
python3 -c 'import ensurepip, venv' 2>/dev/null || M="$M python3-venv"
if command -v meson >/dev/null 2>&1; then
  V=$(meson --version)
  [ "$(printf '1.4.0\n%s\n' "$V" | sort -V | head -1)" = 1.4.0 ] || M="$M meson>=1.4(found $V)"
fi
if command -v "${X}gcc" >/dev/null 2>&1; then
  printf 'int main(void){return 0;}\n' | "${X}gcc" -static -x c - -o /dev/null 2>/dev/null || M="$M ${X}libc(static)"
fi
if [ -n "$M" ]; then
  echo "missing:$M"
  echo "Debian 13 (the tested system):"
  echo "  sudo apt-get install git python3 make gcc clang lld llvm curl unzip xxd perl rustup pkg-config \\"
  echo "    flex bison bc libssl-dev libelf-dev libusb-1.0-0-dev cpio lz4 file e2fsprogs erofs-utils \\"
  echo "    mkbootimg irecovery usbutils meson ninja-build python3-venv netcat-openbsd sudo zip iproute2${X:+ gcc-aarch64-linux-gnu libc6-dev-arm64-cross}"
  echo "other distributions: the packages that provide the commands above (not tested)"
  exit 1
fi

if ! command -v ipsw >/dev/null 2>&1; then
  case "$(uname -m)" in
    x86_64) A=x86_64; S=aba04831dec476a08354fb317946e8f002d8d05e50eecbfa3a29a146ff34b3de ;;
    aarch64) A=arm64; S=306c20b31d7478b7154cd27209603fbd4fb0bab28025226fa946f66ac1a3376d ;;
    *) echo "install ipsw 3.1.752 or newer: https://github.com/blacktop/ipsw"; exit 1 ;;
  esac
  mkdir -p bin
  curl -fL -o bin/ipsw.tar.gz "https://github.com/blacktop/ipsw/releases/download/v3.1.752/ipsw_3.1.752_linux_$A.tar.gz"
  echo "$S  bin/ipsw.tar.gz" | sha256sum -c -
  tar xzf bin/ipsw.tar.gz -C bin ipsw
  rm bin/ipsw.tar.gz
fi
if [ ! -x palera1n ]; then
  case "$(uname -m)" in
    x86_64) P=palera1n-linux-x86_64; S=ea531df933c0c8edab25ecb8f43faedd010177484482bb3744eaa4cf1cd48658 ;;
    aarch64) P=palera1n-linux-arm64; S=0ddcc3e703709f9cf9a85eb7c598f7500e2028fc4c60f3085eecb0b2bcbb138b ;;
    *) echo "no palera1n for $(uname -m)"; exit 1 ;;
  esac
  curl -fL -o palera1n.part "https://github.com/palera1n/palera1n/releases/download/v2.4/$P"
  echo "$S  palera1n.part" | sha256sum -c -
  chmod +x palera1n.part
  mv palera1n.part palera1n
fi
# the GPU part of step 3 needs the Android NDK, which Google makes for x86_64 only
[ "$(uname -m)" = x86_64 ] || [ -n "$ANDROID_NDK" ] || echo "note: on $(uname -m) step 3 cannot build the GPU driver (no Android NDK for this computer)"
rustup default stable
rustup target add aarch64-unknown-none-softfloat
mkdir -p out apple
[ -d remote_boot ] || git clone https://github.com/HoolockLinux/remote_boot
git -C remote_boot -c url.https://github.com/.insteadOf=git@github.com: submodule update --init --recursive
(cd remote_boot && ./remoteboot.sh build && ./remoteboot.sh firmware)
echo "setup done"
