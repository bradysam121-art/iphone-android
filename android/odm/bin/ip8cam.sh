#!/system/bin/sh
D=/data/ip8cam
[ -f $D/ispprobe.ko ] && [ -f $D/isp-t8015.bin ] || exit 0
if [ -f $D/external_camera_config.xml ]; then
  rm -rf $D/vetc
  cp -a /vendor/etc $D/vetc
  cp $D/external_camera_config.xml $D/vetc/
  chmod 644 $D/vetc/external_camera_config.xml
  chcon u:object_r:vendor_configs_file:s0 $D/vetc/external_camera_config.xml
  mount -o bind $D/vetc /vendor/etc
fi
P=/sys/module/firmware_class/parameters/path
O=$(cat $P)
echo -n $D/ > $P
insmod $D/ispprobe.ko step=8 cam=2 v4l2=1 vflip=1 extramask=0x10
echo -n "$O" > $P
A=/apex/com.google.emulated.camera.provider.hal/lib64
L=$A/camera.device-external-impl.so
P=$A/android.hardware.camera.provider-V1-external-impl.so
if [ -f $D/camera-hal.so ] && [ "$(sha256sum $L | cut -c1-16)" = 3d76aec205f9103c ]; then
  chcon u:object_r:vendor_file:s0 $D/camera-hal.so
  mount -o bind $D/camera-hal.so $L
fi
if [ -f $D/camera-provider.so ] && [ "$(sha256sum $P | cut -c1-16)" = 25bf5c4ea773dcde ]; then
  chcon u:object_r:vendor_file:s0 $D/camera-provider.so
  mount -o bind $D/camera-provider.so $P
fi
echo 4 > /proc/sys/kernel/printk
chmod 666 /sys/module/ispprobe/parameters/torch /sys/module/ispprobe/parameters/torch_ma /sys/module/ispprobe/parameters/torch_level
stop vendor.camera.provider-ext
start vendor.camera.provider-ext
sleep 3
stop cameraserver
start cameraserver
sleep 5
kill $(pidof com.android.systemui)
