# Architecture

AsterOS deliberately keeps the classic CP/M family separation visible:

- **Firmware/boot layer:** SeaBIOS remains the default PC firmware in QEMU and v86; an optional AsterBIOS SeaBIOS-derived ROM can be selected for emulator testing. Both firmware paths boot the same GRUB/Multiboot-compatible i386 kernel entry point.
- **Kernel:** the current i386 protected-mode kernel contains polled device drivers and fixed-size internal services. Paging, an interrupt-driven scheduler, process isolation, and a process table are not implemented.
- **BDOS-like service layer (planned):** the future stable application ABI for console, filesystem, and process operations; the current RAM-file API remains kernel-internal.
- **CCP (planned):** the current GUI Terminal is a small kernel-resident built-in command parser, not a separate CCP process; it cannot launch transient programs.
- **Transient programs (planned):** TinyLang produces host-built flat `.COM` images, but the kernel has no user-memory loader or execution path.
- **Toolchain:** host-built compiler first; later a native compiler can target the same transient-program ABI.

## Multiboot framebuffer handoff

The Multiboot v1 entry forwards EAX (boot magic) and EBX (information pointer) to `kmain` and requests a preferred 640×480×32 linear RGB mode. GRUB converts that preference into a fallback sequence that may include other pixel depths; `iso/boot/grub/grub.cfg` overrides `gfxpayload=640x480x32` after loading the kernel with `multiboot` and before `boot`, so the kernel's 32-bpp-only renderer receives a compatible mode when VBE provides one. VBE is loaded explicitly, and the kernel still validates the actual descriptor rather than trusting the request. `kernel/framebuffer.c` accepts only bounded 32-bpp direct-RGB descriptors and validates the 64-bit physical address against the i386 address space, nonzero dimensions, maximum dimensions and extent, minimum pitch, and non-overlapping RGB channel masks. Unsupported formats and malformed descriptors are rejected without dereferencing the reported surface.

Before `gui_init()` performs its first draw, `kernel/kernel.c` binds the validated physical address to `kernel/gui_video.c`. The current kernel has paging disabled and flat protected-mode data segments, so the validated physical address is directly addressable; enabling paging will require an explicit framebuffer mapping before this handoff can remain valid. Surfaces smaller than 640×400 are not selected. The About screen distinguishes an active pixel backend from the VGA fallback and displays the framebuffer parser's rejection reason plus raw pixel depth/channel masks when the descriptor is unsupported.

## Freestanding pixel renderer and GUI compositor

`kernel/renderer.c` is an allocation-free drawing core over a caller-owned,
already mapped 32-bpp direct-RGB surface. It honors pitch and channel layout,
and provides clipped pixels, rectangles, lines, same-format bitmap blits, and
compact 5×7 ASCII text with distinct lowercase glyphs. `kernel/gui_video.c` adapts the existing 80×25 character-cell
scene to that core using centered 8×16 pixel cells, VGA-compatible foreground /
background colors, and a previous-cell snapshot so unchanged cells are not
repainted. Uppercase and lowercase now have separate bitmap glyphs, improving readable shell
labels without changing the 8×16 cell geometry. The GUI still composes
text cells rather than pixel-native windows and icons. The kernel keeps a named
cell-shadow buffer for QEMU monitor tests and copies it to `0xB8000` only when
the pixel backend is inactive. Neither module allocates a full-screen back
buffer or maps physical memory itself.

`kernel/gui_chrome.c` is the first pixel-native presentation layer above that adapter. It paints the active window frame/titlebar/close button and taskbar buttons directly into the validated renderer surface, and resolves those controls using viewport pixel coordinates. Five desktop icons (Computer, Documents, Programs, Recycle, IDE) are now original pixel-drawn tiles, shown only when the desktop is unobscured, and their pixel hit targets resolve to existing Files/Programs/IDE app IDs. App interiors, menus, and dialogs still originate in the 80×25 cell scene. The pointer is now drawn last as a clipped pixel-native overlay, with the existing four shape and five color settings preserved. A bounded 17×17 underlay snapshot is restored before the next cell/chrome repaint so the old pointer does not leave trails; VGA mode retains its character-cell pointer. The chrome module deliberately does not own application state, map framebuffer memory, allocate a back buffer, or replace the VGA fallback. This establishes the renderer/window boundary for the next stages: pixel-native client surfaces, event routing, window geometry, and repaint/invalidation.

The project GUI remains a client of the same service/process model rather than a replacement for it.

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
