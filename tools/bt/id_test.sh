#!/bin/bash
# id_test.sh FW BIN: phone in TWRP.  Starts the shared Wi-Fi and Bluetooth chip from temporary memory (tools/wifi/wcnload.c) and asks
# Bluetooth for its version.  Always switches the chip off again; nothing goes to the storage.
# FW = folder with sc2331_fdl.bin, sc2331_fw.bin and rfpara.bin (not in this repository)
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd); X=$D/../../.toolchain/arm-gnu-toolchain-13.2.Rel1-darwin-x86_64-arm-none-eabi/bin/arm-none-eabi-
"${X}gcc" -marm -mcpu=cortex-a7 -mfloat-abi=soft -Os -Wall -Wextra -nostdlib -static -ffreestanding -Ttext=0x10000 -o "$2/wcnload" "$D/../wifi/wcnload.c" -lgcc
[ "${3:-}" != build ] || exit 0
[ "$(adb get-state 2>/dev/null)" = recovery ] || { echo "The phone is not in TWRP."; exit 1; }
adb push "$2/wcnload" /tmp/wcnload >/dev/null 2>&1; adb push "$1/sc2331_fdl.bin" /tmp/fdl.bin >/dev/null 2>&1
adb push "$1/sc2331_fw.bin" /tmp/fw.bin >/dev/null 2>&1; adb push "$1/rfpara.bin" /tmp/rf.bin >/dev/null 2>&1
adb shell 'chmod 755 /tmp/wcnload; touch /tmp/bt.on; /tmp/wcnload 2>&1; rm -f /tmp/wcnload /tmp/fdl.bin /tmp/fw.bin /tmp/rf.bin /tmp/bt.on' </dev/null
