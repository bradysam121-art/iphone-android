# Android 17 on iPhone 8

Tested only on iPhone 8 GSM (D201 / iPhone10,4). Other A11 phones need their own device tree and touch setup.

This wipes iOS. The phone boots tethered from a Mac every time.

## Status

Works: boot in about 30 seconds. Touch. Wi-Fi. Battery. Thermal throttling.
Not working: sound (speaker path is still being worked on). GPU (software rendering). Bluetooth. Cellular. Camera.

## Kernel

Base: github.com/OrchardLinux/linux at b182e732.

```
git apply kernel/orchard-linux.patch
cp kernel/config .config
make LLVM=1 ARCH=arm64 olddefconfig
make LLVM=1 ARCH=arm64 Image.gz dtbs
```

The config builds these files into the kernel. Put them in a folder called `firmware` next to the kernel tree root or change CONFIG_EXTRA_FIRMWARE_DIR.

- `brcm/brcmfmac4357-pcie.apple,apollok.*` and `apolloe.*` (bin clm_blob txcap_blob txt). Take them from the Wi-Fi firmware of an iOS 16 IPSW for your phone. The txt is the apollok NVRAM file.
- `apple/t8015-smartio.bin`. This is `__DATA.__firmware` of the kext com.apple.driver.AppleT8015SmartIO in the iOS kernelcache. `tools/kext_sect.py` extracts it.
- `apple/dfrmtfw-d20-c1f5d-3.bin`. Touch firmware made from D20.mtprops with `tools/mkz2fw.py`.

## m1n1

Base: github.com/OrchardLinux/m1n1 at 77d828d. Apply `m1n1.patch`. Build the idevice target. It also makes monitor-stub.macho.

## Android

Cuttlefish from ci.android.com. Branch aosp-android-latest-release. Target aosp_cf_arm64_only_phone-userdebug. Build 16968706 was used.

- super.img: unsparse it. Replace odm_a with an EROFS image of the `odm` folder (`mkfs.erofs -b 4096 --all-root -T 0`).
- Ramdisk: init_boot and vendor_boot ramdisks of the same build in one cpio. Use `ramdisk/fstab.iphone8` as the fstab. Compress it as a single gzip stream.

Disk layout on nvme0n1 (4K sectors): misc 4 MB. metadata 16 MB (ext4). super 8 GB. userdata takes the rest and Android formats it.

Touch needs a userspace loader. Build `hx-touchd` statically against mxml 3.1. Put it and D20.mtprops in /data/ip8touch on the phone. The odm init starts it.

## Boot

```
cd boot
sh mkpayload.sh
sh boot.sh
```

boot.sh uses palera1n for DFU and HoolockLinux remote_boot. Some cables do not work in DFU mode. Try another cable if DFU never shows up.

## Debug

The odm starts a USB network on the Lightning port. Root shell with no password on port 23. It is blocked on every other interface. Connect with `nc 169.254.42.1 23` or `nc -6 fe80::1%<usb interface> 23`.
