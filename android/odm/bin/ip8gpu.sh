#!/system/bin/sh
D=/data/ip8gpu
[ -f $D/powervr-t8015.ko ] || exit 0
[ "$(getprop ro.hardware.egl)" = mesa ] || exit 0
P=/sys/module/firmware_class/parameters/path
O=$(cat $P)
echo -n $D/fw/ > $P
insmod $D/powervr-t8015.ko apple_enable=1
echo -n "$O" > $P
[ -c /dev/dri/renderD128 ] || exit 0
rm -rf $D/egl
mkdir $D/egl
cp -a /vendor/lib64/egl/. $D/egl/
cp $D/lib/*.so $D/egl/
chmod 755 $D/egl
chmod 644 $D/egl/*
chcon -R u:object_r:same_process_hal_file:s0 $D/egl
mount -o bind $D/egl /vendor/lib64/egl
setprop debug.renderengine.backend skiaglthreaded
setprop debug.hwui.renderer skiagl
