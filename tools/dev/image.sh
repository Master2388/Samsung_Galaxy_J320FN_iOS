# image.sh N LAST new-file path-in-system [new-file path ...] : puts files into the SYSTEM image, checks it and keeps a copy for run N
cd "$(git rev-parse --show-toplevel)" || exit 1
K=$PWD/out/keep; N=$1; L=$2; shift 2
A="-imagekey diskimage-class=CRawDiskImage -nobrowse"
cmp out/rootfs-j3.hfsx out/rootfs-j3-run$L.hfsx || exit 1
hdiutil attach out/rootfs-j3.hfsx $A -mountpoint $K/rw -owners off </dev/null > $K/att.log || exit 1
D=$(awk '{print $1}' $K/att.log | tail -1); mount -u -o noatime,nobrowse,noowners $K/rw
while [ $# -gt 1 ]; do
  if [ "$1" = on ]; then [ -f "$K/rw/$2.disabled" ] && [ ! -e "$K/rw/$2" ] && mv "$K/rw/$2.disabled" "$K/rw/$2" && echo "on: $2" || { echo "cannot switch on $2"; exit 1; }; shift 2; continue; fi   # on path: rename path.disabled
  if [ "$1" = off ]; then [ -f "$K/rw/$2" ] && [ ! -e "$K/rw/$2.disabled" ] && mv "$K/rw/$2" "$K/rw/$2.disabled" && echo "off: $2" || { echo "cannot switch off $2"; exit 1; }; shift 2; continue; fi   # off path
  P=${2#+}
  if [ "$P" != "$2" ]; then [ -e "$K/rw/$P" ] && { echo "exists: $P"; exit 1; }; : > "$K/rw/$P"; chmod 644 "$K/rw/$P"; fi   # +path: a new file
  [ -f "$K/rw/$P" ] && cat "$1" > "$K/rw/$P" && cmp "$1" "$K/rw/$P" && echo "in: $P"
  shift 2
done
sync; hdiutil detach $D | tail -1
cp -c out/rootfs-j3.hfsx out/rootfs-j3-run$N.hfsx
hdiutil attach out/rootfs-j3-run$N.hfsx -readonly $A -mountpoint $K/ra -owners on </dev/null > $K/at2.log || exit 1
python3 -I $K/tree.py $K/ra > $K/td$N.txt; hdiutil detach $(awk '{print $1}' $K/at2.log | tail -1) | tail -1
diff $K/td$L.txt $K/td$N.txt | grep '^[<>]' | grep -v fseventsd | cut -c1-150
/usr/local/bin/python3 -I $K/tools/growcheck.py out/rootfs-j3.hfsx | tail -1 | cut -c1-150
cmp out/rootfs-j3.hfsx out/rootfs-j3-run$N.hfsx && echo "image $N ready"
