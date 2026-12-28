# pose.sh: six positions with spoken prompts, only reads the two sensors
[ "$(adb get-state)" = recovery ] || { echo "phone not in TWRP"; exit 1; }
k=0; one() { k=$((k+1)); echo ">>> $k of 6: $1"; say "$1" 2>/dev/null; sleep 3
 adb shell 'for i in 1 2 3 4; do echo "$(cat /sys/class/sensors/accelerometer_sensor/raw_data) prox $(cat /sys/class/sensors/proximity_sensor/raw_data)"; done' | tr -d '\r' | sort | uniq -c; }
one "Hold the phone upright, screen facing you"
one "Turn it on its side, top of the phone to the left"
one "Now on the other side, top of the phone to the right"
one "Upside down, home button at the top"
one "Lay it flat, screen down"
one "Screen up again, and cover the ear speaker with your hand"
echo FINISHED; say "Finished. Thank you." 2>/dev/null
