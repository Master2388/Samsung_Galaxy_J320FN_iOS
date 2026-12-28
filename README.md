# iOS 9 on Samsung Galaxy J3 (2016) SM-J320FN

A step-by-step port of 32-bit XNU / iOS 9.3.5 to the
**SM-J320FN only** (Spreadtrum SC9830 / `sp8835eb`, 4× Cortex-A7,
Mali-400 MP2, 720×1280 Super AMOLED, 1.5 GiB RAM, 8 GB eMMC).

It builds on earlier ports to non-Apple phones, above all m0xnu's iOS
9.3.5 on Exynos 4412, and adapts some of its code. Others are
ios-xnu-combo's iOS 12 on OnePlus 2, xnu-hd2 and the hakios/OneiOS tooling.
See [`docs/HARDWARE.md`](docs/HARDWARE.md) for the full sourced hardware
analysis and differences from those Qualcomm/Exynos ports.

## Current status

| Milestone | State |
|---|---|
| M0 Hardware analysis, boot image tools | done |
| M1 First program of our own on the phone, with text on the screen | done (Run 2) |
| M2 Internal storage: reading and writing | done (Run 5) |
| M3 iOS's kernel starts and brings up iOS | done (Run 149) |
| M4 Display, touch, buttons, Lock Screen | done (Run 154) |
| **M5 Daily use** | **in progress**: graphics chip, Wi-Fi, Maps, sound and screen rotation work, and all apps draw with the graphics chip, and a passcode can be set. Now: GPS. After that power saving, speed and app fixes |
| M6 Camera, mobile network and the remaining hardware | planned, not started. GPS, USB in iOS and Apple Account sign-in come first |

Details, the order of work and what is out of scope: [`docs/MILESTONES.md`](docs/MILESTONES.md).
Every test on the phone, with what it proved: [`docs/BRINGUP-LOG.md`](docs/BRINGUP-LOG.md).

There is **no UART cable** requirement: M1 uses the AMOLED as its console,
an on-screen exception/register dump, a reserved-DRAM ring log and the
hardware watchdogs. See
[`docs/DEBUG-WITHOUT-UART.md`](docs/DEBUG-WITHOUT-UART.md).

The target unit also has a **permanently damaged microSD slot**, so the
whole project is built to work without removable storage: host transfer,
backups and dumps go over USB (TWRP `/tmp` RAM disk + adb, or
Odin/Heimdall), and the iOS rootfs/var work targets internal eMMC
(`SYSTEM`/`userdata`) only. The `sdio_sd` controller is not used.

No Apple, Samsung or Spreadtrum proprietary binaries are stored here. You
supply your own legal iOS 9.3.5 IPSW and stock firmware/backups.

## What works and what does not

As of Run 290 (28 December 2026). The number in brackets is the test run in which it was first seen working.

### Works

| Area | What |
|---|---|
| System | Lock Screen, Home Screen, search, keyboard, app switcher (172), Control Center (163, opened by a workaround), wallpaper (167), date and time from the phone's own clock (159) |
| Apps | Settings, Calculator, Clock with stopwatch, timers and alarm (177, 246), Calendar, Health, Notes, Weather, Stocks (204), Safari (205), Voice Memos (251), Music (263). App Store: opens and shows apps in Top Charts (272); not Featured or Explore, installing not tried |
| Maps | streets and names, Satellite (215), place pages (211), 3D cities with their photos (256) |
| Wi-Fi, 2.4 GHz | list of networks (196), WPA2 with password (202), internet in apps (204), a connection that lasts (206), saved passwords (200) |
| Sound | speaker (237), volume buttons and slider (238, 240), lock click and charging sound (243), microphone (251), earpiece (252), pause and play in Control Center and on the Lock Screen (254) |
| Music | a whole song without gaps (263) |
| Headphones | left and right, volume, noticed when plugged in or pulled out (258), headset microphone (260), middle button for pause and play (263) |
| Vibration | ringtones and alerts (244) |
| Graphics chip | puts the screen together (162) and draws for apps with OpenGL, such as Maps; a test cube reached 56 pictures a second (184). Each app has a graphics memory map of its own (272) |
| Screen | off and on with the panel asleep (218), brightness slider (219), automatic lock (286), turns with the phone, rotation lock (264), goes dark at the ear while a voice memo plays through the earpiece (267) |
| Photos and wallpapers | Photos opens and works, a wallpaper can be chosen in Settings (271). Taking photos needs the camera, which does not work yet |
| Motion sensor in apps | tilt, shown with a level app (268); apps that draw with OpenGL, such as 3D games, get it by themselves (269), no game tried yet |
| Buttons and light | Home, volume, power, "slide to power off" (229), flashlight (160) |
| Hardware | two CPU cores (152), 1 GB of memory for iOS (288), 4.9 GB of storage (161), battery level and charging symbol (155) |
| Passcode | set, change and turn off in Settings; the lock screen asks for it, also after a restart (283). A forgotten one is removed from TWRP with `python3 tools/j3passcode.py remove`, without losing data |
| Settings > About | model, serial number, Wi-Fi address (198) |

### Not yet

| Area | What |
|---|---|
| Being worked on | GPS |
| Sensors | tilt in websites and in apps without OpenGL. This phone has no compass, gyroscope or light sensor |
| Speed | apps take about a second to open; often 35 to 50 pictures a second, fewer at busy moments; 3D cities take a while to load; cores 3 and 4 |
| Power | deep sleep (about 221 mA with the screen off and Wi-Fi on, Run 225), charging controlled by iOS (the phone charges by itself), battery percentage in the status bar. Shutting down before the battery is empty is built in, but not proven |
| Security | the storage is not encrypted, so the passcode does not protect it against someone with TWRP. After six different wrong codes the phone makes you wait one minute (Run 286); the longer waits are not tried |
| Music | songs can only be put on the phone with a build, one so far. Plus and minus on Apple headphones do nothing (a signal of Apple's own that this sound chip cannot hear); the phone's volume buttons work |
| Apps | Notes crashed once at the iCloud sign-in (206), the Camera app opens but has no picture and takes no photos (275), Maps crashed once in Run 272; the cause is found, fixed in 273: the same situation came up again in 274 and Maps carried on. Since iOS uses 1 GB of memory (288) Maps can stop answering and close, and new satellite tiles turn black for a moment; both are being worked on |
| Wi-Fi | networks without a password or with WPA3 only; the connection was lost once after about 37 minutes with the screen off (227) |
| Clock | time changes made in iOS are not saved to the phone's clock, and iOS does not correct the time over the internet yet (19 s ahead after five days) |
| Started on the Mac, nothing works yet | camera, mobile network, Bluetooth, NFC, cores 3 and 4 |
| Not started | USB in iOS, Apple Account sign-in |

## Build and install iOS

The kernel image needs the decrypted iOS 9.3.5 files for `iPhone4,1` in `fw/`
([`docs/M3A-FIRMWARE.md`](docs/M3A-FIRMWARE.md)), a Mac, and the Arm toolchain
(`./tools/setup_toolchain.sh` downloads it and prints the `CROSS=` path). The build that was last tested on the phone:

```bash
bash tools/iosbin/build.sh          # HorizonSetup and library stubs
bash tools/iosbin/build_probe.sh    # fixes and diagnostics loaded into SpringBoard
bash tools/iosbin/build_touchd.sh   # touch and button helper
bash tools/iosbin/build_wifid.sh wifid Preferences      # your own copies of both programs, for Wi-Fi
J3_WIFI=1 J3_VAR=big J3_GL=2 J3_GPU_TEST=3 J3_BATTERY=1 J3_CPUS=2 J3_MEM=max make xnu CROSS=/path/to/arm-none-eabi-
```

This writes `out/xnu-boot.img` for the `KERNEL` partition. The system image has
to be prepared by hand from your own iOS root file system: there is no script
for it, and the steps are spread over `docs/M3D-USERSPACE.md`,
`docs/M3D-MINIMAL-LAUNCHD.md` and the bring-up log. The code hash of every
changed program must be listed in `tools/iosbin/*-trust-cache.txt` before the
kernel is built.

| Build option | Effect |
|---|---|
| `J3_WIFI=1` | Wi-Fi; needs Samsung's firmware files from your own phone in `fw/wifi`, and `out/j3wifi.bin` on `SYSTEM` (`docs/WIFI.md`) |
| `J3_VAR=big` | 4.9 GB for apps and data, on `userdata` (which must be prepared for it first) |
| `J3_CPUS=2`, `4` | second CPU core; 4 builds, but has not run on the phone (`docs/CORES.md`) |
| `J3_MEM=big` | 491 MiB for iOS instead of 418 MiB |
| `J3_MEM=max` | 1 GB for iOS, the most its kernel takes |
| `J3_BATTERY=1` | battery gauge and charger, reading only |
| `J3_GPU_TEST=1..3` | switch the graphics chip on; 2 adds a colour fill, 3 a triangle |
| `J3_GL=1`, `2` | 1: offer the graphics chip to a test program; 2: iOS itself (`backboardd`) draws with it (needs `J3_GPU_TEST`) |

The OpenGL ES library is built separately: `gpu/ios-gl/build_mesa.sh`, then
`gpu/ios-gl/build.sh`.

In iOS, holding volume up and Home for about 10 seconds restarts into TWRP.

## The diagnostic payload

The first step of the project was a small program that starts instead of Android or iOS and shows the state of the hardware
on the screen. It is still useful for testing without iOS: [`docs/DIAGNOSTIC-PAYLOAD.md`](docs/DIAGNOSTIC-PAYLOAD.md).

## Repository layout

```
docs/HARDWARE.md           SC9830/SM-J320FN analysis + reference-port diff
docs/MILESTONES.md         M0..M6 roadmap and validation criteria
docs/DEBUG-WITHOUT-UART.md panel console, crash screen, RAM log, flashing
docs/BRINGUP-LOG.md        every run: what changed, what happened, what is proven
docs/WIFI.md               Wi-Fi chip: start-up, messages, steps
docs/SOUND.md              sound chip, amplifier, headphones, vibration
docs/GPS.md, CAMERA.md, CELLULAR.md, BLUETOOTH.md, NFC.md, CORES.md
                           groundwork for what comes next: what is known, and the plans
docs/DIAGNOSTIC-PAYLOAD.md the bare-metal test program: build and test
docs/M3*.md                notes from the kernel and launchd stages
src/                       bare-metal payload (Makefile, linker script, C/asm)
  xnu_loader/              unpacks and starts the iOS kernel
  drivers/                 gic, timer, watchdog, clocks, dispc
  console/                 fbcon + 8x8 font
  lib/                     string, printf
tools/mkxnu_j3.py          patches the iOS kernel and adds our drivers
tools/xnushim_j3/          the drivers: display, eMMC, touch, buttons, battery,
                           second core, graphics, Wi-Fi, sound, motion and
                           proximity sensors
tools/iosbin/              helper programs for iOS, trust cache lists
tools/sound/, tools/sensors/  test programs for TWRP
tools/motion/              the motion sensor for apps
tools/camera/, tools/cell/, tools/bt/, tools/nfc/, tools/gps/
                           first tests and building blocks for coming features
tools/dev/                 how runs are built, flashed and examined (own README)
tests/heic_compare/        compares our map photo decoder with Apple's
gpu/ios-gl/                OpenGL ES driver bundle (Mesa) and its test program
tools/ios_fw.py, ios_dmg.py  decrypt your own IPSW locally
tools/j3flash_diff.py      writes only the changed blocks
tools/mkbootimg.py         J320FN boot.img + Odin tar builder
tools/check_image.py       ELF/boot.img sanity checker
tools/j3log.py             RAM-log decoder
tools/j3ptable.py          real 27-partition GPT map/LBAs read from the device
tools/j3flash.py           USB streaming partition flasher (protected partitions refused)
tools/setup_toolchain.sh   Arm GNU toolchain downloader
docs/ROOTFS-LAYOUT.md      SYSTEM/userdata rootfs + /private/var layout (no microSD)
docs/XNU-PORTING-PLAN.md   M3 XNU 9.3.5 kernelcache/shim plan for SC9830
tests/                     host tests (Python and C)
```

## References and attribution

* [square3ang/m0xnu](https://github.com/square3ang/m0xnu) — iOS 9.3.5 on
  Exynos 4412; patched kernelcache/shim architecture, Mali-400,
  Wi-Fi interface, WPA2 key exchange and userspace patterns, and the 8×8 font table lineage (GPL-3.0).
* [Mesa](https://www.mesa3d.org/) — the lima OpenGL ES driver, built for iOS
  with m0xnu's patch and glue code (`gpu/ios-gl`; Mesa is MIT-licensed).
* [Maziek123/ios-xnu-combo](https://github.com/Maziek123/ios-xnu-combo) —
  complete iOS 12 + XNU port on OnePlus 2.
* [oosexgang/hakios-xnu-kernel](https://github.com/oosexgang/hakios-xnu-kernel),
  [Garysss123/xnu-hd2](https://github.com/Garysss123/xnu-hd2),
  [akshaynexus/OneiOS](https://github.com/akshaynexus/OneiOS).
* [hello1everyone1498-design/xnu-j3](https://github.com/hello1everyone1498-design/xnu-j3)
  — archived SC9830 XNU experiment (useful data point; its shim addresses
  are not trusted where they contradict the stock kernel).
* Samsung's Linux driver for the SC2331 Wi-Fi chip (`drivers/net/wireless/sc2331`,
  GPL-2.0): the chip's messages and their order.
* Stock SM-J320FN kernel source (`j3xlte-dev/android_kernel_samsung_j3xnlte`,
  `3.10.100`) and firmware dump (`leddaz-dump-stash/samsung_j3xnlte_dump`)
  for hardware facts only; no vendor files are redistributed here.

### AI assistance

This port was developed by [Master2388](https://github.com/Master2388) with
help from:

* DeepSeek Flash v4.1 1214 (DeepSeek) (m1-m3d)
* Claude Opus 5.6 (Anthropic), through Claude Code (m3d-)

License: GPL-3.0 (see `LICENSE`).
