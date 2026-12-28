#!/usr/bin/env python3
"""The way back in after a forgotten passcode (Run 282).  The phone must be in TWRP.

    j3passcode.py status    what is stored now (reads only)
    j3passcode.py remove    remove the passcode; photos, notes and settings stay as they are
    j3passcode.py standin   for tests: a stand-in record that locks nothing

The record is one 4 KiB block, the last of the KERNEL partition (tools/xnushim_j3/passrec.h).  Nothing else is written, and the
block is only written when it is empty or holds our record.
"""
import struct
import subprocess
import sys
import tempfile
import zlib

KERNEL = "/dev/block/platform/sdio_emmc/by-name/KERNEL"
START, SECTORS, BS = 159744, 40960, 4096
BLOCK = SECTORS * 512 // BS - 1
KINDS = {0: "no passcode", 1: "stand-in for tests, locks nothing", 2: "a passcode is set", 3: "damaged; the phone starts without a passcode"}


def record(kind):
    r = struct.pack("<4s2I", b"J3PC", 1, kind).ljust(508, b"\0")
    return (r + struct.pack("<I", zlib.crc32(r))).ljust(BS, b"\0")


def kind(block):
    r = block[:512]
    if not any(r):
        return 0
    magic, version, k = struct.unpack_from("<4s2I", r)
    good = magic == b"J3PC" and version == 1 and k in (1, 2) and struct.unpack_from("<I", r, 508)[0] == zlib.crc32(r[:508])
    return k if good else 3


def ours(block):
    return len(block) == BS and (not any(block) or (block[:4] == b"J3PC" and not any(block[512:])))


def adb(*a):
    return subprocess.run(["adb", *a], check=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL, timeout=30).stdout


def read():
    b = adb("exec-out", f"dd if={KERNEL} bs={BS} skip={BLOCK} count=1 2>/dev/null")
    if len(b) != BS:
        raise SystemExit("Could not read the block. Nothing was changed.")
    return b


def check_phone():
    try:
        state = adb("get-state").decode().strip()
    except (subprocess.SubprocessError, OSError):
        state = ""
    if state != "recovery":
        raise SystemExit("The phone is not in TWRP, or not connected. Nothing was changed.")
    place = adb("shell", f"B=$(basename $(readlink -f {KERNEL})); cat /sys/class/block/$B/start /sys/class/block/$B/size").split()
    if place != [str(START).encode(), str(SECTORS).encode()]:
        raise SystemExit("The KERNEL partition is not where it should be. Nothing was changed.")


def write(new):
    old = read()
    if not ours(old):
        raise SystemExit("The block holds something that is not ours. Nothing was changed.")
    if old != new:
        with tempfile.NamedTemporaryFile() as f:        # push: the old adbd in TWRP never ends "cat" from a pipe
            f.write(new)
            f.flush()
            adb("push", f.name, "/tmp/j3pass.bin")
        if adb("exec-out", "cat /tmp/j3pass.bin") != new:
            raise SystemExit("The copy to the phone went wrong. Nothing was changed.")
        adb("shell", f"dd if=/tmp/j3pass.bin of={KERNEL} bs={BS} seek={BLOCK} count=1 conv=notrunc 2>/dev/null; sync; "
                     "echo 3 > /proc/sys/vm/drop_caches; rm /tmp/j3pass.bin")
    if read() != new:
        raise SystemExit("Checked it again: the block is NOT as it should be. Please run this command once more.")


def main():
    what = sys.argv[1] if len(sys.argv) == 2 else ""
    if what not in ("status", "remove", "standin"):
        raise SystemExit(__doc__)
    check_phone()
    if what == "status":
        b = read()
        print("Stored now:", KINDS[kind(b)] if ours(b) else "something that is not ours")
        return
    write(record(1) if what == "standin" else bytes(BS))
    print("Done and checked:", "stand-in stored." if what == "standin" else "the passcode is removed. iOS starts without one.")


if __name__ == "__main__":
    main()
