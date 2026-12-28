# pt.sh: proxtest in TWRP: first the suspected fault, then the repaired way
cd "$(git rev-parse --show-toplevel)"; [ "$(adb get-state)" = recovery ] || exit 1
[ "$(adb shell cat /sys/class/input/input4/enable | tr -d '\r')" = 0 ] || { echo "Samsung's driver is using the sensor"; exit 1; }
adb push out/proxtest /tmp/proxtest >/dev/null 2>&1; adb shell chmod 755 /tmp/proxtest
echo "== old"; adb shell /tmp/proxtest old | tr -d '\r'
say "Hold your hand on the ear speaker, and take it away again, a few times."; echo "== new"; adb shell /tmp/proxtest new | tr -d '\r'
adb shell 'rm /tmp/proxtest; devmem 0x40280400; dmesg | grep -iE "i2c-gpio|cm36672p" | tail -3 | cut -c1-140'; say "Finished. Thank you."
