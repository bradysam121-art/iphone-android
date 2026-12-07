#!/bin/sh
set -e
cd "$(dirname "$0")/.."
VM=${VM:-iphone-android}
. tools/host.sh
host_clear_attrs android/odm
vm_start >/dev/null 2>&1 || true
vm_run sh tools/vm-images.sh
sh boot/mkpayload.sh
echo "update done"
