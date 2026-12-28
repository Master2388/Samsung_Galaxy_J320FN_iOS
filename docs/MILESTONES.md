# Milestones and roadmap

The end goal is 32-bit iOS 9.3.5 (iPhone 4S `iPhone4,1`, `13G36` XNU
kernelcache and HFS+ rootfs) on the SM-J320FN: XNU → launchd →
backboardd → SpringBoard/Lock Screen.

Each milestone has a concrete, observable result on the device, because
there is no UART cable. "Done" means seen on the device (photo/screenshot
or dumped RAM log), not "compiled".

## M0 — Hardware analysis and build tooling (done)

* `docs/HARDWARE.md` with sourced SC9830 addresses/IRQs/clocks/boot layout.
* `tools/mkbootimg.py` builds a stock-compatible J320FN `boot.img` +
  Odin tar, verified against the stock header fields.
* `tools/check_image.py`, `tools/j3log.py`, unit tests.
* Arm GNU arm-none-eabi cross build of a freestanding ARMv7 payload.

## M1 — On-panel diagnostic payload (**validated on SM-J320FN, Run 2**)

`j3boot m1-diag` occupies the kernel slot of `boot.img` and:

* prints on the AMOLED via the bootloader's scanout at 0x9eb74000, before
  doing any risky hardware setup;
* sets up an identity MMU map, caches, GICv2, GPTIMER0 100 Hz IRQ,
  the chip/AP/CA7 watchdogs, and the DISPC0 OSD layer;
* mirrors every line into a persistent RAM ring at 0x9ff00000;
* reports an exception/abort on screen and keeps the watchdog fed so the
  dump stays readable;
* draws a 7-colour calibration strip and a moving heartbeat bar driven by
  the timer interrupt.

**Validation checklist on the device (Run 2, 2026-12-19):**

1. Screen showed `J3BOOT m1-diag - SM-J320FN` and all diagnostic lines — PASS.
2. `timer: 20ms wait -> 20019 us` — PASS.
3. `irq=` grew to 5495 by t=55 s (~100 Hz), heartbeat bar moved — PASS.
4. Colour strip initially had R/B exchanged (OSD bit 15); fixed to
   `OSD_CTRL=0x35`.
5. `post osd=00008035 base=9eb74000` appeared and screen survived the
   takeover — PASS.

See `docs/BRINGUP-LOG.md` for the full Run 1/Run 2 logs.

Open risks listed before the first hardware run (all settled since):
bootloader kernel load address (stock offset vs 0x80008000 packaging),
panel left enabled at hand-off, DISPC OSD format/clock mux writes, GIC
group/security state, ADI chip-watchdog feed. See `docs/DEBUG-WITHOUT-UART.md`
for the failure/troubleshooting table.

## M1b — Cold display init and full display driver

Only needed if the bootloader does not leave the panel lit (or for
suspend/resume):

* port SPRD DSI 1.21a host + D-PHY init and the S6E8AA5X01 init sequence
  from `drivers/video/sprdfb` (4 lanes, 500 MHz PHY, video mode);
* panel reset GPIO 50 and `vddkpled` rail sequencing;
* validate DISPC DPI timing register encodings against live reads;
* double buffering + VSYNC interrupt (GIC 78) for tearing-free updates.

## M2 — Storage and filesystem bring-up (**done: reads Run 3, writes Run 5**)

Done on device: SPRD `sdhost-3.0` host init (clk_emmc/AHB gate, reset,
delays, 400 kHz ID clock → 24 MHz SDR12), CMD0/1/2/3/9/7/16/8(EXT_CSD)/13,
CID/CSD, 15,269,888-sector eMMC, EXT_CSD rev 7, MBR + full 27-entry GPT
printed (real LBAs in `docs/HARDWARE.md` §6). CMD17 single-block and
CMD18+CMD12 multi-block reads verified; `KERNEL` header (ANDROID! ksize
20488) and `SYSTEM` ext4 superblock (magic ef53, 524288×4096 = 2 GiB)
read back correctly at 24 MHz.

* Run 5 validated CMD24 single-block write + non-destructive save /
  write / verify / restore on `CACHE` last sector (`CACHE wr=1 rd=1 PASS
  lba=671743` / `CACHE restore PASS`).
* Host tooling for rootfs work: `tools/j3ptable.py`, `tools/j3flash.py`
  (USB streaming with protected-partition refusal and readback verify),
  `docs/ROOTFS-LAYOUT.md`, `docs/XNU-PORTING-PLAN.md`.

Later:
* 8-line bus since Run 146.
* Rootfs storage layout (internal eMMC only, no microSD): HFS+ rootfs in
  `SYSTEM` (2 GiB, LBA 671744, 4,194,304 sectors) and `/private/var` in
  `userdata` (~4.91 GiB, LBA 4947968), with `CACHE` (200 MiB) as scratch and
  `KERNEL` (20 MiB, LBA 159744) for the boot image. Install iOS 9.3.5
  userland via TWRP `/tmp`+`adb` or Odin; never touch SBOOT/SBOOT2/efs/
  prodnv/PARAM.
* The microSD controller `sdio_sd` is never used (damaged slot).

## M3 — XNU boots on SC9830

* **M3a done**: user supplied `iPhone4,1_9.3.5_13G36_Restore.ipsw`;
  `tools/ios_fw.py` + `tools/ios_dmg.py` decrypt it locally (fw/ is
  gitignored) to `kernelcache.n94.macho`, `DeviceTree.n94ap.bin`, and
  `rootfs.hfsx` (2015 MiB HFSX v5, fits SYSTEM 2 GiB). Analysis and
  addresses are in `docs/M3A-FIRMWARE.md`; `"AppleKeyStore starting"` VA
  matches xnu-j3 (`0x80fb70a2`).
* **M3b done (Run 24)**: patched iPhone4,1 9.3.5 kernelcache + SC9830
  shim boots XNU on SM-J320FN: framebuffer console, GICv2/GPTIMER0 FIQ
  timer ticks (moving heartbeat), watchdog feeding, corecrypto POST,
  AppleKeyStore, AppleInterruptController, AppleS5L8940XIO and
  AppleFSCompression kexts all run; kernel then waits for the
  `IOMedia ... Apple_HFS` root device (not configured yet).
* **M3c done (Run 26)**: SPRD eMMC md0 rootfs (SYSTEM HFSX) + md1
  /private/var (userdata) mounted; XNU reaches launchd (~2 min of logs).
* **M3d done (Run 149)**, started in Run 27: HorizonSetup helper + AMFI trust cache +
  rootfs fstab `/dev/md0`/`/dev/md1`, then keybag, display and launchd work
  (`docs/M3D-USERSPACE.md`, `docs/BRINGUP-LOG.md`).

## M4 — Platform drivers and userspace hand-off (**done, Run 154**)

The "Done" line below is met. Touch and buttons reach iOS through a small helper (`j3touchd`) instead of an
IOKit HID driver. The power button switches the screen off and on (Run 160). The panel sleeps while it is off (Run 218). Left over: processor sleep.

* `IOMobileFramebuffer`/`AppleMobileCLCD` equivalent backed by DISPC0 OSD
  (swap = update base/trigger), so backboardd can present frames.
* Storage block device for HFS+ root + /private/var; IOKit HID bridge for
  IST3038C touch, Coreriver touch keys, keypad volume/power keys.
* Code-sign/trust-cache the small userspace helpers (m0xnu `HorizonSetup`
  style) that initialise iOS 9 on non-Apple hardware.
* Done: launchd, backboardd, Lock Screen visible; touch works.

## M5 — SpringBoard and daily usability (**in progress**)

What works, with run numbers, is listed in the [README](../README.md#what-works-and-what-does-not). The details of the larger parts:

* Mali-400 MP2 GPU driver + Mesa Lima GLES bundle (adapt m0xnu's Mali-400
  MP4 work: PP count 2 vs 4, same job/MMU architecture). **iOS puts its screen together with it since Run 162**, at up
  to 384 MHz (Run 163), with about 35 to 50 pictures a second in use (Run 171). Apps with
  OpenGL use it as well: Maps (Run 178) and a test cube at 56 pictures a second (Run 184), without stripes or flicker
  (Runs 185, 186). Left over: ordinary apps and the Home Screen draw their own parts with the CPU, and all apps share one
  set of graphics memory tables, so they are not yet protected from each other there.
* Wi-Fi (Spreadtrum SC2331 over SDIO, details in `WIFI.md`):

  | Step | State |
  |---|---|
  | iOS's kernel starts the chip and its firmware with our own driver | done (Run 189) |
  | The chip finds networks | done (Run 193) |
  | Settings lists them, the switch works | done (Run 196) |
  | Passwords are saved | done (Run 200) |
  | Connecting to a WPA2 network, leaving it, "incorrect password" | done (Run 202) |
  | iOS's own data, IP address | done (Run 203) |
  | Names (`mDNSResponder`) and `networkd`; Weather and Stocks load data | done (Run 204) |
  | Tick and address in Settings, Safari opens web pages | done (Run 205) |
  | Connection that lasts with much data | done (Run 206) |
  | Map tiles: Maps draws streets, the graphics driver lets shaders read the picture | **done (Run 215)**: world view, streets and names load; iOS had thrown tiles away because the server no longer puts a checksum behind their files of names |
  | Satellite in Maps: the work of the iPhone's JPEG and scaler chips in software | **done (Run 215)**; 3D cities show their photos since Run 255 (HEIC, unpacked by our own decoder), in the right place since Run 256; Maps closed by itself once in Run 256 (fixed in Run 257, where it did not happen again); Maps gets 168 MB of graphics memory since Run 216 |
  | Graphics chip restarts itself after a hang (Run 208: opening a place in Maps froze the screen) | place pages are drawn without a failed job (Run 211); the restart itself was never needed |
  | Wi-Fi without lost packets | first run without losses (Run 208); the 45-minute test with the screen off is still to come |
  | Map tiles appear quickly | done (Run 216): nine files at once instead of three |

* Sound (Spreadtrum codec over ADI, details in `SOUND.md`): **done (Run 263)**. Speaker, earpiece, microphone, vibration, headphones,
  headset microphone and its middle button work, and Music plays a whole song.
* Sensors: the screen turns with the phone (**done, Run 264**). The screen goes dark at the ear (**done, Run 267**). Apps can read the tilt (**done, Run 268**), if a build prepares them for it; tilt also reaches apps that draw with OpenGL, so most 3D games, without preparing them (**done, Run 269**, shown with our test program; no game tried yet).
* Installing apps: today an app only gets onto the phone as part of a build, in place of another one. Wanted: a proper way to add apps. They must be unencrypted and run on iOS 9 with a 32-bit processor.
* Settings > General > About with Wi-Fi address, serial number and model name (**done, Run 198**). All three are read or
  set on the phone itself; the real address and serial number never go into this repository.

### What comes next (28 December 2026)

This order was chosen on 28 December and goes before the table below it.

1. **Finish the graphics chip** (**done**). Done when all of these are true:
   * every app on the phone and the Home Screen has been opened, scrolled and closed, and is drawn correctly; every fault found is fixed (**done, Run 275**, for all that were tried; Camera opens, but its picture needs the driver);
   * no black bars in apps that should fill the screen (**done, Run 270**, for Apple's apps);
   * scrolling and opening apps no longer stutter because of the graphics driver (**better, Run 278**: about half of the full-screen drawing in Maps was unnecessary and is gone; Maps went from about 16 to 22 pictures a second);
   * each app has its own graphics memory tables, so that no app can read another's pictures (**done, Run 272**);
   * the driver recovers by itself after a hang (built in Run 208; **tested on purpose, Run 279**: the chip lost its power in the middle of a picture and came back).
2. **Passcode** (**done, Run 283**; waiting time after six different wrong codes Run 286, keypad position Run 289).
3. **GPS** (now, `GPS.md`; looked at the hardware, next: does the chip hear satellites).
4. Then the rest of the table: power, speed, app fixes, Apple Account and USB.

What the chip will not do: text and buttons inside ordinary apps are painted by the processor first and then put on the screen by the graphics chip. Real iPhones with iOS 9
mostly do the same, so this is not a missing part. Metal needs a newer graphics chip and is out of scope.

### Batches (24 December 2026)

Things that share hardware or iOS services are done together. Risky parts still go into a build one at a time, so that a fault can be traced.

| Batch | Contents |
|---|---|
| 1. Maps and graphics | **done (Run 216)**: streets, names, place pages, Satellite (Run 215), quicker tiles, more graphics memory for Maps, no stretched icons, Wi-Fi strength in the status bar |
| 2. Power (paused, comes back after batch 4) | **Done:** panel sleep (Run 218), brightness slider (Run 220), idle cores rest (Runs 223, 224), timers on time (Runs 225, 226), automatic lock (Run 286). **Built in, not proven:** Wi-Fi power saving (Run 228), shutting down before the battery is empty (Run 229). **Left:** Wi-Fi lost after 37 minutes with the screen off, processor speed, unused modem parts, deep sleep, then charging control (in a run of its own, reading only at first) with the battery percentage in the status bar |
| 3. Sound and vibration | **done (Run 263)**. Not possible: plus and minus of Apple headphones |
| 4. Sensors and GPS (GPS after graphics and passcode) | turning the screen with the phone (**done, Run 264**), screen off at the ear (**done, Run 267**), the motion sensor for apps (**done, Run 269**), own position in Maps |
| 5. Speed | 3D cities load quicker (keep unpacked photos), faster storage, cores 3 and 4, smoother scrolling, quicker opening of apps |
| 6. App fixes and passcode | **passcode** (**done, Run 283**), choosing a wallpaper in Settings and Photos (**both done, Run 271**), Notes at the iCloud sign-in, Wi-Fi networks without a password, saving time changes to the clock, correct time over the internet (Apple's `timed`) |
| 7. Apple Account and USB | signing in with an Apple Account (iCloud, App Store); **USB in iOS**, so that a Mac or PC sees the phone (music, photos, backups, logs without TWRP) |
| Later | the rest of M6 |

**Passcode:** our replacement for Apple's key store (`tools/xnushim_j3/aks.c`) sets, checks, changes and removes it and keeps it across restarts. Two things to
know: the keys of the iPhone's own security hardware do not exist here, so the passcode protects the phone in iOS, but not its storage against someone with TWRP;
and saved Wi-Fi passwords must stay readable before the first unlocking.

Passcode, step by step: 1. hear what iOS asks for (**done, Run 280**; `profiled` had to be switched on, Run 281); 2. a way back in from TWRP without erasing
(**done, Run 282**: `python3 tools/j3passcode.py remove`); 3. set, check, change and remove a passcode, keep it after a restart, never erase the phone (**done, Run 283**).

Batches 2 to 6 come before the rest of M6. Deep sleep, GPS and cores 3 and 4 belong to M6 but are done along with their batch; everything else in them is what is left of M5. Batch 7 comes after them and belongs to M6.

## M6 — Camera, mobile network and the remaining hardware (**preparations started, nothing works yet**)

Starts after M5, except for the parts with a batch number, which come earlier (see "What comes next" and the batches above): graphics, Wi-Fi and sound matter more for daily use, and calls need sound first. The plan
assumes that every goal here can be reached; only first questions to the chips have been tried on the phone.

| Goal | What it needs | Main work |
|---|---|---|
| Camera: photos | drivers for the SC9830 camera interface, both sensors and autofocus; a replacement for Apple's camera driver below `mediaserverd` | iOS expects Apple's own image processor. The Camera app opens since Run 275, without a picture. Both sensors and the way to memory are known from public source, plan in `docs/CAMERA.md`; both sensors answer with the right IDs from TWRP |
| Camera: video | the above, plus hardware video encoding and decoding | a driver for a second undocumented block |
| Calls, SMS, mobile data | starting the Spreadtrum modem with the phone's own firmware, and a translator between it and iOS's `CommCenter` | the hardest part: iOS only knows the protocols of Apple's modem suppliers, this modem speaks Samsung's. Plan and first code in `docs/CELLULAR.md`, nothing tried on the phone. The modem's 67.5 MiB of memory at `0x89600000` are already kept free |
| GPS (batch 4) | a driver for the separate Broadcom BCM47520, and a way to hand positions to iOS's `locationd` | how it is started is known, what it sends is not (`docs/GPS.md`); nothing has been tried |
| Bluetooth | firmware and drivers for the Marlin chip shared with Wi-Fi | **in progress:** the chip and its firmware start since Run 189 and Wi-Fi works. Bluetooth answers with version 4.0 from TWRP. Plan in `docs/BLUETOOTH.md` |
| NFC | a driver for the PN547 chip, and something in iOS that uses it | **in progress:** iOS 9 on the iPhone 4s has no NFC, so reading tags needs our own service and app. Plan in `docs/NFC.md`; TWRP cannot reach the chip, so the first question has to come from our kernel |
| USB in iOS (batch 7) | a driver for the phone's USB controller as a device, and Apple's connection, file and sync services, which are switched off on this port | iOS only charges over USB today; the computer sees the phone only in TWRP |
| Apple Account sign-in (batch 7) | the services for accounts, iCloud and the App Store, most of which are switched off; the keychain, which fails today | not tried. Apple's servers check the device when it signs in and may refuse this one; the app Notes crashes at the iCloud sign-in |
| Cores 3 and 4 (batch 5) | a timer, power and a place in the device tree for each; iOS's own scheduler then uses them | **in progress:** all four cores ran in Run 292, but the second start hung (Run 293); not reliable yet (`docs/CORES.md`). The earlier note here, that iOS can only use two, was wrong |
| Sleep, more battery life (batch 2) | cold display start (M1b), power states | waking the screen again |

Rules: never write to `efs`, `prodnv` or the modem partitions, because they hold the phone's identity (IMEI) and radio
calibration; the original IMEI stays as it is; no vendor firmware in this repository. The first
step for each goal is reading only.

Done when: a photo taken in the Camera app is saved and opens in Photos; an SMS and a call work with a normal SIM.

## Explicitly out of scope for now

Other J3 (2016) variants (Exynos 3475, Snapdragon 410, dual-SIM variants
beyond what works automatically), and anything that needs Samsung-signed
bootloader components.

## Out of scope

The port runs iOS 9.3.5 as an iPhone 4s (`iPhone4,1`, A5). What that iPhone and that iOS never had cannot be ported:

| Not possible here | Why |
|---|---|
| Metal | needs an iPhone with an A7 or later, and its driver is made for Apple's graphics chip. The Mali-400 here is of the OpenGL ES 2.0 generation, without compute shaders. iOS draws with OpenGL ES |
| Face ID | came with the iPhone X and iOS 11; needs its camera hardware |
| HEVC video encoding | came with iOS 11 and an A10 or later; the iPhone 4s records H.264 |
| Apple Pay in Wallet | needs Apple's secure chip with keys from the factory, which Apple and the bank check. A working NFC chip does not change that. Passes and tickets in Wallet are a separate matter: not tested |
| Auto-brightness | the SM-J320FN has no light sensor: Samsung's kernel lists only a motion sensor (BMA254) and a proximity sensor (CM36672P). The brightness slider works |

Camera, Bluetooth, mobile network and NFC are not in this list: they are planned for M6. For NFC the aim is reading
and writing tags with our own software; iOS 9 does not let ordinary apps use NFC. An iPhone 6 IPSW would not add any of the above: its system is 64-bit, this processor is 32-bit only.
