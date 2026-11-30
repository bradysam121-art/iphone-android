#!/bin/sh
P=${1:-android}
cd "$(dirname "$0")" || exit 1
. tools/env.sh
ioreg -p IOUSB -w0 | grep -q "DFU Mode" || PALERA1N_BYPASS_PASSCODE_CHECK=1 ./palera1n -D || exit 1
cd remote_boot || exit 1
ls cache/RestoreDeviceTree_* >/dev/null 2>&1 || ./remoteboot.sh prep || exit 1
./remoteboot.sh boot "../out/$P.macho" ../out/monitor-stub.macho
cd ..
case "$P" in android-x|android-mini4) T= ;; android*) T=1 ;; *) exit 0 ;; esac
[ -x out/hx-touchd ] || exit 0
echo "waiting for Android"
i=0
while [ $i -lt 90 ]; do
  if sh tools/phone.sh 'echo B$(getprop sys.boot_completed)' 2>/dev/null | grep -q B1; then
    if [ -z "$T" ] || sh tools/phone.sh 'test -x /data/ip8touch/hx-touchd && echo T$((1+1))' 2>/dev/null | grep -q T2; then
      echo "Android is ready"
    else
      sh steps/install-touch.sh && echo "touch installed"
    fi
    exit 0
  fi
  sleep 5
  i=$((i + 1))
done
echo "Android did not answer"
