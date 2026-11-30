# Architecture

AsterOS deliberately keeps the classic CP/M family separation visible:

- **Firmware/boot layer:** SeaBIOS remains the default PC firmware in QEMU and v86; an optional AsterBIOS SeaBIOS-derived ROM can be selected for emulator testing. Both firmware paths boot the same GRUB/Multiboot-compatible i386 kernel entry point.
- **Kernel:** the current i386 protected-mode kernel contains polled device drivers and fixed-size internal services. Paging, an interrupt-driven scheduler, process isolation, and a process table are not implemented.
- **BDOS-like service layer (planned):** the future stable application ABI for console, filesystem, and process operations; the current RAM-file API remains kernel-internal.
- **CCP (planned):** the current GUI Terminal is a small kernel-resident built-in command parser, not a separate CCP process; it cannot launch transient programs.
- **Transient programs (planned):** TinyLang produces host-built flat `.COM` images, but the kernel has no user-memory loader or execution path.
- **Toolchain:** host-built compiler first; later a native compiler can target the same transient-program ABI.

## Multiboot framebuffer handoff

The Multiboot v1 entry now forwards the bootloader magic (EAX) and information pointer (EBX) to `kmain`. `kernel/framebuffer.c` reads the optional framebuffer extension and currently accepts only 32-bpp direct-RGB surfaces. It validates the 64-bit physical address against the i386 address space, nonzero dimensions, maximum dimensions and extent, minimum pitch, and non-overlapping RGB channel masks. Unsupported formats and malformed descriptors are rejected without touching the framebuffer.

The kernel deliberately does not set the Multiboot video-mode request bit yet: `kernel/gui.c` still writes the VGA text buffer, so switching GRUB into graphics mode before a pixel renderer exists would leave the current desktop invisible. The About screen reports validated metadata or the text-mode fallback. Enable the graphics request only when the pixel renderer can be selected before the first GUI draw. `make check-framebuffer` covers the descriptor parser without privileged hardware access.

## Freestanding pixel renderer

`kernel/renderer.c` is a small, allocation-free drawing core over a caller-owned,
already mapped 32-bpp direct-RGB surface. It honors the framebuffer pitch and
validated channel layout, and provides clipped pixels, rectangles, lines,
same-format bitmap blits, and compact 5x7 text. It does not map physical memory,
allocate a back buffer, or select a boot video mode. The GUI still writes VGA
text memory; the renderer is a separately host-tested foundation until the
desktop can bind a validated surface before its first draw and retain a safe
VGA fallback.

The project may grow a GUI, but the GUI is a client of the same service/process model rather than a replacement for it.

## Current networking boundary

The i386 kernel discovers the supported PCI RTL8029AS/NE2K adapter, registers it as `eth0`, and routes complete Ethernet II frames through the fixed-size network-interface registry. The ARP responder validates both Ethernet and ARP sender addresses and answers requests for the configured development address `192.0.2.2`. A bounded IPv4 layer validates complete unfragmented packets and dispatches through a fixed protocol table; its ICMPv4 consumer answers valid echo requests using the incoming Ethernet source MAC. The deterministic QEMU socket peer now verifies ARP resolution followed by an IPv4 ICMP echo request/reply through the actual NIC receive/transmit path. This is direct-peer connectivity only: there is no subnet mask, gateway, routing, ARP cache, DHCP, UDP/TCP, user-facing network configuration service, or v86 host backend. The network driver remains polling-only and does not enable PCI bus mastering or interrupts.

## Beginner experience

The intended workflow is:

```text
CREATE HELLO.C
EDIT HELLO.C
BUILD HELLO.C
RUN HELLO
```

The command vocabulary should remain small and discoverable, and examples should explain every concept before introducing advanced internals.

## Current IDE boundary

The VGA desktop has a TinyLang editor backed by a fixed 1,024-byte buffer. `kernel/fs.c` now provides an eight-slot, 8.3-name RAM filesystem with a maximum 1,023-byte file size; `kernel/ide_file.c` connects editor save/open operations to that service and refuses to replace a dirty buffer. The Files app enumerates these in-memory files. This is still an internal kernel API: contents are lost on reboot and there is no mounted filesystem block backend or user-mode BDOS syscall ABI. The kernel probes the primary-master ATA channel with a bounded polling LBA28 PIO driver and now performs read-only AsterOS volume discovery: only one non-overlapping primary MBR partition of type `0x7F` with a matching `ASTEROS1` v1 descriptor and CRC is recognized. The Files app distinguishes a detected disk from a recognized volume. After descriptor validation, `kernel/blockdev.c` wraps only the volume's data region in a relative-sector API; the MBR and descriptor sector are outside its addressable range, and the ATA write callback waits for cache flush. Boot initializes this device but does not write, mount a filesystem, or route IDE save/load through it. The kernel also includes an allocation-free TinyLang syntax/label checker invoked by F5; it reports a 1-based source line and moves the editor cursor to that line. It validates the instruction, numeric, `db` string, and label grammar but does not emit machine code. The guest code generator/compiler and transient-program loader remain absent, so compile/run from the editor remains unavailable. The host Python compiler remains the reference implementation.
