# earpiece test in TWRP: two beeps, quiet then a little louder; everything lives in /tmp of TWRP, nothing stays
K=$(git rev-parse --show-toplevel)/out/keep/hp
[ "$(adb get-state)" = recovery ] || exit 1
adb push $K/sndtest /tmp/sndtest >/dev/null && adb shell chmod 755 /tmp/sndtest || exit 1
one() {   # name, level, volume
  echo "== $1"
  adb shell "/tmp/sndtest play level=$2 'Earpiece Function=1' 'EAR Playback Volume=$3' 'DACL Playback Volume=5'; rm -f /tmp/x" > $K/$1.txt 2>&1
  grep -E 'played|not|unknown|no ' $K/$1.txt; grep -cE '^(0x)?[0-9a-f]{8} ' $K/$1.txt
}
one ear1 1 6
sleep 3
one ear2 2 10
adb shell rm /tmp/sndtest
