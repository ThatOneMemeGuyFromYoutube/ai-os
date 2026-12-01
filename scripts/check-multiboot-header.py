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


def check_grub_payload(path: Path) -> None:
    lines = [
        line.split("#", 1)[0].strip()
        for line in path.read_text(encoding="utf-8").splitlines()
    ]
    payload = "set gfxpayload=640x480x32"
    try:
        multiboot_index = lines.index("multiboot /boot/kernel.bin")
    except ValueError:
        fail("GRUB config does not load /boot/kernel.bin with Multiboot v1")
    try:
        payload_index = lines.index(payload)
    except ValueError:
        fail("GRUB config must override gfxpayload=640x480x32 after loading the kernel")
    try:
        boot_index = lines.index("boot")
    except ValueError:
        fail("GRUB config does not boot the loaded kernel")
    if not multiboot_index < payload_index < boot_index:
        fail("GRUB graphics payload must override the Multiboot fallback after load and before boot")
    if (
        "insmod all_video" not in lines[:multiboot_index]
        or "insmod vbe" not in lines[:multiboot_index]
    ):
        fail("GRUB must load all video drivers and VBE before the Multiboot command")


def main() -> int:
    if len(sys.argv) != 3:
        fail("usage: check-multiboot-header.py KERNEL GRUB_CFG")
    image = Path(sys.argv[1]).read_bytes()
    check_grub_payload(Path(sys.argv[2]))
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

    print("multiboot header and GRUB payload: valid 640x480x32 graphics request")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
