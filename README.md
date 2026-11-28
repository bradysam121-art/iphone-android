# Android 17 on iPhone 8

Real Android 17 on an iPhone 8. It runs on the phone itself. It is not an emulator.

> **Read this first**
> - Tested on iPhone 8 GSM. Model A1905.
> - iPhone 8 Plus support is new. It is not tested yet.
> - **This erases iOS.** You can get iOS back later with a normal restore in Finder.
> - The phone needs the Mac every time it turns on. You start Android from the Mac over the cable.
> - You need a Mac and about 40 GB of free space. Apple Silicon and Intel both work. Intel support is new and not fully tested.

## What works

- Touchscreen
- Wi-Fi
- Battery and charging
- Screen brightness
- Apps and the web browser

## What does not work yet

- Sound
- Fast graphics. There is no GPU driver so the CPU draws everything. That is why it is slow and gets warm.
- Bluetooth
- Calls and mobile data
- Camera

## How to use this guide

- Every gray box is **one command**.
- Copy one box. Paste it into Terminal. Press Return.
- Wait until the command ends. Then do the next box.
- Some commands take a long time. That is normal.
- Every new Terminal window starts in your home folder. So the first command in a new window is always `cd ~/ip8`.
- If something stops with an error take a screenshot and open an issue.

Terminal is in Applications > Utilities > Terminal.

---

## Step 1. Prepare the Mac

About 30 minutes. You do this only once.

**1.1** Install Homebrew. Open [brew.sh](https://brew.sh) and follow it. At the end Homebrew shows **Next steps** with a few commands. Run them too. Without them the Mac does not find `brew`.

If Homebrew does not work on your Mac use MacPorts instead. Install it from [macports.org](https://www.macports.org/install.php). Step 1.4 then asks for your Mac password once.

**1.2** Download this project:

```
git clone https://github.com/lkjhgcffo/iphone8-android ~/ip8
```

**1.3** Go into the project folder:

```
cd ~/ip8
```

**1.4** Install all tools:

```
sh steps/setup-mac.sh
```

It installs the tools and downloads palera1n and remote_boot. It also makes a small Linux computer inside the Mac. Its name is `ip8`. The build needs it.

**1.5** Open System Settings > Privacy & Security. Find **Allow accessories to connect**. Set it to **Always**.

---

## Step 2. Get the Apple files

About 3 minutes. These files belong to Apple so they are not in this project. The script takes them from the official iOS 16.7.16 files for iPhone 8 and iPhone 8 Plus.

```
sh steps/get-apple-files.sh
```

---

## Step 3. Build Linux and m1n1

About 20 to 60 minutes. On Intel Macs it can take longer. It is faster if other apps are closed.

```
sh steps/build.sh
```

---

## Step 4. Get Android

About 15 minutes. It downloads Android from Google (1.1 GB) and prepares it for the phone.

```
sh steps/get-android.sh
```

---

## Step 5. Install Android on the phone

You do this only once. **This erases iOS.**

You will use three Terminal windows. We call them A and B and C. A new window opens with Cmd+N.

**5.1 Window A.** Connect the phone to the Mac. Start a small Linux on the phone:

```
sh boot/boot.sh linux
```

Then put the phone in DFU mode. The terminal shows a timer:
- Press Return when it asks.
- Hold **side + volume down** together.
- Then let go of **side**. Keep holding **volume down**.

The phone screen stays black in DFU mode. That is normal. The first time it also downloads some files from Apple.

If you see `DFU mode device disconnected` and then nothing happens: unplug the cable from the iPhone and plug it back in.

It worked when the phone screen shows text and stops.

**5.2 Window B.** Open a new window. This window gives the files to the phone. Leave it open until the end of step 5.

```
cd ~/ip8/out
```

```
python3 -m http.server 8000 --bind 172.16.42.2
```

**5.3 Window C.** Open a new window. This window talks to the phone:

```
nc 172.16.42.1 23
```

From now on everything you type in window C runs on the phone. Type:

```
cat /sys/block/nvme0n1/size
```

It shows one number. Write it down. This is your **SIZE**.

**5.4 Window A.** Go back to window A. If it is still busy open a new window and type `cd ~/ip8` first. Type this but put your SIZE number instead of `SIZE`:

```
limactl shell ip8 sh tools/mkgpt.sh SIZE
```

The last line says `backup lba` and a number. Write that number down. This is your **LBA**.

**5.5 Window C.** Go back to window C. Type these one by one. In the fourth one put your LBA number instead of `LBA`.

```
wget -O /tmp/p.bin http://172.16.42.2:8000/gpt-primary.bin
```

```
wget -O /tmp/b.bin http://172.16.42.2:8000/gpt-backup.bin
```

```
dd if=/tmp/p.bin of=/dev/nvme0n1 bs=4096 count=6 conv=fsync
```

```
dd if=/tmp/b.bin of=/dev/nvme0n1 bs=4096 seek=LBA count=5 conv=fsync
```

```
blockdev --rereadpt /dev/nvme0n1
```

This one takes a few minutes:

```
wget -O - http://172.16.42.2:8000/super.raw | dd of=/dev/nvme0n1p3 bs=1048576
```

```
wget -O /tmp/md.img http://172.16.42.2:8000/metadata.img
```

```
dd if=/tmp/md.img of=/dev/nvme0n1p2 bs=4096 conv=fsync
```

```
sync
```

Done. You can close all windows. Only ever write to `nvme0n1` like above. Never write to `nvme0n2` up to `nvme0n7`. They hold the phone's own firmware.

---

## Step 6. Start Android

Do this every time you want to use the phone.

```
cd ~/ip8
```

```
sh boot/boot.sh
```

On iPhone 8 Plus use this one instead:

```
sh boot/boot.sh android-plus
```

Then do the same DFU buttons as in 5.1. The first start takes a few minutes because Android prepares its storage.

Keep Terminal open until it says `Android is ready` or `touch installed`. On the first start it sets up the touchscreen by itself.

---

## Step 7. Touchscreen by hand

Usually you do not need this. Step 6 sets up the touchscreen by itself. Touch starts a few seconds after the lock screen shows.

If touch does not work after two minutes do this. Android must be running and the cable must be connected.

```
cd ~/ip8
```

```
sh steps/install-touch.sh
```

Touch starts a few seconds later. You do not need to restart the phone. From now on touch works by itself.

---

## Help

- **DFU never shows up.** Try another cable. USB-A to Lightning through an adapter works best. Some cables do not work in DFU.
- **Finder says the iPhone needs an update or restore.** Press **Cancel**. Never press Update or Restore unless you want iOS back.
- **Stuck after `DFU mode device disconnected`.** Unplug the cable from the iPhone and plug it back in.
- **The screen shows a kernel panic.** Take a photo and open an issue.
- **A script stopped with an error.** Run the same command again. If it stops again open an issue with a screenshot.

## Phone shell

While Android runs the phone gives the Mac a root shell over the cable. It does not work over Wi-Fi.

```
sh tools/phone.sh 'uptime'
```

## How it works

1. checkm8 lets the Mac send its own code to the phone.
2. m1n1 starts Linux.
3. Linux (Orchard Linux plus the patch in this project) starts Android.
4. Android is the official Google Cuttlefish build 16968706 with a small `odm` part from this project.

## Licenses

The kernel patch and `hx-touchd` are GPL-2.0 like the code they come from. Everything else here is GPL-2.0 too. Apple firmware is not included.
