#!/system/bin/sh
L=/data/ip8cam/libminigbm_gralloc.so
G=/apex/com.google.cf.gralloc/lib64/libminigbm_gralloc.so
[ -f $L ] || exit 0
[ "$(sha256sum $G | cut -c1-16)" = 15285e460212d11c ] || exit 0
chmod 644 $L
chcon u:object_r:same_process_hal_file:s0 $L
mount -o bind $L $G
