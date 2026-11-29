# iphone-android

Real Android 17 on old iPhones. It runs on the phone itself. It is not an emulator.

The phone boots with the checkm8 bootrom exploit. A Mac sends Linux and Android to the phone over the cable. iOS is replaced. Nothing is changed inside the phone hardware.

## Contents

- [Supported iPhones](#supported-iphones)
- [What works](#what-works)
- [Before you start](#before-you-start)
- [Install](#install)
- [Start Android](#start-android)
- [Help](#help)
- [Project layout](#project-layout)
- [How it works](#how-it-works)
- [Credits](#credits)
- [License](#license)

## Supported iPhones

| iPhone | Chip | Status | Notes |
| --- | --- | --- | --- |
| iPhone 8 | A11 | **Supported** | Tested on model A1905. |
| iPhone 8 Plus | A11 | **Supported** | Tested by the community. |
| iPhone X | A11 | **Experimental** | Boots to the Android logo but does not finish starting yet. |
| iPhone 7 | A10 | Possible | Not ported. |
| iPhone 7 Plus | A10 | Possible | Not ported. |
| iPhone 6s | A9 | Possible | Not ported. |
| iPhone 6s Plus | A9 | Possible | Not ported. |
| iPhone SE (1st generation) | A9 | Possible | Not ported. |
| iPhone 6 | A8 | Possible | Not ported. Low RAM. |
| iPhone 6 Plus | A8 | Possible | Not ported. Low RAM. |
| iPhone 5s | A7 | Possible | Not ported. Low RAM. |
| iPhone 5 | A6 | Possible | Not ported. Needs a 32-bit build of Android. |
| iPhone 5c | A6 | Possible | Not ported. Needs a 32-bit build of Android. |
| iPhone 4S | A5 | Possible | Not ported. Needs a 32-bit build of Android. Low RAM. |
| iPhone XS | A12 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone XS Max | A12 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone XR | A12 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 11 | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 11 Pro | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 11 Pro Max | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone SE (2nd generation) | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 12 | A14 | Not possible | No boot exploit works on it. |
| iPhone 12 mini | A14 | Not possible | No boot exploit works on it. |
| iPhone 12 Pro | A14 | Not possible | No boot exploit works on it. |
| iPhone 12 Pro Max | A14 | Not possible | No boot exploit works on it. |
| iPhone 13 | A15 | Not possible | No boot exploit works on it. |
| iPhone 13 mini | A15 | Not possible | No boot exploit works on it. |
| iPhone 13 Pro | A15 | Not possible | No boot exploit works on it. |
| iPhone 13 Pro Max | A15 | Not possible | No boot exploit works on it. |
| iPhone SE (3rd generation) | A15 | Not possible | No boot exploit works on it. |
| iPhone 14 | A15 | Not possible | No boot exploit works on it. |
| iPhone 14 Plus | A15 | Not possible | No boot exploit works on it. |
| iPhone 14 Pro | A16 | Not possible | No boot exploit works on it. |
| iPhone 14 Pro Max | A16 | Not possible | No boot exploit works on it. |
| iPhone 15 | A16 | Not possible | No boot exploit works on it. |
| iPhone 15 Plus | A16 | Not possible | No boot exploit works on it. |
| iPhone 15 Pro | A17 Pro | Not possible | No boot exploit works on it. |
| iPhone 15 Pro Max | A17 Pro | Not possible | No boot exploit works on it. |
| iPhone 16 | A18 | Not possible | No boot exploit works on it. |
| iPhone 16 Plus | A18 | Not possible | No boot exploit works on it. |
| iPhone 16e | A18 | Not possible | No boot exploit works on it. |
| iPhone 16 Pro | A18 Pro | Not possible | No boot exploit works on it. |
| iPhone 16 Pro Max | A18 Pro | Not possible | No boot exploit works on it. |
| iPhone 17 | A19 | Not possible | No boot exploit works on it. |
| iPhone Air | A19 Pro | Not possible | No boot exploit works on it. |
| iPhone 17 Pro | A19 Pro | Not possible | No boot exploit works on it. |
| iPhone 17 Pro Max | A19 Pro | Not possible | No boot exploit works on it. |

64-bit iPhones get Android 17. 32-bit iPhones need a 32-bit build of Android.

**Possible** means that a boot exploit works on the phone. **Not ported** means that this project does not support its chip yet.

## What works

These were checked on iPhone 8 and iPhone 8 Plus.

**Works**

- Touchscreen
- Wi-Fi
- Battery status and charging
- Volume buttons
- Apps and the web browser

**Does not work yet**

- Sound
- GPU acceleration. The CPU draws everything. So the phone is slow and gets warm.
- Screen brightness control
- Home button
- Bluetooth
- Calls and mobile data
- Camera

## Before you start

- **This erases iOS.** You can get iOS back later with a normal restore in Finder.
- The phone needs the Mac every time it turns on. You start Android from the Mac over the cable.
- You need a Mac with about 40 GB of free space. Apple Silicon and Intel both work. Intel is less tested.
- You need a Lightning cable. A USB-A cable through an adapter works best.

## Install

You do this only once.

How to read the steps:

- Every gray box is **one command**. Copy one box. Paste it into Terminal. Press Return.
- Wait until the command ends. Then do the next box.
- Some commands take a long time. That is normal.
- Every new Terminal window starts in your home folder. So the first command in a new window is always `cd ~/iphone-android`.
- If a command stops with an error run it again. If it stops again take a screenshot and open an issue.

Terminal is in Applications > Utilities > Terminal.

### Step 1. Prepare the Mac

About 30 minutes.

**1.1** Install Homebrew. Open [brew.sh](https://brew.sh) and follow it. At the end Homebrew shows **Next steps** with a few commands. Run them too. Without them the Mac does not find `brew`.

If Homebrew does not work on your Mac use MacPorts instead. Install it from [macports.org](https://www.macports.org/install.php). Step 1.4 then asks for your Mac password once.

**1.2** Download this project:

```
git clone https://github.com/lkjhgcffo/iphone-android ~/iphone-android
```

**1.3** Go into the project folder:

```
cd ~/iphone-android
```

**1.4** Install all tools:

```
sh steps/1-setup-mac.sh
```

It installs the tools and downloads palera1n and remote_boot. It also makes a small Linux computer inside the Mac. Its name is `iphone-android`. The build needs it.

**1.5** Open System Settings > Privacy & Security. Find **Allow accessories to connect**. Set it to **Always**.

### Step 2. Get the Apple files

About 5 minutes. These files belong to Apple so they are not in this project. The script takes them from the official iOS 16.7.16 files for iPhone 8 and iPhone 8 Plus and iPhone X.

```
sh steps/2-get-apple-files.sh
```

### Step 3. Build Linux and m1n1

About 20 to 60 minutes. On Intel Macs it can take longer. It is faster if other apps are closed.

```
sh steps/3-build.sh
```

### Step 4. Get Android

About 15 minutes. It downloads Android from Google (1.1 GB) and prepares it for the phone.

```
sh steps/4-get-android.sh
```

### Step 5. Install Android on the phone

**This erases iOS.**

You will use three Terminal windows. We call them A and B and C. A new window opens with Cmd+N.

**5.1 Window A.** Connect the phone to the Mac. Start a small Linux on the phone:

```
sh start.sh linux
```

Then put the phone in DFU mode. The terminal shows a timer:

1. Press Return when it asks.
2. Hold **side + volume down** together.
3. Then let go of **side**. Keep holding **volume down**.

The phone screen stays black in DFU mode. That is normal. The first time it also downloads some files from Apple.

If you see `DFU mode device disconnected` and then nothing happens: unplug the cable from the iPhone and plug it back in.

It worked when the phone screen shows text and stops.

**5.2 Window B.** Open a new window. This window gives the files to the phone. Leave it open until the end of step 5.

```
cd ~/iphone-android/out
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

**5.4 Window A.** Go back to window A. If it is still busy open a new window and type `cd ~/iphone-android` first. Type this but put your SIZE number instead of `SIZE`:

```
limactl shell iphone-android sh tools/mkgpt.sh SIZE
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

Done. You can close all windows.

> **Warning.** Only ever write to `nvme0n1` like above. Never write to `nvme0n2` up to `nvme0n7`. They hold the phone's own firmware.

## Start Android

Do this every time you want to use the phone.

```
cd ~/iphone-android
```

Then run the command for your iPhone:

| iPhone | Command |
| --- | --- |
| iPhone 8 | `sh start.sh` |
| iPhone 8 Plus | `sh start.sh android-plus` |
| iPhone X | `sh start.sh android-x` |

Then do the same DFU buttons as in step 5.1. The first start takes a few minutes because Android prepares its storage.

Keep Terminal open until it says `Android is ready` or `touch installed`. On iPhone 8 and 8 Plus the first start also sets up the touchscreen by itself.

### Touchscreen by hand

Only for iPhone 8 and 8 Plus. Usually you do not need this. Touch starts a few seconds after the lock screen shows.

If touch does not work after two minutes run this. Android must be running and the cable must be connected.

```
sh steps/install-touch.sh
```

Touch starts a few seconds later. You do not need to restart the phone.

## Help

| Problem | What to do |
| --- | --- |
| DFU never shows up | Try another cable. USB-A to Lightning through an adapter works best. Some cables do not work in DFU. |
| Finder says the iPhone needs an update or restore | Press **Cancel**. Never press Update or Restore unless you want iOS back. |
| Stuck after `DFU mode device disconnected` | Unplug the cable from the iPhone and plug it back in. |
| The screen shows a kernel panic | Take a photo and open an issue. |
| A script stopped with an error | Run the same command again. If it stops again open an issue with a screenshot. |
| Android does not finish starting | Start Linux with `sh start.sh linux`. Then run `sh tools/getlogs.sh`. It saves the Android logs to `out/logs.tgz`. Open an issue and attach that file. |

### Phone shell

While Android runs the phone gives the Mac a root shell over the cable. It does not work over Wi-Fi.

```
sh tools/phone.sh 'uptime'
```

## Project layout

| Folder | What is inside |
| --- | --- |
| `start.sh` | Starts Android or Linux on the phone |
| `steps/` | The install steps. Run them in order. |
| `boot/` | Boot settings and the m1n1 patch. Builds the files that the Mac sends to the phone. |
| `kernel/` | The Linux kernel patch and config |
| `android/` | Files added to Android: the `odm` partition and the boot fstab |
| `touch/` | `hx-touchd`. The touchscreen driver for iPhone 8 and 8 Plus. |
| `tools/` | Helper scripts used by the steps |

These folders are made by the steps. They are not part of the project: `apple/` (files from Apple) and `out/` (build results) and `m1n1/` and `remote_boot/`.

## How it works

1. checkm8 lets the Mac send its own code to the phone.
2. m1n1 starts Linux.
3. Linux (Orchard Linux plus the patch in this project) starts Android.
4. Android is the official Google Cuttlefish build 16968706 with a small `odm` part from this project.

## Credits

This project is built on the work of these projects:

- [Orchard Linux](https://github.com/OrchardLinux) for the Linux kernel and m1n1 for Apple A-series chips
- [Hoolock Linux](https://github.com/HoolockLinux) for remote_boot and the recovery ramdisk
- [palera1n](https://github.com/palera1n/palera1n) for checkm8
- [Android Open Source Project](https://source.android.com) for Android

## License

The kernel patch and `hx-touchd` are GPL-2.0 like the code they come from. Everything else here is GPL-2.0 too. Apple firmware is not included.
