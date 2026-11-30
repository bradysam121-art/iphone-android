#!/system/bin/sh
case "$(cat /proc/device-tree/compatible)" in *d20*|*d21*) ;; *) exec sleep 2147483647 ;; esac
mount -t debugfs none /sys/kernel/debug 2>/dev/null
v=$(i2cget -fy 0 0x27 0x05)
i2cset -fy 0 0x27 0x05 $((v | 0x10)) b
echo "rBK3 01000205" > /sys/kernel/debug/ip8_smc
sleep 1
case "$(cat /proc/device-tree/compatible)" in
  *d21*) exec /data/ip8touch/hx-touchd C1F5E,3 /data/ip8touch/D21.mtprops /dev/block/nvme0n3 ;;
  *) exec /data/ip8touch/hx-touchd C1F5D,3 /data/ip8touch/D20.mtprops /dev/block/nvme0n3 ;;
esac
