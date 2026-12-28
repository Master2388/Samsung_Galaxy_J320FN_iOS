#!/bin/bash
# Build and ad-hoc sign libj3motion.dylib. Needs out/iosbin/libSystem.B.dylib (tools/iosbin/build.sh) and libobjc_stub.dylib (build_probe.sh).
set -euo pipefail
DIR=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$DIR/../.." && pwd); O="$ROOT/out/iosbin"
clang --target=armv7-apple-ios9.0 -mthumb -Os -Wall -Wextra -Werror -Wno-incompatible-sysroot -fno-stack-protector -fno-builtin -c "$DIR/j3motion.c" -o "$O/j3motion.o"
/usr/bin/ld -arch armv7 -ios_version_min 9.0 -dylib -install_name /usr/lib/libj3motion.dylib -o "$O/libj3motion.dylib" "$O/j3motion.o" "$O/libobjc_stub.dylib" "$O/libSystem.B.dylib"
python3 "$ROOT/tools/codesign.py" "$O/libj3motion.dylib" --ident com.j3.motion
