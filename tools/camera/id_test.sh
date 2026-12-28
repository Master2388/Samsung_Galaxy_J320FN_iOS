#!/bin/bash
# id_test.sh LIBS BIN: phone in TWRP.  Runs camid from the phone's temporary memory; nothing goes to the storage.
# LIBS = libraries and linker of the stock firmware, BIN = output of build.sh
set -euo pipefail
[ "$(adb get-state 2>/dev/null)" = recovery ] || { echo "The phone is not in TWRP."; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
for f in libc.so libdl.so libm.so linker; do [ -f "$1/$f" ] && cp "$1/$f" "$T/"; done; cp "$2/camid" "$T/"
adb shell 'rm -rf /tmp/cam; mkdir -p /tmp/cam' </dev/null >/dev/null; adb push "$T/." /tmp/cam >/dev/null 2>&1
adb shell 'chmod 755 /tmp/cam/*; ls /dev/sprd_sensor /dev/sprd_image /dev/sprd_isp 2>&1; cd /tmp/cam; LD_LIBRARY_PATH=/tmp/cam ./camid 2>&1 </dev/null; dmesg | grep -iE "s5k|sensor.*(err|fail)" | tail -12; rm -rf /tmp/cam' </dev/null
