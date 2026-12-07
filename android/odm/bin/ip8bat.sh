#!/system/bin/sh
L=/data/ip8bat/health
H=/apex/com.google.cf.health/bin/hw/android.hardware.health-service.cuttlefish
[ -f $L ] || exit 0
[ "$(sha256sum $H | cut -c1-16)" = 50b0b857d9a39916 ] || exit 0
chmod 755 $L
chcon u:object_r:hal_health_default_exec:s0 $L
mount -o bind $L $H
