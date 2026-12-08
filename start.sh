#!/bin/sh
P=${1:-android}
cd "$(dirname "$0")" || exit 1
. tools/host.sh
if [ -z "$IA_LOG" ]; then
  if [ "$P" = logs ]; then
    case "$(cat logs/last 2>/dev/null)" in *mini4) P=logs-mini4 ;; esac
  fi
  IA_LOG=logs/$(date +%Y%m%d-%H%M%S)-$P
  export IA_LOG
  mkdir -p "$IA_LOG"
  host_record "$IA_LOG/start.txt" sh start.sh "$P"
  sh tools/logpack.sh "$IA_LOG"
  exit
fi
. tools/env.sh
L=$IA_LOG
case "$P" in
  logs) M=linux ;;
  logs-mini4) M=linux-mini4 ;;
  android*) M=$P; echo "$P" > logs/last ;;
  *) M=$P ;;
esac
{
  date
  host_describe
  cksum "out/$M.macho" out/monitor-stub.macho
  host_usb_list
} > "$L/mac.txt" 2>&1
host_has_dfu || host_root env PALERA1N_BYPASS_PASSCODE_CHECK=1 ./palera1n -D || exit 1
cd remote_boot || exit 1
ls cache/RestoreDeviceTree_* >/dev/null 2>&1 || host_root ./remoteboot.sh prep || exit 1
host_unroot cache
host_root ./remoteboot.sh boot "../out/$M.macho" ../out/monitor-stub.macho
cd ..
case "$P" in
  logs*)
    echo "waiting for Linux"
    sh tools/getlogs.sh 240
    exit 0
    ;;
  android-x|android-mini4) T= ;;
  android*) T=1 ;;
  *) exit 0 ;;
esac
echo "waiting for Android"
S=$(date +%s)
i=0
U=
while [ $i -lt 120 ]; do
  sleep 5
  i=$((i + 1))
  H=$(python3 tools/ip8.py host 2>/dev/null)
  B=
  [ -n "$H" ] && B=$(sh tools/phone.sh 'echo B$(getprop sys.boot_completed)' 2>/dev/null | grep -o 'B1')
  echo "$(($(date +%s) - S))s usb=${H:+yes} boot=${B:+yes}" >> "$L/wait.txt"
  if [ -n "$H" ] && [ -z "$U" ]; then
    U=1
    echo "phone is on usb"
  fi
  if [ -n "$H" ] && [ $((i % 6)) = 0 ] && [ -z "$B" ]; then
    sh tools/getlogs.sh 5 quick >/dev/null 2>&1
  fi
  if [ -z "$H" ] && [ $((i % 6)) = 0 ]; then
    host_net_hint
  fi
  if [ -n "$B" ]; then
    if [ -z "$T" ] || sh tools/phone.sh 'test -x /data/ip8touch/hx-touchd && echo T$((1+1))' 2>/dev/null | grep -q T2; then
      echo "Android is ready"
    else
      sh steps/install-touch.sh && echo "touch installed"
    fi
    if [ -n "$T" ] && ! sh tools/phone.sh 'test -f /data/ip8cam/ispprobe.ko && echo C$((1+1))' 2>/dev/null | grep -q C2; then
      sh steps/install-camera.sh && echo "camera installed"
    fi
    if ! sh tools/phone.sh 'test -f /data/ip8bat/health && echo P$((1+1))' 2>/dev/null | grep -q P2; then
      sh steps/install-battery.sh && echo "battery installed"
    fi
    if [ -n "$T" ] && ! sh tools/phone.sh 'test -f /data/ip8gpu/lib/libgallium_dri.so && echo G$((1+1))' 2>/dev/null | grep -q G2; then
      sh steps/install-gpu.sh && echo "gpu installed"
    fi
    sleep 20
    sh tools/getlogs.sh 30
    exit 0
  fi
done
host_usb_list > "$L/usb-end.txt" 2>&1
if [ -n "$U" ]; then
  sh tools/getlogs.sh 30
fi
echo "Android did not start"
echo "to get the logs from the phone run: sh start.sh logs"
