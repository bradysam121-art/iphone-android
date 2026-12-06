#!/bin/sh
set -e
cd "$(dirname "$0")/.."
mkdir -p out/cam
python3 tools/ip8.py get 'cat /proc/device-tree/compatible' out/cam/compatible
case "$(tr '\0' ' ' < out/cam/compatible)" in
  *d21*) F=apple/isp-t8015-d21.bin ;;
  *) F=apple/isp-t8015-d20.bin ;;
esac
A=/apex/com.google.emulated.camera.provider.hal/lib64
python3 tools/ip8.py get "cat $A/camera.device-external-impl.so" out/cam/hal-orig.so
python3 tools/ip8.py get "cat $A/android.hardware.camera.provider-V1-external-impl.so" out/cam/provider-orig.so
python3 tools/ip8.py get 'cat /apex/com.google.cf.gralloc/lib64/libminigbm_gralloc.so' out/cam/gbm-orig.so
python3 tools/binpatch.py apply out/cam/hal-orig.so camera/patches/camera-hal.txt out/cam/camera-hal.so
python3 tools/binpatch.py apply out/cam/provider-orig.so camera/patches/camera-provider.txt out/cam/camera-provider.so
python3 tools/binpatch.py apply out/cam/gbm-orig.so camera/patches/minigbm.txt out/cam/libminigbm_gralloc.so
sh tools/phone.sh 'mkdir -p /data/ip8cam'
sh tools/push.sh out/ispprobe.ko /data/ip8cam/ispprobe.ko
sh tools/push.sh $F /data/ip8cam/isp-t8015.bin
sh tools/push.sh camera/external_camera_config.xml /data/ip8cam/external_camera_config.xml
sh tools/push.sh out/cam/camera-hal.so /data/ip8cam/camera-hal.so
sh tools/push.sh out/cam/camera-provider.so /data/ip8cam/camera-provider.so
sh tools/push.sh out/cam/libminigbm_gralloc.so /data/ip8cam/libminigbm_gralloc.so
sh tools/phone.sh 'chmod 644 /data/ip8cam/*; ls -l /data/ip8cam'
echo "restart Android to turn on the camera"
