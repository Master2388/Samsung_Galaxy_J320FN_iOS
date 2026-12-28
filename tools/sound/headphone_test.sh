# headphone test in TWRP: is the plug seen, then a quiet beep left and one right; everything lives in /tmp of TWRP, nothing stays
K=$(git rev-parse --show-toplevel)/out/keep/hp
[ "$(adb get-state)" = recovery ] || exit 1
echo "plug: $(adb shell 'for s in /sys/class/switch/*; do echo "$(cat $s/name 2>/dev/null)=$(cat $s/state 2>/dev/null)"; done' | tr -d '\r' | tr '\n' ' ')"
[ "$1" = plug ] && exit 0
adb push $K/sndtest /tmp/sndtest >/dev/null && adb shell chmod 755 /tmp/sndtest || exit 1
one() {   # name, side, mixer; the two sides one after the other
  echo "== $1"
  adb shell "/tmp/sndtest play level=1 side=$2 'HeadPhone Function=1' 'HPL Mixer DACLHPL Switch=1' 'HPR Mixer DACRHPR Switch=1' 'HPL Playback Volume=3' 'HPR Playback Volume=3' 'DACL Playback Volume=5' 'DACR Playback Volume=5'; rm -f /tmp/x" > $K/$1.txt 2>&1
  grep -E 'played|not|unknown|no ' $K/$1.txt; grep -cE '^(0x)?[0-9a-f]{8} ' $K/$1.txt
}
one hpleft 1
sleep 3
one hpright 2
adb shell rm /tmp/sndtest
