# Bluetooth: what is known, and the plan

State: 28 December 2026. **Bluetooth does not work in iOS yet, but the chip answers Bluetooth commands** (from TWRP).

## The hardware

| Part | Value | Source |
|---|---|---|
| Chip | Spreadtrum Marlin (SC2331), shared with Wi-Fi; one firmware for both | `docs/WIFI.md` |
| Power, first program, firmware, radio settings | work in iOS since Run 189 | `tools/xnushim_j3/wifi.c` |
| Data | UART0 (`0x70000000`), 3 Mbaud, with flow control; the line that also loads the chip's first program | Android's `libbt-vendor.so` |
| Language | standard HCI, framing "H4" | same |
| Before the first use | one Spreadtrum command (`fca0`) with settings: phone's address, sleep, radio | same, and `connectivity_configure.ini` |
| Sound for calls | a separate path, not looked at yet | |

## The iOS side

| Part | What it does | Consequence |
|---|---|---|
| `BTServer` (switched off today) | all of Bluetooth above the chip; opens `/dev/uart.bluetooth` or `/dev/cu.bluetooth` and also speaks H4 | we have to offer that device, joined to UART0 |
| `BlueTool` (switched off today) | loads Broadcom firmware into Apple's chips | not needed, but `BTServer` calls it and waits for it: needs a harmless stand-in |
| Broadcom's own commands in `BTServer` | sleep, sound and radio settings | our device has to answer them itself, the chip does not know them |

Apple's device tree sets the iPhone's Bluetooth line to 3,000,000 baud, the same speed as Samsung's.

So the plan is a translator in the kernel between iOS's Bluetooth device and the serial line: standard commands pass through, Broadcom's get an answer, the
Spreadtrum settings are sent first.

## Steps

1. **Done (28 December):** start the chip in TWRP and ask Bluetooth for its version (`tools/bt/id_test.sh`). Answer: Bluetooth 4.0 (HCI version 6), firmware `1380`, status 0, at 3 Mbaud
   and without the settings command. A question right after a reset got no answer, half a second later it did.
2. Send the settings and search for devices in TWRP. Only the number of devices is shown, never names or addresses.
3. UART0 in our kernel at 3 Mbaud, while Wi-Fi runs over SDIO. The chip must not lose Wi-Fi when Bluetooth is used, and the other way round.
4. `/dev/uart.bluetooth`, `BTServer` switched on, the switch in Settings works.
5. Pairing, then sound to a speaker or headphones, then keyboards.

Wi-Fi and Bluetooth share one antenna and the 2.4 GHz band, so both together will be slower than one alone.
