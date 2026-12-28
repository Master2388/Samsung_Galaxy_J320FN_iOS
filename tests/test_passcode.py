"""tools/j3passcode.py against the kernel's reader (passrec.h), and with a pretended phone."""
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import j3passcode as jp  # noqa: E402


class Phone:
    def __init__(self, block, state=b"recovery\n", start=b"159744"):
        self.block, self.state, self.start, self.tmp, self.writes = block, state, start, b"", 0

    def __call__(self, *a):
        c = a[-1]
        if a[0] == "get-state":
            return self.state
        if "/sys/class/block" in c:
            return self.start + b"\n40960\n"
        if a[0] == "push":
            self.tmp = open(a[1], "rb").read()
        elif c.startswith("cat "):
            return self.tmp
        elif " of=" in c:
            assert "seek=5119 count=1" in c
            self.block, self.writes = self.tmp, self.writes + 1
        else:
            assert "skip=5119 count=1" in c
            return self.block
        return b""


def run(phone, what):
    with mock.patch.object(jp, "adb", phone), mock.patch.object(sys, "argv", ["x", what]), mock.patch("builtins.print"):
        jp.main()


class PasscodeTests(unittest.TestCase):
    def test_same_as_kernel(self):
        with tempfile.TemporaryDirectory() as d:
            exe, f = d + "/t", d + "/r"
            subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wextra", ROOT + "/tests/passrec_test.c", "-o", exe], check=True)
            subprocess.run([exe], check=True, stdout=subprocess.DEVNULL)
            bad = bytearray(jp.record(2)); bad[100] ^= 1
            for r in (bytes(4096), jp.record(1), jp.record(2), jp.record(7), bytes(bad), b"\xff" * 4096):
                open(f, "wb").write(r)
                self.assertEqual(int(subprocess.run([exe, f], check=True, stdout=subprocess.PIPE).stdout), jp.kind(r))

    def test_real_record(self):
        """What the kernel stores can be checked with Python's own PBKDF2, and the tool knows and removes it."""
        with tempfile.TemporaryDirectory() as d:
            exe, f = d + "/t", d + "/r"
            subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wextra", ROOT + "/tests/passcode_test.c", "-o", exe], check=True)
            subprocess.run([exe, f], check=True)
            r = open(f, "rb").read()
        rounds, changes = struct.unpack_from("<2I", r, 16)
        self.assertEqual((rounds, changes, r[24:40]), (20000, 7, b"saltsaltsaltsalt"))
        self.assertEqual(r[40:72], hashlib.pbkdf2_hmac("sha256", b"2580", r[24:40], rounds))
        self.assertFalse(any(r[72:508]) or any(r[12:16]))
        p = Phone(r + bytes(4096 - 512))
        self.assertEqual(jp.kind(p.block), 2)
        run(p, "remove")
        self.assertEqual(p.block, bytes(4096))

    def test_remove(self):
        bad = bytearray(jp.record(2)); bad[100] ^= 1
        for r in (jp.record(1), jp.record(2), bytes(bad)):
            p = Phone(r)
            run(p, "remove")
            self.assertEqual((p.block, p.writes), (bytes(4096), 1))
        p = Phone(bytes(4096))
        run(p, "remove"); run(p, "status")
        self.assertEqual(p.writes, 0)
        run(p, "standin")
        self.assertEqual(jp.kind(p.block), 1)

    def test_refuses(self):
        for p in (Phone(b"\x55" * 4096), Phone(jp.record(2), state=b"device\n"), Phone(jp.record(2), start=b"1"), Phone(b"")):
            with self.assertRaises(SystemExit):
                run(p, "remove")
            self.assertEqual(p.writes, 0)


if __name__ == "__main__":
    unittest.main()
