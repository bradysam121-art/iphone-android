#!/bin/sh
set -e
cd "$(dirname "$0")/.."
if [ ! -f apple/apple/gfx-t8015.bin ]; then
  KC=$(find apple/ipsw -name 'kernelcache.release.iPhone10,1_4' | head -1)
  python3 tools/kext_sect.py "$KC" fffffff005032040 __TEXT __const out/gfx.raw
  tail -c +10 out/gfx.raw > apple/apple/gfx-t8015.bin
fi
sh tools/phone.sh 'mkdir -p /data/ip8gpu/lib /data/ip8gpu/fw/apple'
sh tools/push.sh out/powervr-t8015.ko /data/ip8gpu/powervr-t8015.ko
sh tools/push.sh apple/apple/gfx-t8015.bin /data/ip8gpu/fw/apple/gfx-t8015.bin
for f in libEGL_mesa.so libGLESv1_CM_mesa.so libGLESv2_mesa.so libgallium_dri.so; do
  sh tools/push.sh out/mesa/$f /data/ip8gpu/lib/$f
done
sh tools/phone.sh 'chmod 644 /data/ip8gpu/powervr-t8015.ko /data/ip8gpu/fw/apple/* /data/ip8gpu/lib/*; ls -l /data/ip8gpu/lib'
echo "start with android-gpu (8 Plus: android-plus-gpu) to turn on the GPU"
