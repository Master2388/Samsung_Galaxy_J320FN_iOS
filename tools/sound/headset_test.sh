# headset test in TWRP: its microphone (only loudness numbers are printed, nothing is kept) and its button; everything lives in /tmp of TWRP
K=$(git rev-parse --show-toplevel)/out/keep/hp; S=${2:-25}
count() { echo; echo ">>> $1"; say "$1" 2>/dev/null; for i in 3 2 1; do printf '%s ' $i; say $i 2>/dev/null; sleep 0.4; done; echo NOW; }
[ "$(adb get-state)" = recovery ] || exit 1
P=$(adb shell 'for s in /sys/class/switch/*; do echo "$(cat $s/name 2>/dev/null)=$(cat $s/state 2>/dev/null)"; done' | tr -d '\r' | tr '\n' ' '); echo "plug: $P"
case "$P" in *h2w=1*) ;; *) echo "no headset with microphone seen"; [ "$1" = force ] || exit 1;; esac
adb push $K/sndtest /tmp/sndtest >/dev/null && adb shell chmod 755 /tmp/sndtest || exit 1
one() {   # name, controls: 4 s
  echo "== $1 now"
  adb shell "/tmp/sndtest record $2" > $K/$1.txt 2>&1
  grep -vE '^0x|^[0-9a-f]{8} ' $K/$1.txt
}
G="'ADCL Capture Volume=40' 'ADCR Capture Volume=40'"
H="'HP Mic Function=1' 'ADCL Mixer HPMICADCL Switch=1' 'ADCR Mixer HPMICADCR Switch=1' 'HEADMIC Boost=3'"
if [ "$1" != button ]; then
  count "1 of 4: stay QUIET for 4 seconds"; one hsquiet "$H $G"
  count "2 of 4: SPEAK LOUDLY, with the microphone of the cable right at your mouth, 4 seconds"; one hsspeak "$H $G"
  count "3 of 4: SPEAK just as loudly into the bottom of the PHONE, 4 seconds"
  one hsmain "'Mic Function=1' 'ADCL Mixer MainMICADCL Switch=1' 'ADCR Mixer MainMICADCR Switch=1' 'MIC Boost=3' $G"
fi
count "4 of 4: press each button of the cable 3 times, slowly, from top to bottom ($S seconds)"
E=$(adb shell 'for e in /sys/class/input/input*; do [ "$(cat $e/name)" = headset-keyboard ] && ls $e | grep ^event; done' | tr -d '\r')
adb shell "cat /dev/input/$E > /tmp/ev.bin & P=\$!; sleep $S; kill \$P; grep -E 'headset_button|headset_detect' /proc/interrupts" | tr -d '\r' | cut -c1-90 | tee $K/hsbutton.txt
adb pull /tmp/ev.bin $K/ev.bin >/dev/null 2>&1; adb shell rm -f /tmp/ev.bin
python3 -I -c "
import struct,sys
d=open(sys.argv[1],'rb').read();n=0
for i in range(0,len(d)-15,16):
    s,u,t,c,v=struct.unpack('<IIHHi',d[i:i+16])
    if t: n+=1;print('%d.%03d type %d code %d value %d'%(s%1000,u//1000,t,c,v))
print('events',n)" $K/ev.bin | tee -a $K/hsbutton.txt
adb shell "dmesg | grep -iE 'headset' | grep -iE 'adc|button|type|pole|key' | tail -40" | tr -d '\r' > $K/hsdmesg.txt; wc -l < $K/hsdmesg.txt
adb shell rm -f /tmp/sndtest
echo; echo "FINISHED"; say "Finished. Thank you."
