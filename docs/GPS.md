# GPS: what is known, and the plan

State: 28 December 2026. **The chip has not been switched on yet.** Read on the Mac: Samsung's public kernel (GPL-2.0,
`arch/arm/mach-sc/sec_gps_bcm47520.c`, device tree rev05), the settings of the stock firmware (`gps.xml`) and the texts inside `gpsd`.
Read on the phone in TWRP, without switching anything: see "Step 1".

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
a protocol that is not public. Its texts are full of single satellite measurements, orbit data and position filters, so it works out the position
itself and the chip mostly delivers measurements. That is the longer way for us.
iOS cannot run an Android program.

## Step 1: looked, read only (28 December, TWRP)

- Samsung's kernel driver is there and has the switch: `/sys/class/sec/gps/GPS_PWR_EN` = GPIO 11, output, now 0 (off).
- Both supplies are on (`vddcamio` 1.8 V, `vddsdio` 3.3 V) and the 32 kHz clock was enabled at start.
- The serial port `ttyS3` exists (address 0x70300000, interrupt 37); nothing has been sent or received on it.

## Step 2: ready, not run yet

`tools/gps/window_test.sh` puts `gpsd` and its 44 libraries into the phone's memory in TWRP (nothing on the storage), starts GPS through Android's own library
(`gpstest.c`) and shows only the number of satellites and their strength. `wire.c` records what `gpsd` and the chip say to each other; the recording
can contain a position and stays on the Mac.

## Plan

1. **Look, read only** (TWRP, **done**): is the switch there, is the serial port there, which supplies are on.
2. **Does it work at all?** Run the stock `gpsd` in TWRP, outdoors or at a window. This shows whether chip and antenna work, and what the two say to each other.
3. **Decide:** if the chip can deliver finished positions, our own driver can ask for them. If it only delivers measurements, the way is much longer.
4. **iOS:** hand positions to `locationd`, so that Maps shows them.

Positions are private: they stay on the phone and the Mac, and never go into this repository or into published logs.
`gpsd` and the settings files belong to Samsung and Broadcom and are not in this repository.
