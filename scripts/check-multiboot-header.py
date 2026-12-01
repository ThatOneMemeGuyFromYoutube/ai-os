#!/usr/bin/env python3
"""Validate AsterOS's Multiboot v1 preferred graphics-mode header fields."""

import struct
import sys
from pathlib import Path

MAGIC = 0x1BADB002
HEADER_FLAGS = 0x00000007
PREFERRED_VIDEO = (0, 640, 480, 32)


def fail(message: str) -> None:
    raise SystemExit(f"multiboot header: {message}")


def main() -> int:
    if len(sys.argv) != 2:
        fail("usage: check-multiboot-header.py KERNEL")
    image = Path(sys.argv[1]).read_bytes()
    offset = image.find(struct.pack("<I", MAGIC), 0, 8192)
    if offset < 0 or offset % 4:
        fail("magic not found on a 4-byte boundary in the first 8192 bytes")
    if offset + 48 > len(image):
        fail("header is truncated")

    magic, flags, checksum = struct.unpack_from("<III", image, offset)
    if magic != MAGIC or ((magic + flags + checksum) & 0xFFFFFFFF) != 0:
        fail("invalid magic/flags/checksum")
    if flags != HEADER_FLAGS:
        fail(f"expected flags 0x{HEADER_FLAGS:08x}, got 0x{flags:08x}")
    if flags & 0x00010000:
        fail("a.out address fields are not supported by this ELF kernel")

    address_slots = struct.unpack_from("<5I", image, offset + 12)
    if any(address_slots):
        fail("unused a.out address-field slots must remain zero")
    video = struct.unpack_from("<4I", image, offset + 32)
    if video != PREFERRED_VIDEO:
        fail(f"expected preferred video fields {PREFERRED_VIDEO}, got {video}")

    print("multiboot header: valid 640x480x32 preferred graphics request")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
