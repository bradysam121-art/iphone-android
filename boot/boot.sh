#!/bin/sh
P=${1:-android}
cd "$(dirname "$0")/.." || exit 1
ioreg -p IOUSB -w0 | grep -q "DFU Mode" || PALERA1N_BYPASS_PASSCODE_CHECK=1 ./palera1n -D || exit 1
cd remote_boot || exit 1
ls cache/RestoreDeviceTree_* >/dev/null 2>&1 || ./remoteboot.sh prep || exit 1
./remoteboot.sh boot "../out/$P.macho" ../out/monitor-stub.macho
