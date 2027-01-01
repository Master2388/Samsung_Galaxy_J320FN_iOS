# All four processor cores

State: 1 January 2027. Two cores run reliably since Run 152. Four cores run with all four cores active and timers/IPIs working, but still have an intermittent early start-up/daemon stall (Run 292 worked for about 5.5 minutes and then Clock hung once; Run 293 stuck on `tccd`; Run 295 stuck with `backboardd` not answering SpringBoard; Run 296 reached Home but `cfprefsd` stopped answering Maps). Do not use four cores for normal use until this is fixed.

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

**Run 295, 1 Jan:** diagnostics only. All four cores stayed active for about 12 minutes (`exy_smp_up=0xe`; steady timer FIQs, IRQ entries and `cpu_signal_handler` calls on every core; late wake-ups at most 0.18 ms; no pending-signal flag; `cpu_data+0x84` not low). The boot still failed before Setup: `backboardd` stopped at 0.77 s of CPU time and never logged or answered SpringBoard's startup ping, leaving SpringBoard's main thread in `dispatch_semaphore_wait`. So the failure is not a dead core or a stopped timer/IPI in the counters; the next control is `J3_NO_REST=1` (WFI/rest disabled). See `docs/BRINGUP-LOG.md`.

**Run 296, 1 Jan:** the `J3_NO_REST=1` control (WFI/rest disabled) still failed: Maps launched but its main thread waited 60 s on `cfprefsd` in CFPreferences/XPC; `cfprefsd` CPU stayed at 0.73 s while other daemons and all four cores kept running. `[J3N]` showed `rest state 0`, `exy_rest=0`, all cores receiving timers/IPIs, so WFI/rest is not the cause. See `docs/BRINGUP-LOG.md`.

**Run 297, 1 Jan:** patched the pmap's entire I-cache invalidate to `ICIALLUIS` on Cortex-A7 (A7 lacks the A9 ACTLR.FW broadcast bit). The run reached Home and Maps worked, but opening Clock (`MobileTimer`) still hung on launch: no `PROC_DID_LAUNCH`/`APP_READY`, CPU stuck at 0.12 s, while SpringBoard and all four cores kept running (`[J3N]` rest READY, IPIs/timers active). See `docs/BRINGUP-LOG.md`.

**Run 298, 1 Jan:** temporary SYSTEM-only stack capture: the allowed `com.apple.ReportCrash.StackShot` job runs `/usr/sbin/spindump SpringBoard 1 100 -stdout` every 10 s into `/var/log/j3spin.log`, to catch the stuck app and `cfprefsd` stacks on the next hang. KERNEL stays Run 297's. The phone stayed on the Apple logo before Home: only one early `j3ps` snapshot appeared (19 processes, missing `notifyd`, `cfprefsd`, `securityd`, `distnoted`; `backboardd` at 0.05 s CPU), SpringBoard's main thread waited for `notifyd` in `mach_msg`, and `spindump` wrote only its three progress lines and no report. All four cores still had healthy timer/FIQ/IPI counters. See `docs/BRINGUP-LOG.md`.

**Run 299, 1 Jan:** control restoring Run 294's SYSTEM (no spindump job) with Run 297's four-core KERNEL. It worked for ~20 minutes (Home, Maps, Settings, Weather, Stocks, App Store), then after an idle lock the passcode keypad accepted digits and filled the dots but never unlocked: no AppleKeyStore unlock request reached the kernel after 22:26:48, no wrong-passcode error, no keybag state change, and the passcode record was intact. SpringBoard's main thread, touch logging, backboardd, the daemons and all-four-core counters stayed alive. The unlock path fails after the keypad accepted the code; cause not yet proven. See `docs/BRINGUP-LOG.md`.

**Run 300 (flashed, result pending):** restored the reliable two-core Run 294 KERNEL only (SYSTEM stays Run 294's), at the user's request to get the phone usable again; the four-core investigation resumes after this control.
