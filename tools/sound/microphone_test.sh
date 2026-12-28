# microphone test in TWRP: beep from the speaker while the microphone listens; everything lives in /tmp of TWRP
K=$(git rev-parse --show-toplevel)/out/keep/hp
[ "$(adb get-state)" = recovery ] || exit 1
adb push $K/sndtest /tmp/sndtest >/dev/null && adb shell chmod 755 /tmp/sndtest
adb shell '/tmp/sndtest list' > $K/controls.txt; true
one() {   # name, controls
  echo "== $1"
  adb shell "/tmp/sndtest record $2 > /tmp/rec.txt 2>&1 & sleep 1.5; /tmp/sndtest play level=4 'Speaker Function=1' 'SPKL Mixer DACLSPKL Switch=1' 'SPKL Playback Volume=8' 'DACL Playback Volume=7' > /tmp/play.txt 2>&1; wait; cat /tmp/rec.txt; grep -E 'played|not|unknown|no ' /tmp/play.txt; rm /tmp/rec.txt /tmp/play.txt" > $K/$1.txt
  grep -vE '^0x|^[0-9a-f]{8} ' $K/$1.txt
}
M="'Mic Function=1' 'ADCL Mixer MainMICADCL Switch=1' 'ADCR Mixer MainMICADCR Switch=1' 'MIC Boost=3'"
one main12 "$M 'ADCL Capture Volume=12' 'ADCR Capture Volume=12'"
one main40 "$M 'ADCL Capture Volume=40' 'ADCR Capture Volume=40'"
one aux40 "'Aux Mic Function=1' 'ADCL Mixer AuxMICADCL Switch=1' 'ADCR Mixer AuxMICADCR Switch=1' 'AUXMIC Boost=3' 'ADCL Capture Volume=40' 'ADCR Capture Volume=40'"
adb shell rm /tmp/sndtest
