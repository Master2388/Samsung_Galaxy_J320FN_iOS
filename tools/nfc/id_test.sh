#!/bin/bash
# id_test.sh BIN: phone in TWRP.  Asks the NFC chip who it is (nfcid.c) from the phone's temporary memory; nothing goes to the storage.
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd); X=$D/../../.toolchain/arm-gnu-toolchain-13.2.Rel1-darwin-x86_64-arm-none-eabi/bin/arm-none-eabi-
"${X}gcc" -marm -mcpu=cortex-a7 -mfloat-abi=soft -Os -Wall -Wextra -Werror -nostdlib -static -ffreestanding -Ttext=0x10000 -o "$1/nfcid" "$D/nfcid.c" -lgcc
[ "${2:-}" != build ] || exit 0
[ "$(adb get-state 2>/dev/null)" = recovery ] || { echo "The phone is not in TWRP."; exit 1; }
adb push "$1/nfcid" /tmp/nfcid >/dev/null 2>&1
adb shell 'chmod 755 /tmp/nfcid; ls -l /dev/pn547 2>&1; /tmp/nfcid 2>&1; dmesg | grep -i pn547 | tail -8; rm -f /tmp/nfcid' </dev/null
