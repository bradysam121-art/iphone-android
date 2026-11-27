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
echo 230100000.usbdev > $G/UDC
sleep 2
ip link set usb0 down
ip link set usb0 name ip8dbg
(
L=
K=
C=
while true; do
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
  if mountpoint -q /data; then
    if [ -z "$L" ]; then
      rm -rf /data/ip8.prev
      [ -d /data/ip8 ] && mv /data/ip8 /data/ip8.prev
      mkdir -p /data/ip8
      L=1
    fi
    kill -0 $K 2>/dev/null || { dmesg -w >> /data/ip8/kmsg.txt 2>&1 & K=$!; }
    kill -0 $C 2>/dev/null || { logcat -b all -v threadtime >> /data/ip8/logcat.txt 2>&1 & C=$!; }
    getprop > /data/ip8/props.txt 2>/dev/null
    sync
  fi
  sleep 3
done
) &
while true; do
  nc -L -p 23 /system/bin/sh -i
  sleep 1
done
