#!/bin/bash
# build.sh LIBS OUT: LIBS = folder with libc.so and libdl.so of the phone's stock firmware (not in this repository)
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd); L=$1; O=$2; X=$D/../../.toolchain/arm-gnu-toolchain-13.2.Rel1-darwin-x86_64-arm-none-eabi/bin/arm-none-eabi-
F=(-march=armv7-a -mthumb -mfloat-abi=softfp -mfpu=vfpv3-d16 -Os -Wall -Wextra -Werror -ffreestanding -fno-builtin -fPIC -fno-short-enums)
for f in gpstest wire; do "${X}gcc" "${F[@]}" -c "$D/$f.c" -o "$O/$f.o"; done
G=$("${X}gcc" "${F[@]}" -print-libgcc-file-name)
"${X}ld" -pie --hash-style=sysv -z max-page-size=4096 --no-warn-mismatch -dynamic-linker /system/bin/linker -e _start -o "$O/gpstest" "$O/gpstest.o" "$L/libc.so" "$L/libdl.so" "$G" --allow-shlib-undefined
"${X}ld" -shared --hash-style=sysv -z max-page-size=4096 --no-warn-mismatch -soname libwire.so -o "$O/libwire.so" "$O/wire.o" "$L/libc.so" "$L/libdl.so" "$G" --allow-shlib-undefined
