# All four processor cores

State: 28 December 2026. Two cores run since Run 152. **A kernel for four cores is written and builds, but has not run on the phone.**

## What changed in the plan

The milestones said that iOS's scheduler is built for two cores, so that cores 3 and 4 could only help outside of it. That was wrong:
[m0xnu](https://github.com/square3ang/m0xnu) runs this same kernel on four cores. Its lists have four places, and the number of cores comes from the interrupt
controller, which is ours. Only our own code was limited to two. If this works, every app can use all four cores without special work.

## What the cores need

| | Core 1 | Core 2 | Core 3 | Core 4 | Source |
|---|---|---|---|---|---|
| Timer | GPTIMER0 | APTIMER0 | APTIMER1 | APTIMER2 | `timer_sc8830.c` |
| Its address | `0x40050000` | `0x40220000` | `0x40320000` | `0x40330000` | device tree |
| Its interrupt | 60 | 61 | 151 | 153 | device tree |
| Clock bits | on from the start | EB0 12, RTC 5 | EB1 9, RTC 15 | EB1 10, RTC 16 | `chip_x35l` |
| Power register | | `0x402b0008` | `0x402b000c` | `0x402b0010` | `platsmp.c` |

(In the code the cores are counted from 0.)

## How it is built

`J3_CPUS=4 make xnu …`; `J3_CPUS=2` stays the normal build. With four, `mkxnu_j3.py` describes two more cores in the device tree, `smp.c` starts them one after
another, each gets its own timer, and the settings that would cut a resting core's power are switched off for all four (`rest.h`). The log shows how far each core came.

## What could go wrong

- The power supply: four busy cores draw more current. With a low or old battery the phone could switch off. Test with the battery above 50 % and the charger in.
- Heat: there is no temperature control yet.
- A hidden assumption of two cores somewhere in our drivers or in a system program. It would show as a hang.

The way back is the two-core kernel; only KERNEL changes.

## Order

Run 292 tests it by itself: the kernel of Run 291 with four cores in place of two, nothing else changed. Then compare: opening apps, scrolling, a 3D city, battery use.

**Run 292, 28 Dec:** all four cores run and the phone feels much smoother to the user. Only about five and a half minutes long; Clock hung once for 24 s, cause open. Heat and use on battery are not tested.

**Run 293, 29 Dec:** the second start with four cores stuck on the Apple logo: SpringBoard waited for an answer from `tccd` that never came, which none of the 174 recorded starts before Run 292 did. Four cores are the main suspect, not proven. Do not use them for normal use until this is understood.

**Run 295 build, 31 Dec:** diagnostics only, not flashed. `J3_SMP_DIAG=1` replaces the `[J3N]` power lines with per-core counters (FIQ, own timer, IRQ, signal handler, pending signals, late timers, low timer-base flag); `J3_NO_REST=1` is ready as a control run without WFI. See `docs/BRINGUP-LOG.md`.
