#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-iphone-android}
xattr -cr android/odm 2>/dev/null || true
limactl start "$VM" >/dev/null 2>&1 || true
limactl shell "$VM" sh tools/vm-images.sh
sh boot/mkpayload.sh
echo "update done"
