# Daily development guardrails

Each incremental change should preserve these invariants:

1. Target 32-bit x86.
2. Keep the CCP/BDOS/transient-program separation understandable.
3. Prefer small, testable modules over clever abstractions.
4. Never remove the ability to create or compile programs.
5. Document user-visible commands with examples.
6. Keep GUI functionality optional and layered above the core ABI.
7. Add tests or an emulator smoke test whenever practical.

The daily work should be incremental rather than rewriting the architecture.
## GitHub Actions runtime

GitHub-hosted runners began using Node 24 for JavaScript actions by default on June 16, 2026, and removed the Node 20 runtime on September 23, 2026. All repository workflows already set `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`; keep action versions Node 24-compatible and do not use `ACTIONS_ALLOW_USE_UNSECURE_NODE_VERSION` as a routine fallback. See the [GitHub Actions Node 20 deprecation and removal notice](https://github.blog/changelog/2025-09-19-deprecation-of-node-20-on-github-actions-runners/).

## Emulator smoke-test helper

The bounded QEMU boot targets call `scripts/qemu-smoke.sh` rather than embedding shell exit-status checks in Make recipes. In a Make recipe, `$?` is an automatic variable listing newer prerequisites; keeping shell status handling in a script avoids accidentally testing a prerequisite name instead of `timeout`'s exit code. The helper accepts exit 124 as the expected timeout and propagates other failures.

## Framebuffer boot-mode handoff

The Multiboot v1 header requests a preferred 640×480×32 mode; GRUB converts the request into a fallback list (including the requested depth, a resolution-only mode, and automatic selection). Because AsterOS currently accepts only 32-bpp direct RGB, `iso/boot/grub/grub.cfg` overrides `gfxpayload=640x480x32` inside the menu entry after `multiboot /boot/kernel.bin` and before `boot`; setting it earlier is ineffective because the Multiboot command rewrites the variable from the header. Load `vbe` explicitly and keep the parser authoritative: always inspect the actual boot-info descriptor. The QEMU desktop smoke pins `-vga std` so the test adapter exposes the requested 32-bpp mode, while real machines without a compatible mode retain the VGA text fallback. If the parser rejects the boot descriptor, the About screen distinguishes unsupported pixel depth from invalid RGB channel masks and shows the raw bpp/mask bytes in hex; use that evidence before changing accepted formats or weakening bounds checks. The video fields are at header byte offsets 32–44: keep the five a.out address-field slots at offsets 12–28 even when flag 16 is clear. `scripts/check-multiboot-header.py` validates the header layout, VBE modules, and payload ordering. The current kernel has paging disabled, so its flat protected-mode data segment directly addresses the parser-validated physical framebuffer. If paging is introduced, add an explicit framebuffer mapping before this pointer is used. Keep the named VGA-compatible text shadow: copy it to `0xB8000` only when the pixel backend is inactive. QEMU monitor-driven desktop tests resolve the shadow's ELF symbol and inspect it directly, because the legacy VGA text aperture is not readable as text memory while VBE graphics mode is active.

## Pixel renderer ownership and bounds

The freestanding renderer accepts a caller-owned, already mapped 32-bpp surface;
it does not map physical addresses or allocate a full-screen back buffer. The
`gui_video` adapter owns only a 2,000-cell previous-frame snapshot and rasterizes
changed 80×25 cells into centered 8×16 pixel cells on surfaces at least 640×400.
Keep pitch and byte-length checks at the surface boundary, clip every drawing
operation, and keep bitmap source memory separate from the destination. Line
endpoints are signed 16-bit values so clipping arithmetic stays bounded without
64-bit division helpers on the i386 link. Distinct lowercase 5×7 glyphs now render independently of uppercase; keep the glyph
bit orientation covered by host tests when extending the font. Pixel-native windows,
icons, and framebuffer-coordinate mouse hit testing remain separate follow-up work.

## Optional firmware build toolchain

AsterBIOS is a host-built real-mode firmware project, not part of the i386 kernel cross-build. Repository CI exports `CC=i686-linux-gnu-gcc` and `LD=i686-linux-gnu-ld` for AsterOS. The AsterBIOS build script must explicitly select host `gcc`/`ld` (overridable with `ASTERBIOS_CC`/`ASTERBIOS_LD`) so SeaBIOS's compiler/linker capability probe does not try to link host objects with the i386 kernel cross-linker. Keep these toolchains separate; do not relax upstream SeaBIOS's linker checks.


## Pixel-native GUI increment

The framebuffer cell adapter remains the compatibility path for existing application content. The separate `kernel/gui_chrome.c` module now draws the active window's titlebar/frame/close button and desktop taskbar directly through the freestanding renderer after the cell pass. Its hit-test accepts coordinates relative to the centered 640x400 desktop viewport; `gui.c` converts the polled PS/2 pointer to that coordinate space (2 framebuffer pixels per horizontal input unit, 4 per vertical unit) and gives native chrome controls priority over legacy cell hit testing. Keep this module independent of device I/O and app state. Host regression tests verify rendered RGB pixels, pitch padding, close-button gating, and all taskbar app targets. Remaining work is pixel-native app content, menus/icons/pointer, move/resize, and multi-window composition; do not mark the graphical desktop milestone complete.


## Pixel desktop icon increment

The native chrome renderer now draws five original pixel-art desktop tiles (Computer, Documents, Programs, Recycle, IDE) in the unobscured desktop scene. Tile visibility is explicitly gated by the GUI's Start/Run/context-menu state so overlays are not painted over. Pixel hit-testing maps Computer/Documents/Recycle to the existing Files app, Programs to Programs, and IDE to IDE; no new app state or filesystem semantics are introduced. Host tests cover tile pixels, all five hit targets, boundary behavior, and overlay visibility. App interiors, menus, dialogs, and the pointer remain on the cell compositor.
