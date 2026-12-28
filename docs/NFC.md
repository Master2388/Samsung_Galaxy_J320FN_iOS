# NFC: what is known, and the plan

State: 28 December 2026. **The chip has not answered yet: TWRP cannot reach it** (28 December, see step 1). Read on the Mac: Samsung's public kernel (GPL-2.0, branch 3.10.100), the
device tree rev05 and the stock firmware's NFC settings.

## The hardware

| Part | Value | Source |
|---|---|---|
| Chip | NXP PN547 by its driver; the stock firmware also carries a file for the PN548AD, so the first test asks the chip itself | device tree, firmware |
| Connection | I2C bus 3 (`0x70800000`), address `2B` | device tree |
| "I have something to say" | GPIO 51 | device tree |
| On / off (VEN) | GPIO 85 | device tree |
| Firmware download mode | GPIO 89, stays off | device tree |
| Supply for its pins | GPIO 87 | device tree |
| Asks for the phone's clock | GPIO 96 | device tree |
| Language | NCI, the public standard of the NFC Forum: 3 bytes of head, then data | stock settings |

Switching on is simple: firmware pin low, VEN high, 5 ms. Radio settings for this antenna are in Samsung's settings file, which stays out of this repository.

## The iOS side

iOS 9.3.5 on the iPhone 4s has no NFC at all: no service, no app interface. So nothing in iOS has to be replaced, but everything has to be our own:
a small service that talks to the chip, and an app that shows what was read. Apple Pay stays out of reach (`docs/MILESTONES.md`, "Out of scope").

## Steps

1. **Tried, no result:** asking the chip for its version in TWRP (`tools/nfc/id_test.sh`). TWRP's kernel has neither the NFC driver nor I2C bus 3 in its device tree,
   so this says nothing about the chip. The same question has to come from our own kernel (step 3 first). That the chip is in this phone is still a guess from the model name and firmware.
2. Radio on in TWRP: clock, antenna settings, look for a tag. Only the kind of tag is shown, never its number.
3. The same from iOS: I2C bus 3 and the five pins in our kernel code, passed to a program. The other I2C buses already work this way.
4. Service and app: read the text or link on a tag, with a buzz when one is found.
5. Later: writing tags. Card emulation is not planned.
