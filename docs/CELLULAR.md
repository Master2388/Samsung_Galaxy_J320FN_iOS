# Mobile network: what is known, and the plan

State: 28 December 2026. **The modem has not been started yet.** Looked on the phone, read only: Samsung's start files, all channels and all partitions are there. Read on the Mac: Samsung's public kernel (GPL-2.0),
the device tree rev05, the stock firmware's phone programs, and iOS's own.

## The modem

It is a second processor inside the SC9830 chip with 67.5 MiB of the phone's memory for itself. It has no storage of its own.

| Part | What | Source |
|---|---|---|
| Memory | `0x89600000`, 67.5 MiB: main program at `+0x1588000`, signal processors at `+0x20000` and `+0x300000`, a part called "warm" at `+0x3B00000` | device tree |
| Identity and radio calibration | copied into its memory by Android at `+0x1442000` (fixed) and `+0x14D2000` (changing) | device tree, `modem_control` |
| Start | a jump instruction at `0x50001000`, power on, wake, release reset (registers at `0x402b0000`) | `sprd_cproc.c` |
| Messages | 5 MiB of shared memory at `0x87800000`: a ring of 128 messages of 8 bytes each way, and a mailbox to ring the bell | `sipc.c`, `smsg.c` |
| Commands | channel 4 (`spipe_lte`), pipe 9 | `libsec-ril.so` |
| Internet | channels 7 to 9, 18 to 20, 24, 25 (`rmnet0` to `rmnet7`) | device tree |
| Voice | sound channels of the same link, together with the sound chip | device tree |

**Language:** the stock phone library speaks Samsung's own "IPC", version 4.0 or 4.1, not AT commands. Its packet head has 7 bytes (length, two counters, group, command, kind).
This was read from the stock library and agrees with what the free project `libsamsung-ipc` (Replicant) describes for other Samsung phones. That project
documents many commands for SIM, network, calls and SMS; whether they are all the same here is a guess.

## The iOS side

The image has two of Apple's programs. Both are switched off.

| Program | Made for | Speaks |
|---|---|---|
| `CommCenter` | iPhone 4s and newer | Qualcomm's QMI |
| `CommCenterClassic` | iPhone 3G, 3GS, 4 (GSM), iPad 2 (GSM) | AT commands, and for much of its work a binary protocol of Infineon ("CSI") that is not public |

Three ways, not decided:

- **A. Our own service** in the place of `CommCenter`: it answers the questions of the Phone, Messages and Settings apps directly (through `CoreTelephony`) and speaks Samsung's IPC to the modem. No Apple
  modem protocol is needed, but every question of the apps must be understood. The favourite today.
- **B. `CommCenter` with a QMI translator.** Much of iOS stays original; QMI is partly documented by free projects. Large.
- **C. `CommCenterClassic` with an AT translator.** Looked best at first, but "CSI" makes it doubtful.

## Memory

The modem's two areas (72.5 MiB) have been left out of iOS's memory since iOS got more than 120 MiB (`exy_mem_holes` in `tools/xnushim_j3/fiq.S`), so nothing has to
be given up for the modem. (An earlier version of this page said the opposite; that was wrong.)

## Rules

- The partitions with the identity (IMEI) and calibration (`l_fixnv1`, `l_fixnv2`, the changing ones, `efs`, `prodnv`) are only read. The modem asks Android's
  `cp_diskserver` to save changes; we do not run that, so nothing can be written back.
- The IMEI stays the original one, and is never shown, logged or put in this repository. The same goes for the numbers of the SIM card, phone numbers, messages and the names of cells.
- Tests never dial emergency numbers.
- No modem firmware in this repository.

## Plan

1. **Look, read only** (TWRP, **done**): Samsung's modem driver, the channels and the modem's partitions are there.
2. **Start it in TWRP** with the phone's own firmware from its own partitions, copied to memory only, first without a SIM. Success = it opens its channels.
3. **Talk to it in TWRP:** is it ready, signal strength, then SIM and network registration.
4. **Start the modem from our kernel** under iOS, with the message link.
5. **Signal bars and network name** in iOS, with way A, B or C.
6. **Mobile internet**, which is mostly moving packets.
7. **SMS**, then **calls**, which need voice sound as well.

Foundations that exist: `tools/cell/modemlink.h`, the message ring and the packet layer, with every value from the modem checked; tested on the Mac only
(`tests/modemlink_test.c`: full ring, counters running over, packets cut at every place, rubbish). No build uses it yet.

Hard parts: whichever way is chosen in step 5, voice sound, and battery use.
