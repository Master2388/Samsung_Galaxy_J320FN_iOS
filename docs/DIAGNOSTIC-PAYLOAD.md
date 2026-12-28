# The diagnostic payload (M1)

`src/` builds a freestanding ARMv7 bare-metal payload (`out/j3boot.bin`,
~16 KiB) linked at `0x80008000` and packaged into a stock-format J320FN
`boot.img` with `SEANDROIDENFORCE` (`out/boot.img`, `out/j3boot-odin.tar`).

* `start.S` / `vectors.S` / `cpu.c`: SVC/IRQ/ABT/UND/FIQ stacks, BSS
  clear, relocatable high-vector copy at `0x80000000`, identity 1 MiB
  section MMU (peripherals device, DRAM cached, framebuffer/ION uncached),
  caches on, VBAR/high-vector dual setup, C-read exception frames.
* `console/fbcon.c`: real 720×1280 framebuffer text console at the
  bootloader's scanout address `0x9eb74000` (8×8 font 2× scaled, scrolling,
  colour calibration strip, heartbeat bar).
* `drivers/gic.c`: GICv2 distributor/CPU-interface init, SPI target,
  priority, level config and enable for timer SPI 28 (GIC ID 60).
* `drivers/timer.c`: SC9830 GPTIMER0 (32.768 kHz) 100 Hz periodic IRQ on
  timer 0 plus free-running 32-bit timer 1 timebase (`timer_us`,
  `timer_delay_us/ms`).
* `drivers/watchdog.c`: chip (ADI), AP and Cortex-A7 watchdogs unlocked,
  armed with stock Linux margins (15 s / 12 s / 10 s + 1 s CA7 IRQ) and
  refreshed from the timer tick and crash loop.
* `drivers/clocks.c`, `drivers/dispc.c`: display clock gates/mux/divider
  setup for DISPC0/DSI (256/256/76.8 MHz) and real DISPC0 OSD-layer
  takeover of the reserved framebuffer (no panel/DSI reset, preserving
  the bootloader-initialised S6E8AA5X01 video stream).
* `traps.c`: full on-panel and RAM-log crash dump of PC/SPSR/abort state
  and r0–r12, keeping the watchdogs fed so the dump stays readable.
* `log.c`: dual output to fbcon and a 256 KiB persistent ring buffer at
  `0x9ff00000`, decoded by `tools/j3log.py`.

The payload was the first step and is still useful for testing hardware
without iOS. It later gained an eMMC driver (M2). It has no cold panel
power-up/DSI PHY init (M1b in [`docs/MILESTONES.md`](MILESTONES.md)); the
display hand-off dependency is the same `panel_ready` path the stock
Linux driver uses.

## Build the diagnostic payload

Requires Python 3 and the Arm GNU `arm-none-eabi` toolchain (tested with
13.2.rel1). Download helper:

```bash
./tools/setup_toolchain.sh   # prints CROSS=<path>/arm-none-eabi-
```

Then:

```bash
make -C src CROSS=/path/to/arm-none-eabi-
# or: export PATH=/path/to/arm-none-eabi/bin:$PATH && make -C src
#     (CROSS defaults to arm-none-eabi-)
make -C src check            # unit tests for mkbootimg/j3log formats
```

Outputs in `out/`:

* `j3boot.elf`, `j3boot.bin` — raw payload, linked at `0x80008000`
* `boot.img` — J320FN Android boot image (stock header offsets, page
  2048, `SEANDROIDENFORCE` footer)
* `j3boot-odin.tar` — ustar package for Odin/Heimdall AP

`tools/mkbootimg.py` can also add `--dt stock-dt.img` if a unit turns out
to require a device-tree blob; by default none is included (the payload
does not parse one).

## Test the diagnostic payload on the phone

Read [`docs/DEBUG-WITHOUT-UART.md`](DEBUG-WITHOUT-UART.md) first.
Short version:

1. Back up `boot`, `recovery`, `efs`, `prodnv` over USB in TWRP
   (`dd` to `/tmp`, then `adb pull`; no microSD needed).
2. Flash `out/boot.img` over USB: `adb push out/boot.img /tmp/j3boot-boot.img`,
   then in TWRP dd it to `/dev/block/platform/sdio_emmc/by-name/KERNEL`
   (Samsung names the boot partition **KERNEL**, uppercase; TWRP's
   "Install Image → Boot" maps to it), or flash `out/j3boot-odin.tar`
   via Odin AP. Never flash bootloader/EFS.
3. Reboot. After the Samsung splash you should see a black screen with
   green `J3BOOT m1-diag - SM-J320FN` text, diagnostic lines, the 7-colour
   strip at the bottom and a moving cyan heartbeat bar.
4. Record the screen (photo/video) and, if needed, dump the RAM log at
   `0x9ff00000` to `/tmp`, `adb pull` it, and decode with
   `python3 tools/j3log.py dump.bin`.
5. Report the on-screen values (`pre`/`post` DISPC, GIC, timer, any crash
   screen). Those determine the next fix; see the troubleshooting table in
   the debug doc.
