#!/system/bin/sh
F=/data/ip8frp.img
[ -f $F ] || dd if=/dev/zero of=$F bs=1048576 count=1
L=$(losetup -f -s $F)
chown system:system $L
chmod 0660 $L
ln -sf $L /dev/block/by-name/frp
