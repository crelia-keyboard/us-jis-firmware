#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic-only tests: no vendor firmware, no hardware."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from build_local import build, branch, record, PROFILES, FLASH_SIZE

class Guards(unittest.TestCase):
    def test_different_backups(self):
        for profile in PROFILES:
            with self.assertRaisesRegex(ValueError, "differ"):
                build(profile, bytes(FLASH_SIZE), b"x"+bytes(FLASH_SIZE-1), Path("not-opened.elf"))

    def test_unknown_stock(self):
        for profile in PROFILES:
            with self.assertRaisesRegex(ValueError, "unknown stock"):
                build(profile, bytes(FLASH_SIZE), bytes(FLASH_SIZE), Path("not-opened.elf"))

    def test_branch_range(self):
        with self.assertRaises(ValueError):
            branch(0x08000000, 0x10000000)
        with self.assertRaises(ValueError):
            branch(0x08000000, 0x08000005)

    def test_record_checksum(self):
        for addr in (0, 16, 0xfff0):
            data = bytes(range(16))
            raw = bytes.fromhex(record(addr, 0, data)[1:])
            self.assertEqual(sum(raw)%256,0)
            self.assertEqual(raw[4:-1], data)

    def test_unknown_input_optimized(self):
        script = Path(__file__).with_name("build_local.py").resolve()
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/"first.bin").write_bytes(bytes(FLASH_SIZE))
            (p/"second.bin").write_bytes(bytes(FLASH_SIZE))
            out=p/"new"
            res=subprocess.run([sys.executable,"-O",str(script),"--profile","flow2-84-ansi-v16","--before",str(p/"first.bin"),"--second",str(p/"second.bin"),"--elf",str(p/"absent.elf"),"--output-dir",str(out)],capture_output=True)
            self.assertNotEqual(res.returncode,0)
            self.assertIn(b"unknown stock",res.stderr)
            self.assertFalse(out.exists())

if __name__ == "__main__":
    unittest.main()
