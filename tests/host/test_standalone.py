"""Run after python tools/check-build.py --standalone in the same checkout."""
from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import standalone

BUILD = ROOT / ".pio/build" / standalone.ENV
CORE = Path(os.environ.get("PLATFORMIO_CORE_DIR", "~/.platformio")).expanduser()
PATHS = [
    BUILD / "bootloader.bin", BUILD / "partitions.bin",
    CORE / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin",
    BUILD / "firmware.bin",
]


class PackageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.components = {p: p.read_bytes() for p in PATHS}
        cls.blob = (BUILD / "standalone-test.bin").read_bytes()

    def test_manifest_and_contents(self):
        meta = json.loads((BUILD / "standalone-test.json").read_text())
        self.assertEqual(meta["sha256"], standalone.verify(self.blob, self.components))
        self.assertEqual(meta["bytes"], len(self.blob))
        self.assertEqual(meta["file"], "standalone-test.bin")
        for p, addr, item in zip(PATHS, [0, 32768, 57344, 65536], meta["components"], strict=True):
            data = self.components[p]
            self.assertEqual(item, dict(file=p.name, offset=hex(addr), bytes=len(data),
                                        sha256=sha256(data).hexdigest()))
            self.assertEqual(self.blob[addr:addr + len(data)], data)
        self.assertEqual(self.blob[0x9000:0xe000], b"\xff" * 0x5000)
        self.assertEqual(self.blob[65536:], self.components[PATHS[-1]])

    def test_changed_components_and_gap_bytes(self):
        for offset in [0, 0x7000, 0x8000, 0x9000, 0xdfff, 0xe000, 0x10000, len(self.blob)-1]:
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                bad = bytearray(self.blob)
                bad[offset] ^= 1
                standalone.verify(bad, self.components)

    def test_app_only_truncated_and_extra_data(self):
        for bad in [self.components[PATHS[-1]], self.blob[:-1], self.blob + b"\xff"]:
            with self.subTest(length=len(bad)), self.assertRaises(ValueError):
                standalone.verify(bad, self.components)

    def test_reject_probe(self):
        result = subprocess.run([sys.executable, "tools/check-build.py", "--env",
                                 "k132-usb-probe", "--standalone"], cwd=ROOT,
                                capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Never package the USB probe", result.stderr)

    @patch("standalone.subprocess.run")
    def test_reject_layout_changes(self, run):
        images = [(hex(addr), str(path)) for addr, path in zip([0, 32768, 57344], PATHS[:3])]
        dump = ("  'BOARD': 'm5stack-stamps3',\n  'PIOENV': 'm5stack-stamps3',\n"
                "  'ESP32_APP_OFFSET': '0x10000',\n"
                f"  'FLASH_EXTRA_IMAGES': {images!r},\n")
        run.return_value.returncode = 0
        run.return_value.stdout = dump
        standalone.resolved_layout(ROOT, PATHS)
        for old in ["0x8000", "0x10000", "boot_app0.bin", "m5stack-stamps3", "FLASH_EXTRA_IMAGES"]:
            with self.subTest(field=old), self.assertRaises(SystemExit):
                run.return_value.stdout = dump.replace(old, "0x4000")
                standalone.resolved_layout(ROOT, PATHS)


if __name__ == "__main__":
    unittest.main()
