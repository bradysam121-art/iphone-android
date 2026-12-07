# iphone-android

Real Android 17 on old iPhones. It runs on the phone itself. It is not an emulator.

<img src="docs/iphone8.jpg" alt="Android 17 on iPhone 8" width="300">

The phone boots with the checkm8 bootrom exploit. A Mac sends Linux and Android to the phone over the cable. iOS is replaced. Nothing is changed inside the phone hardware.

## How it works

```mermaid
flowchart TD
    A["Mac: start.sh"] -->|USB cable| B["checkm8 bootrom exploit"]
    B --> C["m1n1 boot loader"]
    C --> D["Linux kernel<br/>Orchard Linux plus the patch in this project<br/>screen / touch / Wi-Fi / storage / camera drivers"]
    D --> E["Android 17<br/>official Google Cuttlefish build 16968706<br/>plus the small odm part from this project"]
    E --> F["Apps<br/>the CPU draws the screen"]
```

1. The phone waits in DFU mode. The Mac uses checkm8 to run its own code on the phone.
2. The Mac sends m1n1 and Linux over the cable. This happens on every boot.
3. m1n1 starts Linux. Linux has the drivers for the iPhone hardware.
4. Linux starts Android from the phone storage. Step 5 of the install puts Android there.
5. iOS is replaced. Nothing is changed inside the phone hardware.

## Contents

- [How it works](#how-it-works)
- [Supported iPhones](#supported-iphones)
- [Supported iPads](#supported-ipads)
- [What works](#what-works)
- [Camera and flashlight](#camera-and-flashlight)
- [Before you start](#before-you-start)
- [Install](#install)
- [Start Android](#start-android)
- [Help](#help)
- [Project layout](#project-layout)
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
| iPhone 6 | A8 | Possible | Not ported. It has 1 GB of RAM so Android may be slow. |
| iPhone 6 Plus | A8 | Possible | Not ported. It has 1 GB of RAM so Android may be slow. |
| iPhone 5s | A7 | Possible | Not ported. It has 1 GB of RAM so Android may be slow. |
| iPhone 5 | A6 | Possible | Not ported. Needs a 32-bit build of Android. It has 1 GB of RAM so Android may be slow. |
| iPhone 5c | A6 | Possible | Not ported. Needs a 32-bit build of Android. It has 1 GB of RAM so Android may be slow. |
| iPhone 4S | A5 | Possible | Not ported. Needs a 32-bit build of Android. It has 512 MB of RAM so Android may be slow. |
| iPhone XS | A12 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone XS Max | A12 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone XR | A12 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 11 | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 11 Pro | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 11 Pro Max | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone SE (2nd generation) | A13 | Possible | Not ported. Needs the usbliter8 boot exploit. |
| iPhone 12 and newer | A14 and newer | Not possible | No boot exploit works on them. |

64-bit iPhones get Android 17. 32-bit iPhones need a 32-bit build of Android.

**Possible** means that a boot exploit works on the phone. **Not ported** means that this project does not support its chip yet. **Not possible** means that no boot exploit works on the phone.

## Supported iPads

| iPad | Chip | Status | Notes |
| --- | --- | --- | --- |
| iPad mini 4 | A8 | **Experimental** | Linux starts. Android does not start yet. |

The iPad uses the same steps as the iPhone with three changes:

1. In step 5.1 run `sh start.sh linux-mini4` instead of `sh start.sh linux`.
2. In step 5 write to `asp0n1` instead of `nvme0n1`. The partitions are `asp0n1p2` and `asp0n1p3`. Read the size from `/sys/block/asp0n1/size`.
3. Start Android with `sh start.sh android-mini4`.

To put the iPad in DFU mode hold **Home + Power**. The Terminal shows the steps.

## What works

| Feature | iPhone 8 | iPhone 8 Plus | iPhone X | iPad mini 4 |
| --- | --- | --- | --- | --- |
| Linux starts | Yes | Yes | Yes | Yes |
| Android starts | Yes | Yes | Stops at the Android logo | No |
| Screen | Yes | Yes | Logo only | Linux text only |
| Correct screen colors | Yes | Should work. Not tested yet. | Not tested | - |
| Touchscreen | Yes | Yes | - | - |
| Wi-Fi | Yes | Yes | - | - |
| Volume buttons | Yes | Yes | - | - |
| Apps and the web browser | Yes | Yes | - | - |
| Front camera | Yes | Should work. Not tested yet. | - | - |
| Flashlight | Yes | Should work. Not tested yet. | - | - |
| Battery percent | Yes | Should work. Not tested yet. | - | - |
| Charging | Yes. Tested near full on a Mac cable. | Should work. Not tested yet. | - | - |
| Sound | No | No | - | - |
| GPU acceleration | No. The CPU draws everything. | No | - | - |
| Screen brightness | No | No | - | - |
| Home button | No | No | - | - |
| Bluetooth | No | No | - | - |
| Calls and mobile data | No | No | - | - |
| Rear camera | No | No | - | - |

**Yes** means it works. **No** means it does not work yet. **-** means Android does not get that far on this device yet.

Without GPU acceleration the phone is slow and gets warm.

## Camera and flashlight

**Camera.** Open the Camera app. It uses the front camera.

**Flashlight on and off.**

1. Swipe down from the top of the screen. You see Wi-Fi and Cast and Modes and Wallet and your notifications. The flashlight is not there yet.
2. Swipe down one more time. Now the full menu opens.
3. Tap **Flashlight**.

**Flashlight brightness.**

1. Open the full menu the same way.
2. Touch and hold **Flashlight**.
3. Move the slider. Left is dim. Right is bright.

## Before you start

- **This erases iOS.** You can get iOS back later with a normal restore in Finder.
- The phone needs the Mac every time it turns on. You start Android from the Mac over the cable.
- You need a Mac with about 40 GB of free space. Apple Silicon and Intel both work. Intel is less tested.
- You need a Lightning cable. A USB-A cable through an adapter works best.
- Some antivirus apps can detect palera1n and gaster and irecovery as malware or hack tools. They use the checkm8 bug to start the phone. Do not delete them. Without them Android does not start.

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
| iPad mini 4 | `sh start.sh android-mini4` |

Then do the same DFU buttons as in step 5.1. The first start takes a few minutes because Android prepares its storage.

Keep Terminal open until it says `logs saved`. The first start also sets up the touchscreen and the camera and the real battery percent by itself.

### Logs

Every start saves its logs by itself. You do not need to do anything. At the end Terminal shows a line like `logs saved: logs/20261203-150000-android-x.zip`. If something went wrong send that zip file.

If Android does not start Terminal says `Android did not start`. Then run this and do the DFU buttons again:

```
sh start.sh logs
```

It starts Linux on the phone and copies all logs from the phone storage. Send the zip it shows at the end.

While Android runs you can also save the logs at any time:

```
sh tools/getlogs.sh
```

Before the zip is made the scripts hide your user name and MAC addresses and most Wi-Fi names.

### Update

To get the newest version run these one by one:

```
cd ~/iphone-android
```

```
git pull
```

```
sh steps/2-get-apple-files.sh
```

```
sh steps/3-build.sh
```

```
sh steps/update.sh
```

Then run `sh start.sh logs` once and do the DFU buttons. It copies the new phone files to the phone. After that start Android as usual.

### Camera by hand

The first start of Android also sets up the front camera and the flashlight. If they do not show up run this. Android must be running and the cable must be connected. Then restart Android.

```
sh steps/install-camera.sh
```

### Battery by hand

The first start of Android also sets up the real battery percent. If Android still shows 85% run this. Android must be running and the cable must be connected. Then restart Android.

```
sh steps/install-battery.sh
```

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
| Android does not finish starting | Run `sh start.sh logs` and do the DFU buttons again. Open an issue and attach the zip it shows. |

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
| `camera/` | The camera and flashlight driver and the small patches for the Android camera files |
| `battery/` | A small patch for the Android battery service. It shows the real battery. |
| `tools/` | Helper scripts used by the steps |

These folders are made by the steps. They are not part of the project: `apple/` (files from Apple) and `out/` (build results) and `logs/` (saved logs) and `m1n1/` and `remote_boot/`.

## Credits

This project is built on the work of these projects:

- [Orchard Linux](https://github.com/OrchardLinux) for the Linux kernel and m1n1 for Apple A-series chips
- [Hoolock Linux](https://github.com/HoolockLinux) for remote_boot and the recovery ramdisk
- [palera1n](https://github.com/palera1n/palera1n) for checkm8
- [Android Open Source Project](https://source.android.com) for Android

## License

The kernel patch and `hx-touchd` are GPL-2.0 like the code they come from. Everything else here is GPL-2.0 too. Apple firmware is not included.
