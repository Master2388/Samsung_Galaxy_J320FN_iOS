# GPS: what is known, and the plan

State: 28 December 2026. **Nothing has been tried on the phone yet.** Everything below was read on the Mac, in Samsung's public kernel
(GPL-2.0, `arch/arm/mach-sc/sec_gps_bcm47520.c` and the device tree rev05) and in the settings of the stock firmware (`gps.xml`).

## The hardware

| Part | What | Source |
|---|---|---|
| Chip | Broadcom BCM47520, with an amplifier of its own for the antenna | `gps.xml` |
| Connection | the fourth serial port (`ttyS3`) at 921600 baud | `gps.xml` |
| On and off | GPIO 11, high = on; Samsung waits 250 ms afterwards | device tree, `gps.xml` |
| Supplies | `vddcamio` at 1.8 V; `vddsdio` at 3.3 V for its clock | device tree |
| Clock | 32 kHz from `clk_aux0`, 26 MHz of its own | kernel, `gps.xml` |

## The difficulty

Samsung's kernel only switches the chip on. The rest is done by `gpsd`, a closed Broadcom program of 3.9 MB for Android. It talks to the chip in
a protocol that is not public. Guess, from its size and settings: it also works out the position, and the chip only delivers measurements.
iOS cannot run an Android program.

## Plan

1. **Look, read only** (TWRP): is the switch there, is the serial port there, which supplies are on.
2. **Does it work at all?** Run the stock `gpsd` in TWRP, outdoors or at a window. This shows whether chip and antenna work, and what the two say to each other.
3. **Decide:** if the chip can deliver finished positions, our own driver can ask for them. If it only delivers measurements, the way is much longer.
4. **iOS:** hand positions to `locationd`, so that Maps shows them.

Positions are private: they stay on the phone and the Mac, and never go into this repository or into published logs.
`gpsd` and the settings files belong to Samsung and Broadcom and are not in this repository.
