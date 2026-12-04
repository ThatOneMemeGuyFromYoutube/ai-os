# AsterOS release checklist

Use this checklist before publishing a release for the 32-bit x86 AsterOS project.

## Validate the tree

```sh
make check
make all
make iso
# Optional experimental firmware validation (SeaBIOS remains default)
make check-asterbios-iso QEMU=qemu-system-i386
```

`make check` runs the host regression suites for the Multiboot framebuffer descriptor, freestanding pixel renderer, framebuffer cell compositor, TinyLang, the guest TinyLang syntax checker, keyboard decoding, the editor buffer, the shared application catalog, the desktop IDE event path, desktop input, PS/2 waits, Ethernet, ARP, PCI, the NE2K driver, read-only AsterOS volume discovery, and volume-scoped block-device bounds/I/O behavior, then verifies generated program examples and artifacts. `make all` builds the i386 kernel; `make iso` assembles the bootable GRUB image. The artifact check also validates the Multiboot v1 checksum/flags and the preferred graphics fields at byte offsets 32–44 (including the unused a.out header slots), plus the VBE modules and `gfxpayload=640x480x32` override after the `multiboot` command but before `boot`. The QEMU desktop smoke explicitly selects `-vga std` so it tests the active 32-bpp path rather than a device-specific lower-depth fallback. When it fails, inspect the About screen's `Reason:` and raw-format lines; do not treat the retained VGA text shadow as proof that pixel output is active.

The GUI-video suite exercises palette conversion, pitch padding, changed-cell updates, 640×400 minimum geometry, centering on larger surfaces, and physical-address extent rejection using host buffers. The QEMU desktop smoke test resolves `asteros_gui_text_buffer` from the kernel ELF and reads that shadow through the monitor; the About screen must report the active pixel backend. This avoids assuming that the legacy `0xB8000` aperture remains readable as text memory after VBE mode selection. This verifies the selected compositor path under the emulator; it does not prove compatibility with every VBE/GOP implementation or every physical display.

## Smoke test

Boot the generated image with QEMU using the bounded smoke targets. The peer target connects to QEMU's socket network backend and validates a guest ARP reply, rather than only checking that the NIC is present:

```sh
make check-iso QEMU=qemu-system-i386
make check-ne2k-iso QEMU=qemu-system-i386
make check-ne2k-peer-iso QEMU=qemu-system-i386
make check-volume-iso QEMU=qemu-system-i386
```

`make check-volume-iso` boots with a disposable image containing one explicitly tagged AsterOS volume descriptor; this validates the ATA read path, post-validation block-device initialization, and boot stability, not filesystem mounting or disk writes.

Run `make check-start-menu-iso QEMU=qemu-system-i386` to verify the active framebuffer backend, Terminal's `help files`/`help ide` topics, the `apps` inventory, Start/Run, and taskbar switching through actual guest keyboard input and the retained VGA memory mirror. For the IDE itself, open it from the launcher or desktop icon, edit the sample source, press F5, and verify that valid input reports success while an invalid instruction or jump moves the cursor to its 1-based diagnostic line. Also verify save/open and dirty-buffer protection. The automated check-start-menu-iso path now exercises valid/invalid F5 diagnostics, Ctrl+S RAM save, refusal to open with unsaved edits, and reload after saving. Do not treat the syntax checker as code generation, and do not treat a QEMU boot-only smoke test as proof of keyboard-driven IDE behavior.

Confirm that the kernel reaches the AsterOS shell, keyboard navigation works, and the current milestone's launcher or command path is usable.

## Publish notes

Record:

- the user-visible change;
- the roadmap area it advances;
- the exact validation commands run;
- any known limitations or follow-up work.

Keep releases small and incremental when possible so regressions are easy to identify.
