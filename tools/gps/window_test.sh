#!/bin/bash
# window_test.sh DIR [SECONDS]: phone in TWRP, near a window.  DIR has dl/ (files of the stock firmware), bin/ (build.sh) and fw/system_etc_gps.xml.
# Everything goes into the phone's memory (TWRP's own /system and /data are not on the storage); it is gone after a restart.
# Shown: satellites and signal strength.  The recording (wire.bin, may contain a position) goes to DIR/rec and is never shown.
set -euo pipefail
D=$1; S=${2:-240}
[ "$(adb get-state 2>/dev/null)" = recovery ] || { echo "The phone is not in TWRP."; exit 1; }
[ "$(adb shell 'grep -cE " /(data|system|tmp) (ext4|f2fs|hfs)" /proc/mounts' | tr -d '\r')" = 0 ] || { echo "/system or /data is on the storage. Nothing was done."; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir -p "$T/lib/hw" "$T/bin" "$T/etc" "$D/rec"
for f in "$D"/dl/*.so; do cp "$f" "$T/lib/"; done; mv "$T/lib/gps.default.so" "$T/lib/hw/"
cp "$D/dl/linker" "$D/dl/gpsd" "$D/bin/gpstest" "$T/bin/"; cp "$D/bin/libwire.so" "$T/lib/"
sed -E 's#(LogDirectory=")[^"]*#\1/tmp/gps/log#; s#((SuplEnable|LbsEnable|HttpSyncLto)=")true#\1false#' "$D/fw/system_etc_gps.xml" > "$T/etc/gps.xml"
cp "$D/fw/system_etc_gps.conf" "$T/etc/gps.conf"
adb shell 'rm -rf /tmp/gps; mkdir -p /tmp/gps/log /system/bin /system/lib /system/etc /data/system/gps /dev/socket' >/dev/null
adb push "$T/lib/." /system/lib >/dev/null 2>&1; adb push "$T/bin/." /system/bin >/dev/null 2>&1; adb push "$T/etc/." /system/etc >/dev/null 2>&1
adb shell "chmod 755 /system/bin/*; date -u $(date -u +%m%d%H%M%Y.%S) >/dev/null
export LD_LIBRARY_PATH=/system/lib
LD_PRELOAD=/system/lib/libwire.so /system/bin/gpsd -c /system/etc/gps.xml >/tmp/gps/gpsd.txt 2>&1 </dev/null & G=\$!
sleep 3; [ -d /proc/\$G ] && echo 'gpsd runs' || { echo 'gpsd stopped:'; head -c 600 /tmp/gps/gpsd.txt; }
/system/bin/gpstest $S 2>&1 </dev/null & P=\$!; N=0
while [ -d /proc/\$P ] && [ \$N -lt $((S + 20)) ]; do sleep 1; N=\$((N+1)); done; kill \$P 2>/dev/null
kill \$G 2>/dev/null; sleep 1; kill -9 \$G 2>/dev/null; echo 0 > /sys/class/sec/gps/GPS_PWR_EN/value; echo \"chip switched off: \$(cat /sys/class/sec/gps/GPS_PWR_EN/value)\"; ls -l /tmp/gps/wire.bin | awk '{print \"recorded bytes\", \$5}'" </dev/null
R="$D/rec/$(date +%H%M%S)"; mkdir -p "$R"; adb pull /tmp/gps "$R" >/dev/null 2>&1 || true
adb shell 'rm -rf /tmp/gps /system/bin /system/lib /system/etc /data/system/gps' >/dev/null; echo "recording kept on the Mac only: $R"
