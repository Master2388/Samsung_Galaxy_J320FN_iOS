#!/bin/bash
# Build and ad-hoc sign the card games. Needs out/iosbin/libSystem.B.dylib from tools/iosbin/build.sh.
set -euo pipefail
DIR=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$DIR/../.." && pwd); OUT="$ROOT/out/cards"; mkdir -p "$OUT"
CF=(--target=armv7-apple-ios9.0 -mthumb -Os -Wall -Werror -Wno-incompatible-sysroot -fno-stack-protector -fno-builtin)
LF=(-arch armv7 -ios_version_min 9.0)
SYS="$ROOT/out/iosbin/libSystem.B.dylib"
clang "${CF[@]}" -c "$DIR/cards.c" -o "$OUT/cards.o"
SYMS=$(nm -u "$OUT/cards.o" | sed 's/^ *U *//;s/^_//' | sort -u)
stub() { # name install_name pattern
    local s
    for s in $(grep -E "$3" <<< "$SYMS"); do case $s in k*) echo "void *$s;";; *) echo "void $s(void){}";; esac; done > "$OUT/$1.c"
    clang "${CF[@]}" -c "$OUT/$1.c" -o "$OUT/$1.o"
    /usr/bin/ld "${LF[@]}" -dylib -install_name "$2" -o "$OUT/$1.dylib" "$OUT/$1.o" "$SYS"
}
F=/System/Library/Frameworks
stub objc /usr/lib/libobjc.A.dylib '^(objc|object|class|sel)_'

stub uikit $F/UIKit.framework/UIKit '^UI'

stub cg $F/CoreGraphics.framework/CoreGraphics '^CG'
stub sys /usr/lib/libSystem.B.dylib '^(snprintf|open|close|read|mkdir|write|getenv|arc4random|memcpy|memset|__.*)$'
/usr/bin/ld "${LF[@]}" -execute -pie -o "$OUT/cards" "$OUT/cards.o" "$OUT"/{objc,uikit,cg,sys}.dylib "$SYS"
python3 "$ROOT/tools/codesign.py" "$OUT/cards" --ident com.apple.tips --ent "$DIR/../cube/cube.ent" | tee "$OUT/cards.cdhash"
