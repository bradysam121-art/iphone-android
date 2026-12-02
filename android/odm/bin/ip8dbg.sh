#!/system/bin/sh
G=/config/usb_gadget/g9
mkdir -p $G
echo 0x1d6b > $G/idVendor
echo 0x0104 > $G/idProduct
mkdir -p $G/strings/0x409
echo IP8DBG > $G/strings/0x409/serialnumber
echo iPhone8 > $G/strings/0x409/manufacturer
echo Android-debug > $G/strings/0x409/product
mkdir -p $G/configs/c.1/strings/0x409
echo ncm > $G/configs/c.1/strings/0x409/configuration
mkdir -p $G/functions/ncm.usb0
echo 02:00:00:00:00:01 > $G/functions/ncm.usb0/dev_addr
echo 02:00:00:00:00:02 > $G/functions/ncm.usb0/host_addr
ln -s $G/functions/ncm.usb0 $G/configs/c.1/f1
(
L=
K=
C=
M=
n=0
while true; do
  [ -n "$(cat $G/UDC 2>/dev/null)" ] || ls /sys/class/udc 2>/dev/null | head -1 > $G/UDC
  if ip link show usb0 >/dev/null 2>&1; then
    ip link set usb0 down
    ip link set usb0 name ip8dbg
  fi
  ip link set ip8dbg up 2>/dev/null
  ip -6 addr add fe80::1/64 dev ip8dbg 2>/dev/null
  ip addr add 169.254.42.1/16 dev ip8dbg 2>/dev/null
  for t in iptables ip6tables; do
    for p in 23 2323; do
      $t -w -C INPUT -p tcp --dport $p ! -i ip8dbg -j DROP 2>/dev/null || $t -w -I INPUT 1 -p tcp --dport $p ! -i ip8dbg -j DROP 2>/dev/null
    done
    $t -w -C INPUT -i ip8dbg -j ACCEPT 2>/dev/null || $t -w -I INPUT 1 -i ip8dbg -j ACCEPT 2>/dev/null
    $t -w -C OUTPUT -o ip8dbg -j ACCEPT 2>/dev/null || $t -w -I OUTPUT 1 -o ip8dbg -j ACCEPT 2>/dev/null
  done
  ip rule show | grep -q "^99:" || ip rule add from all lookup main pref 99 2>/dev/null
  ip -6 rule show | grep -q "^99:" || ip -6 rule add from all lookup main pref 99 2>/dev/null
  if [ -z "$M" ] && mountpoint -q /metadata; then
    rm -rf /metadata/ip8.prev
    [ -d /metadata/ip8 ] && mv /metadata/ip8 /metadata/ip8.prev
    mkdir -p /metadata/ip8 && M=/metadata/ip8
  fi
  B=$(getprop sys.boot_completed)
  if [ -n "$M" ] && { [ $n -lt 40 ] || [ $((n % 20)) = 0 ]; } && { [ "$B" != 1 ] || [ $((n % 200)) = 0 ]; }; then
    dmesg 2>&1 | tail -c 1000000 > $M/kmsg.tmp && mv $M/kmsg.tmp $M/kmsg.txt
    logcat -d -b all -v threadtime 2>&1 | tail -c 1000000 > $M/logcat.tmp && mv $M/logcat.tmp $M/logcat.txt
    getprop > $M/props.txt 2>&1
  fi
  if mountpoint -q /data; then
    if [ -z "$L" ]; then
      rm -rf /data/ip8.prev
      [ -d /data/ip8 ] && mv /data/ip8 /data/ip8.prev
      mkdir -p /data/ip8
      L=1
    fi
    if [ $(stat -c %s /data/ip8/kmsg.txt 2>/dev/null || echo 0) -gt 32000000 ]; then
      kill $K 2>/dev/null
      mv /data/ip8/kmsg.txt /data/ip8/kmsg.old.txt
    fi
    kill -0 $K 2>/dev/null || { dmesg -w >> /data/ip8/kmsg.txt 2>&1 & K=$!; }
    kill -0 $C 2>/dev/null || { logcat -b all -v threadtime -f /data/ip8/logcat.txt -r 8192 -n 4 2>&1 & C=$!; }
    getprop > /data/ip8/props.txt 2>/dev/null
    [ $((n % 10)) = 0 ] && ps -A -o PID,PPID,S,%CPU,RSS,TIME,CMD > /data/ip8/ps.txt 2>&1
  fi
  S="$(cut -d' ' -f1 /proc/uptime) udc=$(cat $G/UDC 2>/dev/null) usb=$(cat /sys/class/udc/*/state 2>/dev/null) boot=$B zygote=$(getprop init.svc.zygote) sf=$(getprop init.svc.surfaceflinger) data=$(mountpoint -q /data && echo 1)"
  if [ -n "$M" ] && [ $(stat -c %s $M/state.txt 2>/dev/null || echo 0) -gt 500000 ]; then
    tail -c 200000 $M/state.txt > $M/state.tmp && mv $M/state.tmp $M/state.txt
  fi
  [ -n "$M" ] && [ $((n % 10)) = 0 -o "$B" != 1 ] && echo "$S" >> $M/state.txt
  [ -n "$L" ] && [ $((n % 10)) = 0 -o "$B" != 1 ] && echo "$S" >> /data/ip8/state.txt
  sync
  n=$((n + 1))
  sleep 3
done
) &
while true; do
  nc -L -p 23 /system/bin/sh -i
  sleep 1
done
