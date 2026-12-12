#!/usr/bin/env python3
"""Regression tests for AsterOS emulator volume-image geometry."""
import importlib.util
from pathlib import Path
import struct
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "create_volume_image", ROOT / "scripts" / "create-volume-image.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class VolumeImageTests(unittest.TestCase):
    def test_image_has_consistent_mbr_and_descriptor(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "drive.img"
            MODULE.build_image(output, 16)
            raw = output.read_bytes()
            self.assertEqual(len(raw), 16 * 1024 * 1024)
            self.assertEqual(raw[510:512], b"\x55\xaa")
            entry = raw[446:462]
            self.assertEqual(entry[4], MODULE.PARTITION_TYPE)
            start, count = struct.unpack_from("<II", entry, 8)
            self.assertEqual(start, MODULE.PARTITION_START)
            self.assertEqual(start + count, len(raw) // MODULE.SECTOR_SIZE)
            header = raw[start * MODULE.SECTOR_SIZE:(start + 1) * MODULE.SECTOR_SIZE]
            self.assertEqual(header[:8], MODULE.VOLUME_MAGIC)
            self.assertEqual(struct.unpack_from("<HHHHIIII", header, 8),
                             (1, MODULE.VOLUME_HEADER_SIZE, MODULE.SECTOR_SIZE,
                              0, start, count, 1, 0))
            self.assertEqual(struct.unpack_from("<I", header, 32)[0],
                             zlib.crc32(header[:32]) & 0xffffffff)
            self.assertEqual(header[36:], bytes(MODULE.SECTOR_SIZE - 36))

    def test_minimum_supported_image_is_valid(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "minimum.img"
            MODULE.build_image(output, 2)
            self.assertEqual(output.stat().st_size, 2 * 1024 * 1024)

    def test_rejects_images_outside_lba28_geometry(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "too-large.img"
            with self.assertRaisesRegex(ValueError, "LBA28"):
                MODULE.build_image(output, MODULE.LBA28_MAX_MIB + 1)
            self.assertFalse(output.exists())

    def test_rejects_too_small_image_without_creating_file(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "small.img"
            with self.assertRaises(ValueError):
                MODULE.build_image(output, 1)
            self.assertFalse(output.exists())

    def test_never_overwrites_an_existing_drive(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "existing.img"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                MODULE.build_image(output, 16)
            self.assertEqual(output.read_bytes(), b"keep")


if __name__ == "__main__":
    unittest.main()
