#!/usr/bin/env python3
"""Host-side tests for the image tools and the RAM-log format."""

import io
import os
import struct
import sys
import tarfile
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import check_image  # noqa: E402
import dt  # noqa: E402
import ios_fw  # noqa: E402
import j3flash  # noqa: E402
import j3log  # noqa: E402
import j3ptable  # noqa: E402
import mkbootimg  # noqa: E402
import mkxnu_j3  # noqa: E402


class BootImageTests(unittest.TestCase):
    def test_header_matches_stock_j320fn(self):
        kernel = bytes(range(256)) * 10  # 2560 bytes -> 2 pages
        img = mkbootimg.build_bootimg(kernel, cmdline="console=ttyS1,115200n8")
        (magic, ksize, kaddr, rsize, raddr, ssize, saddr, taddr, page,
         dtsize, unused, name, cmdline, _) = struct.unpack_from(
            mkbootimg.HEADER_FMT, img, 0)
        self.assertEqual(magic, b"ANDROID!")
        self.assertEqual(ksize, len(kernel))
        # Stock SM-J320FN boot.img (LMY47V) fields:
        self.assertEqual(kaddr, 0x8000)
        self.assertEqual(raddr, 0x1000000)
        self.assertEqual(saddr, 0xF00000)
        self.assertEqual(taddr, 0x100)
        self.assertEqual(page, 2048)
        self.assertEqual(rsize, 0)
        self.assertEqual(ssize, 0)
        self.assertEqual(dtsize, 0)
        self.assertEqual(unused, 0)
        self.assertEqual(cmdline.rstrip(b"\0"), b"console=ttyS1,115200n8")
        self.assertEqual(len(img), 2048 + 4096 + len(b"SEANDROIDENFORCE"))
        self.assertTrue(img.endswith(b"SEANDROIDENFORCE"))

    def test_optional_components_and_no_footer(self):
        img = mkbootimg.build_bootimg(
            b"K" * 100, ramdisk=b"R" * 3000, dt=b"D" * 50,
            seandroid=False, page_size=4096)
        self.assertEqual(len(img), 4096 + 4096 + 4096 + 4096)
        self.assertFalse(img.endswith(b"SEANDROIDENFORCE"))
        self.assertEqual(img[:8], b"ANDROID!")

    def test_odin_tar(self):
        blob = b"ANDROID!" + b"\0" * 100
        tar = mkbootimg.make_odin_tar(blob)
        with tarfile.open(fileobj=io.BytesIO(tar), mode="r:") as tf:
            names = tf.getnames()
            self.assertEqual(names, ["boot.img"])
            self.assertEqual(tf.extractfile("boot.img").read(), blob)

    def test_check_boot_accepts_valid_image(self):
        with tempfile.TemporaryDirectory() as td:
            path = os.path.join(td, "boot.img")
            img = mkbootimg.build_bootimg(b"kernel" * 1000)
            with open(path, "wb") as f:
                f.write(img)
            self.assertEqual(check_image.check_boot(path), 0)

    def test_check_boot_rejects_missing_footer(self):
        with tempfile.TemporaryDirectory() as td:
            path = os.path.join(td, "boot.img")
            img = mkbootimg.build_bootimg(b"kernel", seandroid=False)
            with open(path, "wb") as f:
                f.write(img)
            with self.assertRaises(SystemExit):
                check_image.check_boot(path)


class IosFwTests(unittest.TestCase):
    def test_lzss_roundtrip_reference_vector(self):
        pos = 4096 - 18
        enc = bytes([0b0111, ord("a"), ord("b"), ord("c"),
                     pos & 0xFF, ((pos >> 4) & 0xF0) | 0])
        self.assertEqual(ios_fw.lzss_decode(enc, 6), b"abcabc")

    def test_aes_cbc_decrypt_with_cryptography_or_openssl(self):
        # NIST AES-128-CBC single-block vector (zero key/iv, zero plaintext)
        key = "00" * 16
        iv = "00" * 16
        ct = bytes.fromhex("66e94bd4ef8a2c3b884cfa59ca342b2e")
        self.assertEqual(ios_fw.aes_cbc_decrypt(ct, key, iv), b"\0" * 16)


class PartitionMapTests(unittest.TestCase):
    def test_sizes_match_board_config(self):
        self.assertEqual(j3ptable.part_size("KERNEL"), 20971520)
        self.assertEqual(j3ptable.part_size("RECOVERY"), 20971520)
        self.assertEqual(j3ptable.part_size("CACHE"), 209715200)
        self.assertEqual(j3ptable.part_size("SYSTEM"), 2147483648)
        self.assertEqual(j3ptable.part_size("userdata"), 5272240128)
        self.assertEqual(j3ptable.part_size("HIDDEN"), 41943040)

    def test_partitions_contiguous_and_non_overlapping(self):
        order = sorted(j3ptable.PARTITIONS, key=lambda p: p[1])
        for (n1, a1, b1), (n2, a2, b2) in zip(order, order[1:]):
            self.assertEqual(b1 + 1, a2)
            self.assertLess(a1, b1)
            self.assertLess(b2, 15245312)

    def test_flash_refuses_protected_and_oversized(self):
        with tempfile.TemporaryDirectory() as td:
            small = os.path.join(td, "small.img")
            with open(small, "wb") as f:
                f.write(b"A" * 1024)
            with self.assertRaises(SystemExit):
                j3flash.flash("efs", small, skip_verify=True)
            with self.assertRaises(SystemExit):
                j3flash.flash("SBOOT", small, skip_verify=True)
            with self.assertRaises(SystemExit):
                j3flash.flash("../KERNEL", small, skip_verify=True)
            big = os.path.join(td, "big.img")
            with open(big, "wb") as f:
                f.truncate(j3ptable.part_size("KERNEL") + 1)
            with self.assertRaises(SystemExit):
                j3flash.flash("KERNEL", big, skip_verify=True)


class RamlogTests(unittest.TestCase):
    def make_dump(self, text: bytes, ring_size: int = 1024) -> bytes:
        ring = bytearray(ring_size)
        pos = 0
        for b in text:
            ring[pos % ring_size] = b
            pos += 1
        hdr = struct.pack(j3log.HDR_FMT, j3log.MAGIC, 1, ring_size, pos, 2, 0)
        hdr = hdr + b"\0" * (j3log.HDR_LEN - len(hdr))
        return hdr + bytes(ring)

    def test_decode_wrapped_ring(self):
        text = b"line1\nline2\nline3\n"
        data = self.make_dump(text, ring_size=12)
        info, out = j3log.decode(data)
        self.assertEqual(info["restarts"], 2)
        self.assertEqual(out, text[-12:])

    def test_decode_unwrapped_ring(self):
        text = b"hello j3boot\n"
        data = self.make_dump(text, ring_size=64)
        info, out = j3log.decode(data)
        self.assertEqual(out, text)
        self.assertEqual(info["write_pos"], len(text))

    def test_bad_magic(self):
        with self.assertRaises(ValueError):
            j3log.decode(b"\0" * 128)



class CpuTests(unittest.TestCase):
    """Cores 2 and 3 in the device tree (mkxnu_j3.dt_add_cpus)."""

    @staticmethod
    def node(name, *children, **props):
        return {"props": [("name", name.encode() + b"\0")] + [(k.replace("_", "-"), v) for k, v in props.items()],
                "children": list(children)}

    def tree(self):
        w = lambda *v: struct.pack(f"<{len(v)}I", *v)  # noqa: E731
        cpu = [self.node(f"cpu{n}", reg=w(n), interrupts=w(0xc0 + 2 * n, 0x87 + 4 * n, 0xc1 + 2 * n), state=b"odd") for n in (0, 1)]
        for n in (0, 1):
            cpu[n]["props"] += [("AAPL,phandle", w(7 + n << 24)), ("function-enable_core", w(0x10000000, 1, 1 << n)),
                                ("function-ipi_dispatch", w(0x0e000000, 2, 0xc0 + 2 * n)),
                                ("function-ipi_dispatch_other", w(0x0e000000, 2, 0xc1 + 2 * n))]
        aic = self.node("aic", ipid_mask=w(15, 0, 0, 0, 0, 0), target_destinations=w(0x87, 1, 0x8b, 2))
        aic["props"].append(("#main-cpus", w(2)))
        return self.node("device-tree", self.node("cpus", *cpu), self.node("arm-io", self.node("uart0"), aic))

    def test_two_cores_change_nothing(self):
        raw = dt.emit(self.tree())
        self.assertEqual(dt.emit(dt.parse(raw)[0]), raw)
        self.assertIs(mkxnu_j3.dt_add_cpus(raw, 2), raw)

    def test_four_cores(self):
        raw = dt.emit(self.tree())
        new = mkxnu_j3.dt_add_cpus(raw, 4)
        root, end = dt.parse(new)
        self.assertEqual(end, len(new))
        cpus, io = root["children"]
        self.assertEqual([dt.node_name(c) for c in cpus["children"]], ["cpu0", "cpu1", "cpu2", "cpu3"])
        self.assertEqual(cpus["children"][:2], dt.parse(raw)[0]["children"][0]["children"])
        seen = set()
        for n, c in enumerate(cpus["children"]):
            p = {k: v for k, v in c["props"]}
            self.assertEqual(struct.unpack("<I", p["reg"])[0], n)
            self.assertEqual(struct.unpack("<3I", p["interrupts"]), (0xc0 + 2 * n, 0x87 + 4 * n, 0xc1 + 2 * n))
            self.assertEqual(struct.unpack("<3I", p["function-enable_core"])[2], 1 << n)
            self.assertEqual(struct.unpack("<3I", p["function-ipi_dispatch_other"])[2], 0xc1 + 2 * n)
            seen.add(p["AAPL,phandle"])
        self.assertEqual(len(seen), 4)
        aic = {k: v for k, v in io["children"][1]["props"]}
        self.assertEqual(struct.unpack("<I", aic["#main-cpus"])[0], 4)
        self.assertEqual(struct.unpack("<6I", aic["ipid-mask"])[0], 255)
        self.assertEqual(struct.unpack("<8I", aic["target-destinations"]), (0x87, 1, 0x8b, 2, 0x8f, 4, 0x93, 8))


class CacheTests(unittest.TestCase):
    def test_thumb_blx_encoding(self):
        # The pmap's call to XNU's local ICIALLU helper (the bytes in the n94 kernel) must
        # re-encode to the same halfwords.
        self.assertEqual(mkxnu_j3.thumb_blx(0x800b66ec, 0x800bd0f8), (0xf006, 0xed04))


if __name__ == "__main__":
    unittest.main()
