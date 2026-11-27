# Android 17 on iPhone 8

Real Android 17 running natively on an iPhone 8. Not an emulator.

> **Read this first**
> - Tested only on iPhone 8 GSM (A1905 / `iPhone10,4`). Other A11 phones need their own work.
> - **This erases iOS.** You can always go back to iOS later with a normal restore in Finder.
> - The phone boots from a Mac over a cable every time it is turned on. This is how checkm8 works and nobody can change that.
> - You need a Mac with Apple Silicon and about 40 GB of free space.

## What works

| Works | Does not work yet |
|---|---|
| Boot in about 30 seconds | Sound |
| Touchscreen | GPU (graphics are software rendered so it is slow) |
| Wi-Fi | Bluetooth |
| Battery and charging | Cellular and SIM |
| Brightness and thermal throttling | Camera |

## How it works (short version)

1. checkm8 lets the Mac send its own code to the phone.
2. m1n1 starts Linux.
3. The Linux kernel (Orchard Linux plus the patch in this repo) starts Android.
4. Android is the official Google Cuttlefish build with a small `odm` partition from this repo.

---

## Part 1. Set up the Mac

**1.1** Install [Homebrew](https://brew.sh) if you do not have it.

**1.2** Install the tools:

```
brew install lima git python3 make libirecovery llvm@22 lld@22 rustup blacktop/tap/ipsw
export PATH=/opt/homebrew/opt/rustup/bin:$PATH
rustup default stable
rustup target add aarch64-unknown-none-softfloat
```

**1.3** Get this repo. It will be your work folder:

```
git clone https://github.com/lkjhgcffo/iphone8-android ~/ip8
cd ~/ip8
mkdir -p out apple
```

**1.4** Download palera1n 2.4 for macOS arm64 from [the palera1n releases](https://github.com/palera1n/palera1n/releases). Rename it to `palera1n` and put it in `~/ip8`. Then run `chmod +x palera1n`.

**1.5** Get HoolockLinux remote_boot and build it:

```
git clone --recursive https://github.com/HoolockLinux/remote_boot ~/ip8/remote_boot
cd ~/ip8/remote_boot
./remoteboot.sh build
./remoteboot.sh firmware
cd ~/ip8
```

`firmware` puts `pmp-t8015.bin` into `remote_boot/firmware/apple`.

**1.6** Make the Linux build machine (Ubuntu in a VM). It shares the `~/ip8` folder with the Mac:

```
limactl create --name=ip8 tools/lima.yaml
limactl start ip8
limactl shell ip8 sudo apt-get update
limactl shell ip8 sudo apt-get install -y build-essential clang lld llvm flex bison bc libssl-dev libelf-dev cpio lz4 mkbootimg gdisk erofs-utils e2fsprogs file git python3
```

**1.7** In System Settings go to Privacy & Security. Find **Allow accessories to connect** and set it to **Always allow**. Set it back when you are done with the project.

---

## Part 2. Get the Apple files

These files belong to Apple so they are not in this repo. You pull them from Apple's own iOS 16.7.16 file for iPhone 8. `ipsw` downloads only the parts it needs.

```
cd ~/ip8/apple
U=https://updates.cdn-apple.com/2025FallFCS/fullrestores/122-77002/0281BFC6-38ED-485A-A8BE-8871861174B1/iPhone_4.7_P3_16.7.16_20H392_Restore.ipsw
ipsw extract --remote --kernel -o . $U
ipsw extract --remote --files --ranged --pattern C-4357 -o . $U
ipsw extract --remote --files --ranged --pattern 'firmware/multitouch|/multitouch/' -o . $U
```

**2.1** SmartIO firmware (from the iOS kernel):

```
KC=$(find . -name 'kernelcache.release.iPhone10,1_4' | head -1)
python3 ../tools/kext_sect.py $KC fffffff0053f0840 __DATA __firmware t8015-smartio.bin
```

**2.2** Touch firmware:

```
python3 ../tools/mkz2fw.py $(find . -name D20.mtprops | head -1) 'C1F5D,3' dfrmtfw-d20-c1f5d-3.bin
cp $(find . -name D20.mtprops | head -1) D20.mtprops
```

**2.3** Wi-Fi firmware. Rename the files like this:

```
W=$(dirname $(find . -name apollok.trx | head -1))
mkdir -p brcm
for b in apollok apolloe; do
  cp $W/$b.trx "brcm/brcmfmac4357-pcie.apple,$b.bin"
  cp $W/$b.clmb "brcm/brcmfmac4357-pcie.apple,$b.clm_blob"
  cp $W/$b.txcb "brcm/brcmfmac4357-pcie.apple,$b.txcap_blob"
done
cp $W/P-apollok_M-GINS_V-u__m-6.1.txt "brcm/brcmfmac4357-pcie.apple,apollok.txt"
mkdir -p apple && mv t8015-smartio.bin dfrmtfw-d20-c1f5d-3.bin apple/
cd ~/ip8
```

---

## Part 3. Build the kernel

Do this inside the VM. The kernel has to live in the VM home folder because the Mac file system ignores letter case and that breaks the kernel source.

```
cd ~/ip8
limactl shell ip8
```

Now you are in Linux in the same folder. Run:

```
W=$(pwd)
cd ~
git clone https://github.com/OrchardLinux/linux.git
cd linux
git checkout b182e732cf6a2b6771200a205a8675d57df1f3f3
git apply $W/kernel/orchard-linux.patch
cp $W/kernel/config .config
mkdir -p firmware && cp -r $W/apple/brcm $W/apple/apple firmware/
make LLVM=1 ARCH=arm64 olddefconfig
make LLVM=1 ARCH=arm64 -j8 Image.gz dtbs
cp arch/arm64/boot/Image.gz arch/arm64/boot/dts/apple/t8015-d20.dtb arch/arm64/boot/dts/apple/t8015-d201.dtb $W/out/
cd $W
```

It takes about 10 minutes.

---

## Part 4. Build m1n1

On the Mac (not in the VM):

```
cd ~/ip8
git clone https://github.com/OrchardLinux/m1n1.git m1n1
cd m1n1
git checkout 77d828dadeab3c5083a83fa0f70a5bdb02e663ea
git submodule update --init
git apply ../m1n1.patch
PATH=/opt/homebrew/opt/rustup/bin:$PATH make -j8 CHAINLOADING=1 USE_CLANG=1 ARCH=aarch64-none-elf TOOLCHAIN=/opt/homebrew/opt/llvm@22/bin/ LLDDIR=/opt/homebrew/opt/lld@22/bin/ build/m1n1-idevice.macho build/monitor-stub.macho
cp build/m1n1-idevice.macho build/monitor-stub.macho ../out/
cd ~/ip8
```

---

## Part 5. Get Android

**5.1** Open [ci.android.com](https://ci.android.com). Pick the branch `aosp-android-latest-release` and the target `aosp_cf_arm64_only_phone-userdebug`. Open build **16968706** and download the file that ends with `-img-16968706.zip`. Put it in `~/ip8/out` and unzip it there.

**5.2** Make the `odm` image and the ramdisk. In the VM:

```
cd ~/ip8
limactl shell ip8
mkfs.erofs -b 4096 --all-root -T 0 out/odm.img odm
truncate -s 520192 out/odm.img
sh tools/mkramdisk.sh out/init_boot.img out/vendor_boot.img ramdisk/fstab.iphone8 remote_boot/firmware/apple/pmp-t8015.bin out/ramdisk.gz
truncate -s 16M out/metadata.img
mkfs.ext4 -q -b 4096 -L metadata out/metadata.img
exit
```

**5.3** Make the Android system image (super) with our `odm` inside it. On the Mac:

```
cd ~/ip8
python3 tools/simg2img.py out/super.img out/super.raw
python3 tools/odm-offset.py out/super.raw
```

The last command prints two numbers. The first one is where `odm` starts. Use it here:

```
dd if=out/odm.img of=out/super.raw bs=4096 seek=$((FIRST_NUMBER / 4096)) conv=notrunc
```

(For build 16968706 the first number is `1466957824` so the seek is `358144`.)

---

## Part 6. Make the boot files

```
cd ~/ip8
curl -L -o out/rd.zip https://nightly.link/HoolockLinux/HoolockRD/workflows/build/master/initramfs.gz.zip
unzip -o out/rd.zip -d out
sh boot/mkpayload.sh
```

You get two files in `out`:
- `linux.macho` boots a small Linux shell. You need it only once to install Android.
- `android.macho` boots Android.

---

## Part 7. Install Android (only once)

**7.1 Get into DFU mode and boot Linux.** Connect the phone. Run:

```
cd ~/ip8
sh boot/boot.sh linux
```

Press Enter and follow the button timer in the terminal:
- hold **side + volume down** together
- then let go of **side** and keep holding **volume down**

The phone screen stays black in DFU mode. The first time it also downloads some files from Apple.

If you see `DFU mode device disconnected` and then nothing happens: unplug the cable from the iPhone and plug it back in.

When it works the phone shows text and ends with a shell. The Mac gets a new network connection to the phone. (This Linux step was tested with the Hoolock kernel. The kernel from this repo is built on it.)

**7.2 Share files with the phone.** In a new Terminal window:

```
cd ~/ip8/out
python3 -m http.server 8000 --bind 172.16.42.2
```

If it says the address is not available give your Mac the address `172.16.42.2` on the new USB network in System Settings and try again.

**7.3 Open the phone shell.** In another Terminal window:

```
nc 172.16.42.1 23
```

Type this on the phone and write down the number it prints:

```
cat /sys/block/nvme0n1/size
```

**7.4 Make the partitions.** In the VM (`cd ~/ip8 && limactl shell ip8`):

```
cd out
sh ../tools/mkgpt.sh NUMBER_FROM_THE_PHONE
exit
```

It prints `backup lba NUMBER`. Remember that number.

**7.5 Write everything to the phone.** Go back to the phone shell window and type these. **This erases iOS.** Use your own backup lba number in the second line:

```
wget -O /tmp/p.bin http://172.16.42.2:8000/gpt-primary.bin && wget -O /tmp/b.bin http://172.16.42.2:8000/gpt-backup.bin
dd if=/tmp/p.bin of=/dev/nvme0n1 bs=4096 count=6 conv=fsync && dd if=/tmp/b.bin of=/dev/nvme0n1 bs=4096 seek=BACKUP_LBA count=5 conv=fsync
blockdev --rereadpt /dev/nvme0n1
wget -O - http://172.16.42.2:8000/super.raw | dd of=/dev/nvme0n1p3 bs=1048576
wget -O /tmp/md.img http://172.16.42.2:8000/metadata.img && dd if=/tmp/md.img of=/dev/nvme0n1p2 bs=4096 conv=fsync
sync
```

Writing `super.raw` takes a few minutes. Only touch `nvme0n1`. Never write to `nvme0n2` up to `nvme0n7`. Those hold the phone's own firmware.

---

## Part 8. Boot Android

Every time you want to use the phone:

```
cd ~/ip8
sh boot/boot.sh
```

Do the same DFU buttons as before. The first boot takes longer because Android sets up its data partition.

---

## Part 9. Turn on the touchscreen (only once)

Touch needs a small helper program on the phone.

**9.1** Build it in the VM:

```
cd ~/ip8/hx-touchd
limactl shell ip8
curl -L https://github.com/michaelrsweet/mxml/releases/download/v3.1/mxml-3.1.tar.gz | tar xz
(cd mxml-3.1 && ./configure --disable-shared && make libmxml.a)
make CC=gcc AR=ar LDFLAGS="-static -Lmxml-3.1 -Lmtfw"
exit
```

**9.2** Copy it to the phone while Android is running:

```
cd ~/ip8
sh tools/phone.sh 'mkdir -p /data/ip8touch'
sh tools/push.sh hx-touchd/hx-touchd /data/ip8touch/hx-touchd
sh tools/push.sh apple/D20.mtprops /data/ip8touch/D20.mtprops
sh tools/phone.sh 'chmod 755 /data/ip8touch/hx-touchd'
```

Reboot the phone with `sh boot/boot.sh`. Touch starts by itself after that.

---

## Debug shell

The phone gives the Mac a USB network. There is a root shell on port 23 over that cable only. It is blocked on Wi-Fi.

```
sh tools/phone.sh 'uptime'
```

## Help

| Problem | Fix |
|---|---|
| DFU never shows up | Try another cable. USB-A to Lightning through an adapter works best. Some USB-C cables do not work in DFU. |
| Finder says the iPhone needs an update or restore | Press **Cancel**. Never press Update or Restore unless you want iOS back. |
| Stuck after `DFU mode device disconnected` | Unplug the cable from the iPhone and plug it back in. |
| Screen shows a kernel panic | Take a photo and open an issue. |

## Licenses

The kernel patch and `hx-touchd` are GPL-2.0 like the code they come from. Everything else here is GPL-2.0 too. Apple firmware is not included.
