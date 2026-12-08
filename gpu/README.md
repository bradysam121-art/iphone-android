# GPU

The GPU driver comes from [x-droid](https://github.com/martepato/x-droid) by martepato. It is taken from commit 4c6b5c6acbdc6a678f349a5730c6f2c59aede678 without changes.

| Here | In x-droid | License |
| --- | --- | --- |
| `kernel/` | `kernel/powervr-t8015` | GPL-2.0-only OR MIT as each file says |
| `mesa/` | `mesa/patches` | MIT |
| `../kernel/xdroid-gpu-dt.patch` | `kernel/android-patches/0008` | GPL-2.0+ OR MIT like the file it changes |
| `mesa-ip8.patch` | Not in x-droid. Made for this project. It shows camera frames on the GPU. | MIT like the files it changes |

The Mesa patches go on top of [LineageOS Mesa](https://github.com/LineageOS/android_external_mesa) at commit 5a6bb76986d2d111599baf18e1dcd20b5ffd02c4.

`LICENSE.x-droid` is the x-droid license file. `MIT.txt` is the MIT license text.
