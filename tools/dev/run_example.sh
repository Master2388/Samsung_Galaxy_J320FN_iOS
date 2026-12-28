cd "$(git rev-parse --show-toplevel)"; K=$PWD/out/keep; O=out/iosbin; B=out/ios-gl/Mali400GLDriverEX.bundle/Mali400GLDriverEX; LD=(/usr/bin/ld -arch armv7 -ios_version_min 9.0)
h() { grep -oE '[0-9a-f]{40}' | tail -1; }
clang --target=armv7-apple-ios9.0 -mthumb -O2 -Wall -Werror -Wno-incompatible-sysroot -fno-stack-protector -fno-builtin -c tools/iosbin/j3wifid.c -o $O/j3wifid.o && "${LD[@]}" -dylib -install_name /usr/lib/libj3wifid.dylib -o $O/libj3wifid.dylib $O/j3wifid.o $O/libobjc_stub.dylib $O/libSystem.B.dylib 2>$K/ld.log || { cat $K/ld.log; echo BUILD FAILED wifid; exit 1; }
bash gpu/ios-gl/build.sh > $K/gl291.log 2>&1 || { grep -n error $K/gl291.log; exit 1; }
grep -nE '(gles_mesa|bb_stuck).*warning' $K/gl291.log | head -5
HW=$(python3 tools/codesign.py $O/libj3wifid.dylib --ident com.j3.wifid | h); HB=$(h < out/ios-gl/bundle.cdhash); [ ${#HB}${#HW} = 4040 ] || exit 1
HB=$HB HW=$HW python3 - <<'Q' || exit 1
import os,re
p='tools/iosbin/probe-trust-cache.txt';t=open(p).read()
t,n=re.subn(r'# Mali400GLDriverEX\.bundle[^\n]*\n[0-9a-f]{40}','# Mali400GLDriverEX.bundle (Run291: also tells what waits for backboardd)\n'+os.environ['HB'],t);assert n==1
t,n=re.subn(r'(# /usr/lib/libj3wifid\.dylib) \(Run29(?:0|1)[^\n]*\n[0-9a-f]{40}',lambda m:m[1]+' (Run291: map pictures between two colour formats)\n'+os.environ['HW'],t);assert n==1
open(p,'w').write(t)
Q
rm -f out/xnu-boot.img
(J3_MEM=max bash $K/build.sh 291 > $K/build291.log 2>&1) & (bash $K/image.sh 291 290 $B System/Library/Extensions/Mali400GLDriverEX.bundle/Mali400GLDriverEX $O/libj3wifid.dylib usr/lib/libj3wifid.dylib > $K/image291.log 2>&1) & wait
grep -nE 'error|warning: unused|FAIL|Assert' $K/build291.log | head; tail -14 $K/build291.log | grep -v 'entry symbol' | cut -c1-300; grep -E '^(Ran|OK)|1 GB form' $K/build291.log; tail -4 $K/image291.log | cut -c1-150; diff $K/td290.txt $K/td291.txt | grep -v fseventsd | grep '^[<>]' | cut -c1-130
