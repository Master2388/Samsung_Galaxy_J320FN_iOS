# prox.sh: switches the proximity sensor on with Samsung's driver, reads it for half a minute, switches it off again (never touches prox_cal)
E=/sys/class/input/input4/enable; D=/sys/class/sensors/proximity_sensor
[ "$(adb get-state)" = recovery ] || { echo "phone not in TWRP"; exit 1; }
[ "$(adb shell cat /sys/class/input/input4/name | tr -d '\r')" = proximity_sensor ] || { echo wrong input; exit 1; }
trap 'adb shell "echo 0 > $E"; echo "off again: enable=$(adb shell cat $E | tr -d "\r")"' EXIT
g() { adb shell 'mount | grep -q debugfs && cat /sys/kernel/debug/gpio 2>/dev/null | grep -iE "prox|cm36|i2c|sda|scl|-(8|9|10|95|141) "; grep -i prox /proc/interrupts' | tr -d '\r'; }
echo "== off"; g
say "Proximity test. Put the phone in front of you, screen up, nothing above it." ; sleep 3
adb shell "echo 1 > $E"; echo "enable=$(adb shell cat $E | tr -d '\r') thresholds $(adb shell cat $D/thresh_high | tr -d '\r')"; echo "== on"; g
r() { say "$1"; sleep 2; echo ">>> $1"; adb shell "for i in 1 2 3 4 5 6 7 8 9 10; do echo \$(cat $D/raw_data) near=\$(cat $D/state); done" | tr -d '\r' | sort | uniq -c; }
r "Keep your hands away"
r "Now cover the ear speaker with your hand, touching the glass"
r "Hand away"
r "Hold your hand about three centimetres above the ear speaker"
r "Hand away again"
g
say "Finished. Thank you."
