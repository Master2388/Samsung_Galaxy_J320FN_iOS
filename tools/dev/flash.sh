set -euo pipefail
S=$1; B=/dev/block/platform/sdio_emmc/by-name
[ "$(adb get-state)" = recovery ]
SZ=$(stat -f %z out/xnu-boot.img); N=$(( (SZ+4095)/4096 ))
rd(){ adb exec-out "dd if=$B/KERNEL bs=4096 count=$N 2>/dev/null" > "$1"; truncate -s $SZ "$1" 2>/dev/null || python3 -c "import os,sys;os.truncate(sys.argv[1],$SZ)" "$1"; }
O=$S/base/xnu-boot-run291.img; OZ=$(stat -f %z $O)   # the old kernel at its own length: the new one can be longer or shorter
adb exec-out "dd if=$B/KERNEL bs=4096 count=$(( (OZ+4095)/4096 )) 2>/dev/null" > $S/base/kernel-before.img; python3 -c "import os,sys;assert os.path.getsize(sys.argv[1])>=$OZ;os.truncate(sys.argv[1],$OZ)" $S/base/kernel-before.img
cmp $S/base/kernel-before.img $O; echo "device KERNEL = Run291"
python3 $S/tools/precheck.py
echo "== KERNEL"
adb push out/xnu-boot.img /tmp/xnu-boot.img
adb shell "dd if=/tmp/xnu-boot.img of=$B/KERNEL bs=4096 && sync"
rd $S/base/kernel-after.img
cmp $S/base/kernel-after.img out/xnu-boot.img; echo "KERNEL verified"
echo "== SYSTEM"
python3 tools/j3flash_diff.py SYSTEM out/rootfs-j3-run291.hfsx out/rootfs-j3.hfsx
echo ALL DONE
