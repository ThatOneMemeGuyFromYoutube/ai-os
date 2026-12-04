## 2026-12-04 — Exercise IDE editing and RAM-file workflow in QEMU

The active interim priority remains the reopened IDE/storage milestone. Host test_gui already covered F5 diagnostics, Save As, dirty-buffer refusal, and reopening files, but the QEMU guest smoke stopped after shell/launcher checks. That left a gap between host-side event simulation and the actual PS/2 keyboard, boot initialization, framebuffer compositor, and guest editor path.

Extended scripts/qemu-start-menu-smoke.py to open the IDE through the real Start menu, run the seeded source through guest F5, insert an invalid statement and require a line-1 diagnostic, save with Ctrl+S, make a further edit and verify Ctrl+O refuses to discard it, then save and reload through the Open prompt. This deliberately tests the existing volatile RAM filesystem boundary; it does not claim disk persistence or guest code generation.

The change preserves the i386 protected-mode kernel and existing editor, checker, and filesystem APIs. Validation is pending a fresh CI/QEMU run on this branch; do not publish a release until that run passes.

## 2026-12-03 — Correct Multiboot direct-RGB union alignment

The December 2 CI and release-build failures were not caused by desktop input
initialization. Both reached the QEMU GUI smoke and failed because the About
screen reported raw format bytes `bpp=20 RGB=00/00,10/08,08/08` (hexadecimal).
The 32-bpp value was correct; the RGB fields were shifted by two bytes.

In the Multiboot v1 information structure, `framebuffer_type` is at byte 109
and the following color-information union is aligned to a 4-byte boundary at
byte 112. The parser incorrectly read it at byte 110, treating the two
alignment bytes as the red position/size. Updated the parser and host fixture
to use offset 112 and added a regression fixture that reproduces the exact
alignment bytes observed from GRUB/QEMU. This preserves strict 32-bpp
direct-RGB validation and the VGA fallback.

The earlier PR #57 diagnosis that moving `gui_init()` after mouse/timer setup
would resolve this QEMU failure was incorrect: the smoke test explicitly waits
for an active framebuffer backend before injecting keyboard input. Removed
that unrelated initialization reorder rather than retaining an unsupported
fix. PR #57 now carries the parser correction; host tests and a fresh QEMU run
must pass before merge or release. No release is warranted yet.

## 2026-12-02 — Draw the desktop only after input initialization

The December 2 main-branch CI and release-build runs both built the i386
kernel and ISO and passed the default QEMU boot check, but failed in
`check-start-menu-iso`: the first injected `t` key did not launch Terminal.
The captured guest screen was still the desktop welcome view. Inspection of
`kernel/kernel.c` found that `gui_init()` drew that screen before
`mouse_init()`, `timer_init()`, and `keyboard_reset_state()`; the test could
observe the desktop and send input before the kernel reached its keyboard
polling loop.

Moved the first GUI draw until after PS/2 mouse setup, PIT initialization, and
keyboard decoder reset. The framebuffer surface is still selected before
`gui_init()`, and storage/device status is populated before the first draw.
This preserves the i386 protected-mode boot path and the keyboard-only fallback
when the auxiliary mouse controller is unavailable. The fix is on
`fix/qemu-input-init-order`; a fresh CI run must prove the complete QEMU
desktop interaction, network, ATA, volume, and AsterBIOS checks before merge or
release.

This is an OS initialization-order fix, not a GitHub Actions runtime failure.
The workflows already set `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`; GitHub's
current notice says Node 20 was removed from hosted runners on September 23,
2026, and Node 24 is now the default for JavaScript actions. See
https://github.blog/changelog/2025-09-19-deprecation-of-node-20-on-github-actions-runners/.

## 2026-12-02 — Fix About diagnostics being overwritten by shared help text

The merge of PR #55 routed the existing 80×25 desktop cell scene through
`kernel/gui_video.c` and the validated framebuffer surface. The first
main-branch CI run stopped in `make check` before kernel/ISO/QEMU stages:
`test_framebuffer_status_and_vga_fallback_are_reported` expected the raw
Multiboot format bytes on About row 18, but the shared About keyboard-shortcut
footer was drawn at the same row afterward and overwrote the diagnostics.

Moved the shared About footer to rows 20–21, leaving row 18 intact for the raw
bpp/RGB channel report and row 19 available as a visual separator. This is a
presentation/layout fix, not a relaxation of framebuffer validation. The
pixel backend remains selected only after the Multiboot descriptor and mapped
surface pass their existing checks; VGA text output remains the fallback.

The prior CI failure is confirmed from the GitHub Actions job log. The fix is
submitted on a follow-up branch; rerun the complete host suite and QEMU guest
interaction test before marking framebuffer activation fully validated or
publishing a release. No new release is warranted from the failed run.

## 2026-12-01 — Expose framebuffer rejection details while reopening QEMU integration

The QEMU desktop smoke still reaches About but reports `Framebuffer rejected; VGA text fallback active.` The Multiboot header fields are valid, and GRUB's loader source shows that the header-derived `gfxpayload` fallback list is created while the `multiboot` command loads the kernel. The menu now overrides that list after `multiboot` and before `boot`, loads VBE explicitly, and the QEMU interaction test selects `-vga std`; nevertheless, the current emulator run still does not produce a descriptor accepted by the kernel's strict 32-bpp direct-RGB parser. The exact rejection reason has not yet been observed, so do not assume the mode-selection change solved the issue or weaken the parser speculatively.

Added a framebuffer parse-status handoff to the GUI. The About screen now displays the parser's specific rejection reason on its `Reason:` line. Split the former generic pixel-format status into unsupported depth (the current renderer requires 32 bpp) and invalid RGB channel masks; the parser now retains raw bpp/channel bytes on format errors, and About prints them in hex. Host descriptor and GUI tests cover these diagnostics. The latest QEMU run identifies invalid RGB channel masks, but the raw bytes are needed before choosing a compatibility fix. Reopened the README acceptance item for binding the pixel compositor: it remains incomplete until the QEMU interaction test sees the active pixel backend. The freestanding renderer and host cell-compositor tests remain complete.

This preserves the i386 Multiboot v1 entry, strict 32-bpp validation, and VGA fallback. Full CI/QEMU validation is pending; no release should be cut while the active-backend smoke test fails.

## 2026-11-30 — Add the freestanding pixel-renderer core

Advanced the reopened graphical-desktop milestone during the gap before the
December 14–27 Windows-inspired phase-II window. Added an allocation-free,
caller-buffer renderer for validated 32-bpp direct-RGB surfaces. It packs RGB
components into the reported channel layout, honors padded row pitch, clips
pixels/rectangles/lines/blits, and draws compact 5x7 bitmap text. Line clipping
uses signed 16-bit endpoints to keep the supported 8192-pixel surface range
and intermediate arithmetic bounded on i386 without 64-bit division helpers.

The new host suite covers surface and channel rejection, padded pitch, RGB
packing, negative and oversized rectangle clipping, off-screen and extreme
line endpoints, padded source blits, short source buffers, and bitmap text.
The renderer is linked into the kernel but is not yet bound to the physical
framebuffer or used by `kernel/gui.c`; the GUI remains VGA text mode and the
Multiboot graphics-mode request stays disabled. The next step is to bind the
validated framebuffer before the first GUI draw and introduce a tested VGA
fallback before switching the desktop renderer.

Local validation passed with host GCC (`-Wall -Wextra -Werror`), AddressSanitizer
and UndefinedBehaviorSanitizer, GCC's `-fanalyzer`, and a freestanding `-m32`
object build; `nm -u` reports no unresolved runtime helper symbols. The merged
main build then passed `make check`, the i386 kernel and ISO builds, default
SeaBIOS QEMU boot, the guest Start/Run/taskbar interaction test, NE2K boot,
deterministic ARP + IPv4 ICMP peer exchange, disposable ATA-disk boot, tagged
AsterOS-volume boot, and AsterBIOS boot. The Pages browser-demo build/deploy
also passed. Main validation used `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`.

The work was merged in commit `9d48bac5e525b4c7e42dd70a122fceaa45e547d5`
through [PR #54](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/pull/54).
[Build and test](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/46511983446),
[release build](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/46511983402),
and [Pages deployment](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/46511983436)
all passed. Published [AsterOS v0.1.103](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.103)
with the bootable ISO, build archive, and SHA-256 manifest.

## 2026-11-29 — Add the Multiboot framebuffer boot-info contract

Advanced the reopened graphical-desktop milestone during the gap before the December 14–27 phase-II window. The i386 Multiboot v1 entry now forwards EAX (boot magic) and EBX (information pointer) to `kmain` with the expected cdecl stack alignment. A new allocation-free parser accepts only 32-bpp direct-RGB framebuffer descriptors and checks the high address word, nonzero i386-addressable address, pitch, bounded dimensions/extent, 4-GiB end boundary, and non-overlapping RGB masks. It does not map or write the framebuffer. The About screen distinguishes validated, absent, and rejected metadata.

The Multiboot graphics-mode request intentionally remains disabled because the desktop still writes VGA text memory; asking GRUB for a graphics mode before a pixel renderer is active would make the current UI invisible. The next graphical task is the host-testable pixel/bitmap-font renderer, followed by selecting that renderer before enabling the mode request. QEMU's monitor-driven desktop smoke test now opens About and verifies the VGA fallback status. Host tests cover valid descriptors, absent/bad boot metadata, unsupported types/formats, malformed geometry, address overflow, overlapping channels, and an extent ending exactly at 4 GiB.

Source review also corrected `docs/architecture.md` to state that paging, scheduling, process isolation, a separate CCP, and a transient loader are not implemented yet. The AsterBIOS selector/Pages publication and pinned-source CI/QEMU boot checklist items are now marked complete; the manual deployed-v86 firmware smoke test remains open.

Validation passed on merged main commit `575a464b3e461a028aca1433e704245ecdcfbb5f`: `make check`, the i386 kernel and ISO builds, default SeaBIOS QEMU boot, the expanded guest desktop interaction (including About/VGA fallback), NE2K boot, deterministic ARP+IPv4/ICMP peer exchange, disposable ATA-disk boot, tagged AsterOS-volume boot, and AsterBIOS QEMU boot. The Pages browser-demo regression and deployment also passed. See [PR #53](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/pull/53), [main build/release run](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/46313280538), [AsterOS CI run](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/46313280459), and [Pages deployment](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/46313280503). All workflows forced JavaScript actions through Node 24. Published as [AsterOS v0.1.102](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.102), with the ISO, build archive, and SHA-256 manifest. No pixel renderer, persistent filesystem, guest compiler, or transient executable loader is claimed by this change.

## 2026-11-26 — Add shared application help and service-limit catalog

Added fixed, allocation-free `kernel/app_catalog.c`/`.h`; the existing Run resolver now delegates to it, and the Programs window and Terminal read the same entries. Terminal accepts `help [app]` (including multi-word aliases such as `help control panel`) and `apps`; each topic reports purpose, controls, Run aliases, and concrete limitations. The catalog calls out volatile-only Files storage, the syntax-only IDE F5 check, the absence of a transient-program loader, and the fact that Programs is an inventory rather than an executable launcher.

Added standalone catalog boundary/alias tests, parser tests for topic help, GUI VGA-surface tests for every catalog row and invalid topics, and extended the existing QEMU monitor-driven desktop smoke test to type `help files`, `help ide`, and `apps` into the running guest before exercising Start/Run. A single fixed catalog now owns app names, aliases, summaries, usage, and limitations so Run/help/Programs cannot drift independently.

Validation passed on final PR head commit `e709d5ae0021dcd4e0cb0cdd2564c96c5e90f362`: `make check`, i386 kernel/ISO build, default SeaBIOS boot, the expanded QEMU guest Terminal-help/Start-menu/Run interaction, RTL8029/NE2K boot and deterministic ARP+IPv4/ICMP peer exchange, disposable ATA disk boot, tagged AsterOS volume boot, and AsterBIOS QEMU boot. See [AsterOS CI](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45935178647) and [build validation](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45935178744). Both workflows used `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`. No framebuffer GUI, persistent filesystem, guest compiler, or transient executable loader is claimed by this change.

## 2026-11-26 — Add a usable Start menu and bounded Run dialog

Advanced the next scheduled Windows-98-inspired user-environment milestone after the November 16–29 networking foundation completed early on November 24. The taskbar's previous `[ START ]` hit target only returned to the desktop; it did not open a menu. It now opens an actual menu of Terminal, Files, Programs, IDE, Settings, About, and Run. The menu is keyboard- and mouse-navigable, wraps selection, and preserves the foreground app when dismissed.

Added a bounded Run dialog that accepts case-insensitive names and aliases for existing built-in applications only. Unknown commands are rejected; the dialog does not pretend to execute arbitrary files or `.COM` images because the transient-program loader is still absent. Ctrl+Esc is decoded as a dedicated Start-menu event while plain Escape retains its existing close/dismiss behavior. Host regressions cover menu geometry/selection, app resolution, Ctrl+Esc on either Ctrl key, keyboard launch/cancel, mouse Start activation, and mouse launch of the IDE.

Validation passed on branch commit `b02afea6acbcb0800fee6d34feda5cff7eaf5243`:
- `make check` passed, including keyboard Ctrl+Esc, Start-menu geometry/navigation, Run alias/rejection, and GUI mouse/keyboard launch/cancel regressions.
- The 32-bit i386 kernel and bootable ISO built successfully.
- The QEMU monitor-driven guest test verified Ctrl+Esc menu opening, unknown Run command rejection, Run cancellation, Files launch, and Tab switching by reading the real guest VGA text buffer.
- Default SeaBIOS boot, RTL8029/NE2K boot, deterministic ARP/IPv4 ICMP peer exchange, disposable ATA disk, tagged AsterOS volume, and AsterBIOS boot all passed.
- Browser demo regression tests and the forced GitHub Actions Node 24 path passed.

See [Build AI-OS run](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45897487075) and [AsterOS CI run](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45897480405). The change remains confined to the existing VGA text-mode desktop and does not claim a framebuffer GUI or process loader.

## 2026-11-25 — Add read-only AsterOS volume discovery

Advanced the reopened IDE/storage milestone without risking an arbitrary disk. Added `kernel/volume.c`/`kernel/volume.h`, a fixed-buffer, callback-driven read-only probe that recognizes exactly one non-overlapping primary MBR partition of the project-private type `0x7F`, checks LBA28/disk bounds and boot flags, then validates an `ASTEROS1` v1 descriptor (partition geometry, reserved fields, sector size, and CRC-32). It reports the reserved data extent but does not format, mount, or write it. The Files app now distinguishes a detected ATA disk from a recognized AsterOS volume while continuing to identify all files as volatile RAM files.

Added host regressions for valid/absent volumes, malformed MBRs, duplicate/overlapping/out-of-range partitions, descriptor version/geometry/reserved-field/CRC failures, and ATA read errors. Added `scripts/create-volume-image.py` and `make check-volume-iso` for a disposable QEMU disk image; CI and release validation now boot the ISO with that explicitly tagged image. The MBR and descriptor probe are deliberately read-only; a versioned filesystem and safe commit/recovery path remain future work.

Validation passed on PR [#50](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/pull/50) and merged main commit `f35b9a282f3f8819feda82057d93e9fb0b719019`: `make check` (including the volume parser/CRC regressions), the 32-bit i386 kernel and ISO builds, default SeaBIOS QEMU boot, NE2K boot and deterministic ARP/ICMP peer exchange, disposable ATA-disk boot, explicitly tagged AsterOS-volume boot, and AsterBIOS build/boot all passed. The browser-demo regression and GitHub Pages deployment also passed. CI forced `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`. Published as [AsterOS v0.1.96](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.96) on 2026-11-25.

## 2026-11-24 — Add bounded IPv4/ICMP echo networking

Completed the active November 16–29 networking milestone early. Added a fixed-capacity IPv4 receive/dispatch layer with a per-interface static address and eight protocol slots. It validates IPv4 version, IHL and total-length bounds, header checksum, TTL, source/destination, and Ethernet destination; it rejects reserved/MF/fragment-offset flags rather than attempting unsafe reassembly. Added an ICMPv4 echo consumer that validates request checksums and sends replies directly to the incoming Ethernet source MAC, preserving the echo identifier, sequence, and data.

Extended the Ethernet EtherType callback to carry source/destination MAC addresses. ARP now cross-checks its sender hardware address against the Ethernet source and accepts only local/broadcast Ethernet destinations. The deterministic QEMU socket peer now performs ARP resolution, learns the guest MAC, sends an IPv4 ICMP echo request, and verifies the echo reply through the real RTL8029AS/NE2K receive and transmit path. Host regressions cover IPv4 length/checksum/options/fragment/destination cases and ICMP reply construction plus malformed/unsupported messages.

The first PR CI attempts caught and corrected three test-only issues: the expanded Ethernet callback fixture needed zero initialization, an unused IPv4 helper was removed, and mutated test packets needed their old checksum cleared before recomputation. Final full CI passed on commit `7b0e91ebc763e03e5d7490a580f1a691f5b5edab`: host `make check`, i386 kernel build, ISO creation, default QEMU boot, NE2K boot, deterministic ARP+ICMP peer exchange, disposable ATA-disk boot, and AsterBIOS ROM build/QEMU boot. See [workflow run 45491328267](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45491328267). The workflow continued to force JavaScript actions through Node 24; no action migration was needed.

This is a directly connected peer path, not general networking: no subnet mask, gateway, routing, ARP cache, DHCP, UDP/TCP, or browser/v86 network backend exists. The minimal IPv4/ICMP path was pulled forward only to validate the full NIC receive/transmit route; the remaining IDE/storage/compiler work stays ahead of any further network expansion.

## 2026-11-24 — Add an ARP responder and deterministic NE2K peer path

Advanced the active November 16–29 networking milestone by connecting the existing Ethernet II dispatcher to a first bounded protocol consumer. Added `kernel/arp.c`/`kernel/arp.h`: up to four registered interfaces can each bind one local IPv4 address, and the handler validates Ethernet/IPv4 ARP request fields, sender hardware address, and target address before constructing a unicast reply through the existing transmit callback. The kernel currently binds the first supported interface to `192.0.2.2`, an RFC 5737 documentation address reserved for this deterministic development path. This is not an IPv4 stack, ARP cache, DHCP client, or Internet connection.

Added `tests/test_arp.c` and `make check-arp` for configuration, reply bytes, address replacement, malformed packet fields, invalid sender MACs, unrelated interfaces, and short ARP payloads. Added `scripts/ne2k-peer-smoke.py` and `make check-ne2k-peer-iso`; the host peer uses QEMU's length-prefixed TCP socket backend to send an ARP request and verify the guest's reply, so it exercises both NE2K receive dispatch and hardware-backed transmit rather than only booting with a NIC. The harness was syntax-checked and exercised against a local fake QEMU socket peer. The real QEMU target is wired into the i386 CI and release workflows; do not mark the networking peer item complete until that run passes.

The broad workflow review also found the existing main-branch CI was already blocked by an invalid unified-diff hunk count in the optional SeaBIOS build-probe patch. Corrected the hunk counts, pinned SeaBIOS `rel-1.17.0` to its verified upstream commit `b52ca86e094d19b58e2304417787e96b940e39c6`, and added bounded retries with the official `qemu/seabios` GitHub mirror as a fallback after the canonical host. The compatibility patch still changes only the host build probe's i386 compile/link flags, not firmware runtime code. All existing workflows already force JavaScript actions through Node 24; no action migration was needed.

The first AsterBIOS build after the patch repair completed but exposed a second release blocker: upstream SeaBIOS defaults to a 256 KiB ROM, while v86's stock system BIOS image is 128 KiB and the VGA BIOS is loaded separately. Added an explicit `seabios.config` profile targeting 128 KiB, retaining QEMU/IDE, floppy, PS/2, PCI, and ACPI while disabling USB and non-IDE storage controllers. The first profile attempt also showed that SeaBIOS executes its linker-alignment probe while parsing Makefile targets such as `olddefconfig`; the compatibility patch therefore must be applied before any Make invocation. The build script now orders the patch before Kconfig, passes the host compiler/linker to all SeaBIOS make targets, verifies the selected ROM size, and packages the exact config beside the source archive and compatibility patch. The new CI run must confirm that the reduced image fits and still boots before AsterBIOS validation is considered complete.

Host validation performed in this run: `cc -std=c99 -O2 -Wall -Wextra -Werror` ARP regression build/run, AddressSanitizer/UndefinedBehaviorSanitizer ARP run, Python bytecode compilation, and a fake-QEMU socket-peer exchange. GitHub Actions has already built the i386 kernel, passed the full host suite, and exchanged a real ARP request/reply through QEMU's NE2K socket peer. The AsterBIOS ROM-size profile and final release publication remain pending the current CI run.

## 2026-11-23 — Start optional AsterBIOS firmware side project

Added `firmware/asterbios` as an opt-in firmware project. Repository review
confirmed that QEMU's ISO smoke path currently uses its built-in firmware,
while the v86 demo hard-codes `v86/seabios.bin`; the Pages workflow downloads
that BIOS from a pinned v86 commit. The guest itself is GRUB/Multiboot v1 and
does not need BIOS services after the kernel entry point.

The first iteration deliberately reuses the mature SeaBIOS 1.17.0 implementation
rather than attempting to recreate the PC firmware surface. Its build script
checks out the named upstream release, builds with the `-AsterOS` version
suffix, and emits the ROM, exact corresponding source archive, and upstream
GPL/LGPL notices. `make asterbios` is optional; the default build and boot
targets are unchanged. `make check-asterbios-iso` explicitly boots the normal
AsterOS ISO using the alternative system BIOS. The VGA BIOS remains unchanged.

The browser demo now has an optional system-BIOS selector, with SeaBIOS as its
default and AsterBIOS selected only on request before Reset. The Pages build
publishes the optional ROM and source archive. Host tests cover the default
selection and reset-time firmware switch. CI adds a QEMU boot attempt using the
custom ROM. Do not mark the side project fully validated until those workflows
pass and the deployed v86 browser path has been manually exercised.

The first CI firmware build exposed a toolchain collision: the repository's
workflow-level `CC`/`LD` point to the i686 kernel cross-toolchain, while the
SeaBIOS build probe compiles and links host test objects. The script now passes
host `gcc`/`ld` and `python3` explicitly (overridable with `ASTERBIOS_CC`,
`ASTERBIOS_LD`, and `ASTERBIOS_PYTHON`) and applies a small documented patch
that compiles the alignment probe as i386 and asks GNU ld for `elf_i386`
emulation. The patch is shipped beside the exact upstream source archive; it
changes only the test probe, not BIOS runtime code. Follow-up CI must confirm
this correction.

This is an upstream-derived branded build, not yet an independently developed
firmware implementation: no upstream firmware logic has been modified. The
roadmap therefore requires a pinned and reproducible source build, boot/service
regressions, and narrowly scoped AsterOS-specific changes only where tests show
value. SeaBIOS stays the fallback and default.

## 2026-11-23 — Reopen desktop work for a real graphical presentation

Repository review confirms the current desktop is not pixel graphics: `kernel/gui.c`
writes 80x25 VGA text cells directly at 0xB8000. Window borders, icons, taskbar,
pointer, settings, and app content are all character/glyph composition. The
desktop-input module models hit targets in text-cell coordinates. The existing
work is valuable and should be retained as the interaction/state foundation,
but marking the desktop milestone complete obscures the user's requested
ASCII-to-GUI transition.

README now reopens the window-system milestone with an ordered framebuffer
backlog: first define and validate the GRUB linear-framebuffer handoff and safe
text fallback; then add a freestanding clipped 2D renderer with host tests;
then replace character-cell chrome and icons with pixel drawing and generated
bitmap assets; then migrate pointer/hit-testing to pixel coordinates and verify
multiple resolutions under QEMU; finally add richer composition and repaint
behavior. Existing keyboard navigation, focus, taskbar, minimize/restore,
context-menu semantics, and app state should survive the renderer migration.

Pillow is suitable as a host-side asset pipeline, not a kernel dependency:
author original icon art as PNG, convert deterministically to a compact
documented pixel format during the build, and record provenance/licensing.
Do not embed Pillow or runtime PNG decoding in the freestanding kernel. This
reopened GUI work is now an explicit priority alongside the current milestone;
avoid claiming the desktop is graphical until the framebuffer path is booted
and exercised.

## 2026-11-23 — Add a bounded ATA PIO storage driver

Added `kernel/ata_pio.c`/`kernel/ata_pio.h`, a freestanding primary-channel ATA PIO driver for LBA28 disks. It probes with IDENTIFY DEVICE, rejects absent devices, ATAPI signatures, disks without LBA support, and zero-capacity responses, and exposes bounded single-sector 512-byte reads/writes with CACHE FLUSH completion. All port access is injected through callbacks so host tests can exercise register programming, byte order, bounds, no-device/error/timeout paths, and write flushing without privileged I/O.

Kernel startup probes only primary-master (ports 0x1F0/0x3F6) after the existing PCI/network setup. The Files app reports whether that device was detected. The probe issues no sector writes. A new disposable-disk QEMU target attaches a 16 MiB throwaway image; CI and release validation run it alongside the existing ISO and NE2K boot checks. GitHub Actions continue to force the Node 24 compatibility path.

This is a driver foundation, not persistent IDE storage: the RAM filesystem is still volatile, the ATA sector API is not yet connected to a filesystem volume, and no partition or volume is automatically modified. Before enabling writes from the IDE, AsterOS must define and validate an explicit volume layout and add checksummed/crash-recoverable filesystem commits.

PR #45 was merged as `b287cf8bef9d6edea23eab0a70d3b14a6ed4144e` after both pull-request workflows passed on 2026-11-23:
- [Build AI-OS](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45260818563) — full host suite (including ATA PIO tests), i686 kernel build, ISO, standard QEMU boot, NE2K boot, disposable ATA-disk boot, and build-artifact packaging.
- [Build and test AsterOS](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45260818664) — full regression suite, i686 build, ISO, and all three QEMU boot configurations.
- Both workflows forced the GitHub Actions Node 24 compatibility path.

The disposable-disk QEMU check verifies the attached-disk startup path only; it does not issue sector reads/writes. The host mock-I/O tests exercise sector transfer programming, byte order, LBA bounds, timeout/error handling, and cache-flush sequencing. Published [AsterOS v0.1.91](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.91) from the merge commit, with the kernel/build archive, bootable ISO, and SHA-256 manifest.

A follow-up status-documentation commit triggered the existing main-push release workflow again, producing [v0.1.92](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.92) from the same OS code. That second package contains no additional OS behavior; it is a documentation-only rebuild. The current build workflow publishes on every push to main, including status-only commits. Use `[skip ci]` for future post-validation log-only corrections or gate the release step on OS/build changes to avoid duplicate releases.

# Status

## 2026-11-22 — Add guest TinyLang diagnostics to the IDE

The reopened IDE milestone now has a real in-guest source-validation path. Added `kernel/tinylang_check.c`/`kernel/tinylang_check.h`, a bounded, allocation-free freestanding checker for the current TinyLang instruction, numeric, `db` string/escape, label, and forward-jump grammar. It validates the IDE's 1,023-byte buffer with fixed tables for up to 64 labels and 64 jump references; number parsing stays in 32-bit arithmetic for the i386 freestanding link.

F5 is decoded from the PS/2 Set 1 keyboard stream and routed through the desktop IDE. A failing check reports a 1-based source line and moves the editor cursor to that line; a successful check explicitly says it validated syntax/labels only. The checker does not generate machine code, write a `.COM` image, or launch a program. The host Python compiler remains the reference code generator, and the guest compiler/program loader remain open.

Added `tests/test_tinylang_check.c` for syntax, forward/duplicate/unresolved labels, numeric limits, byte strings and escapes, malformed statements, and line reporting. Added editor navigation coverage and a test-only VGA surface with `tests/test_gui.c`, which drives the actual desktop key handler through F5 diagnostics/highlighting, Save As, save, dirty-buffer refusal, and reopening `HELLO.TL`. `make check` now includes both the checker and GUI integration suites.

PR #43 validation passed on 2026-11-22:
- [Build and test AsterOS](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45069200503) — full host regression suite, i686 kernel build, GRUB ISO, and QEMU boot with and without the emulated RTL8029/NE2K adapter.
- [Push validation](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/45069196482) — same CI path, successful.
- GitHub Actions workflows continue to force the Node 24 compatibility path.

The host VGA harness exercises the real GUI event path, but the release checklist still requires a direct interactive QEMU keyboard session. No guest-side code generation or transient-program execution is claimed. IDE disk persistence and the user-mode BDOS ABI also remain unfinished.

## 2026-11-21 — Add a volatile RAM filesystem and IDE save/load

Advanced the reopened IDE milestone by adding `kernel/fs.c`/`kernel/fs.h`, a fixed-capacity kernel RAM filesystem with eight slots, 8.3-style names, and a 1,023-byte maximum file size. It validates and canonicalizes names, supports create/replace/read/stat/delete, rejects short read buffers without partial copies, and reports bounded errors. The service uses static storage and no heap allocation; contents are intentionally lost on reboot and there is no disk/block-device backend or user-mode BDOS ABI.

Added `kernel/ide_file.c`/`kernel/ide_file.h` as a host-testable bridge between the editor model and filesystem. Save updates the current filename and clears the dirty marker only after a successful write. Open refuses to replace a dirty buffer, validates the complete source before changing the editor, and leaves the filename and buffer unchanged on failure. The desktop now seeds `HELLO.TL`, provides Ctrl+S, Ctrl+Alt+S (Save As), and Ctrl+O prompts, and turns the Files app into a real RAM-file listing/open view. The 8.3 prompt accepts letters, digits, underscore, hyphen, and a single optional extension separator. Outside the filename prompt, Shift retains the desktop's hover-click/context-menu behavior; the prompt suppresses those clicks so shifted characters can be entered. Save As uses Ctrl+Alt+S rather than Ctrl+Shift+S.

Added host regressions for filename normalization, filesystem capacity and error paths, non-destructive reads, editor load/clean behavior, IDE save/open round trips, invalid text, and unsaved-buffer protection. Added the new modules and tests to the i386 kernel and `make check`. PR #42 validation passed on 2026-11-21: [Build AI-OS](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44948705441) and [Build and test AsterOS](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44948705452) both succeeded. The workflows passed the full host regression suite (including TinyLang, editor, filesystem, IDE-file, and keyboard tests), i686 cross-compiler checks, kernel build, GRUB ISO generation, QEMU boot without a NIC and with an emulated RTL8029/NE2K adapter, browser-demo regression checks, and validated build packaging. The workflows use the Node 24 compatibility path. QEMU smoke tests prove boot only; they do not simulate typing, so direct IDE desktop interaction remains open. The main-branch release workflow is expected to publish the validated build after merge. A QEMU boot smoke test can validate initialization, but it does not simulate IDE typing or menu use, so direct guest interaction remains a separate validation gap.

The IDE can now edit and save source files during one boot session, but it still cannot compile or execute them inside AsterOS. The next IDE work is TinyLang diagnostic/compile integration and a real transient-program loader; disk-backed persistence is a separate prerequisite for retaining files across reboot. Networking frame-peer validation remains open and was not marked complete.

## 2026-11-20 — Reopen IDE work with a usable in-memory editor

Returned to the explicitly reopened IDE/developer-tooling priority instead of extending the networking milestone again. Added a fixed-capacity, allocation-free editor module (kernel/editor.c and kernel/editor.h) and a sixth desktop application. The editor starts with a small TinyLang example and supports printable insertion, newline insertion, backspace, forward delete, left/right movement, Home/End, and vertical movement that preserves the preferred column across short lines. It scrolls the 80x25 VGA text window to keep the cursor visible and shows a modified marker plus an explicit warning that the buffer is volatile RAM only.

Extended the Set 1 keyboard decoder for extended left/right, Home/End, and Delete keys; expanded desktop hit-testing, launcher, taskbar, context targeting, and app switching to include IDE. The IDE accepts q and x as source text rather than treating them as close shortcuts; Escape and Alt+F4 still close the window. Added host tests for editing operations, line accounting, vertical cursor behavior, capacity limits, dirty state, key decoding, and desktop hit targets. Added the editor test to make check and linked the new module into the i386 kernel.

This is the first IDE slice, not a complete development environment. No guest file service exists, so the source cannot be saved or loaded and is lost on reboot. The guest does not run the Python host compiler and there is no transient-program loader, so compile/diagnostic/run integration remains open. The next dependency is a real BDOS-style filesystem API; after that, add file persistence, a host/guest compiler bridge with line diagnostics, and a genuine program launch path. Validation on commit `1e690c688f7323cd8ee0997e20590892581a13fe` passed: the full `make check` suite (including editor, keyboard, desktop-input, and TinyLang regressions), i686 cross-compiler/linker/assembler checks, kernel build, GRUB ISO generation, QEMU boot without a NIC, and QEMU boot with an emulated RTL8029/NE2K adapter. Branch-push CI [#44811006966](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44811006966), PR regression CI [#44811017236](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44811017236), and PR build/ISO/package validation [#44811017121](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44811017121) passed. The workflows exercised `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`. These are build and boot checks, not an automated typing session inside the editor; direct guest interaction remains to be exercised manually. The main-branch release workflow subsequently published [v0.1.88](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.88) on 2026-11-20 against merge commit `3fa51dfd2e712513ab49a9e775e4ef565e5f37c7`, with the build archive, bootable ISO, and `SHA256SUMS`.

## 2026-11-19 — Bring up the first PCI Ethernet adapter

Advanced the active November 16–29 networking-foundation milestone with a concrete RTL8029AS/NE2000 driver. The kernel now matches PCI vendor/device 10EC:8029, validates the assigned BAR0 as a 0x20-aligned I/O window within the 16-bit port range, and only then enables PCI I/O decoding. The driver uses the NE2000 16-bit programmed-I/O data port and bounded polling; it deliberately enables neither PCI bus mastering nor IRQs. It reads the station address from the 16-bit PROM layout, configures TX page 0x40 and an RX ring spanning pages 0x46–0x7F, registers `eth0` with the existing Ethernet II core, pads short frames to the Ethernet minimum, and validates receive status/count/next-page fields before dispatch. Receive packets that cross PSTOP are copied in two DMA-read segments. The driver is polling-only and supports this PCI ID only.

Added `tests/test_ne2k.c` with injected port-I/O and PCI-enable callbacks. Fixtures cover unsupported devices and BARs (including alignment/range/width), PCI-enable failure, reset/DMA timeouts, initialization, transmit padding, receive dispatch, malformed ring pointers/status, and receive-ring wrap. Updated the browser demo to distinguish the included NE2K guest driver from the still-unimplemented VirtIO driver and the missing IP/backend path. Added `make check-ne2k-iso` to boot the ISO with QEMU's `ne2k_pci` device, and moved timeout-status handling into `scripts/qemu-smoke.sh`: Make's `$?` automatic variable had been replacing an inline shell exit-status check with the prerequisite name, so the original QEMU smoke target could fail despite a successful timed boot. The engineering note records this pitfall.

PR [#40](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/pull/40) merged as `a1304b199645ab06afb9a37ff279e396616cfa05`. Latest PR-head [build/ISO/NE2K CI #44609569083](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44609569083), [PR regression CI #44609569087](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44609569087), and [push CI #44609557581](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44609557581) passed. Main-branch [build and release #44609745718](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44609745718) passed browser-demo tests, the full host/TinyLang suite, i686 cross-compiler/linker/assembler checks, kernel/ISO builds, QEMU boots with and without an emulated RTL8029/NE2K NIC, packaging, and SHA-256 generation. The [browser demo deployment #44609745441](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44609745441) also passed. Workflows exercised the Node 24 path with `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`.

Published [release v0.1.86](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.86) with the build archive, bootable ISO, and `SHA256SUMS`. This is Ethernet frame I/O groundwork, not end-to-end networking: the next checklist item remains a deterministic emulator-peer transmit/receive test; ARP/IPv4/DHCP/UDP/TCP and a configured v86 backend are still absent.

## 2026-11-18 — Decode assigned PCI resources and safely enable command bits

Advanced the active November 16–29 networking-foundation window with the next driver prerequisite. Added `asteros_pci_read_resources()` to decode currently assigned PCI BARs for type-0 endpoints, type-1 PCI bridges, and type-2 CardBus headers. It distinguishes I/O and memory space, reports BAR indices, 32-/64-bit widths, prefetchability, and base addresses, and correctly skips the upper slot of a 64-bit BAR. It deliberately does not probe BAR sizes, rewrite BARs, assign addresses, or infer resource lengths. Added a hardware-backed resource reader using the existing configuration-mechanism #1 path.

Added `asteros_pci_enable_command()` plus a hardware-backed device wrapper. The helper only sets the requested I/O-space, memory-space, and bus-master command bits, preserves other command bits, avoids redundant writes, and verifies the readback. The hardware callback uses a 16-bit write to the command register rather than writing the full command/status dword, avoiding accidental clearing of the adjacent write-one-to-clear PCI status bits. Drivers must validate their BAR type/range first and must not enable bus mastering until their DMA buffers are valid. No current boot path invokes these helpers; BAR sizing/assignment, MMIO mapping, bridge-window setup, interrupt routing, and the first NIC driver remain open.

Expanded `tests/test_pci.c` to cover endpoint I/O and memory BARs, prefetchable and 64-bit BARs, 64-bit slot consumption, PCI bridge and CardBus BAR layouts, unassigned slots, unsupported encodings/header types, failed configuration reads, command-bit preservation, status-register preservation, idempotent updates, rejected flags, failed writes, and readback verification. CI caught a synthetic-fixture ambiguity at configuration offset `0x18` (BAR2 for an endpoint but secondary-bus numbering for a type-1 bridge); the fixture now selects the meaning from the header type. Updated the README networking checklist and `docs/v86-networking.md` with the new API boundary and remaining driver work.

PR [#39](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/pull/39) merged as `bf3b588124ccef480cb5365608894703f089e94a`. PR-head [host/i386/ISO/QEMU CI #44396283545](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44396283545), [build/ISO #44396295285](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44396295285), and [additional CI #44396295368](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44396295368) all passed. Main-branch [build and release #44396470143](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44396470143) also passed: browser-demo regression tests, the full `make check` suite, i686 cross-compiler/linker/assembler checks, kernel build, GRUB ISO generation, QEMU ISO boot smoke test, artifact packaging, and SHA-256 generation. Workflows used `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`. The build published [release v0.1.85](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.85) against the merge commit with the build archive, bootable ISO, and checksum manifest.

## 2026-11-17 — Enumerate PCI buses for guest network-controller discovery

Advanced the active November 16–29 networking-foundation window with a real i386 PCI discovery path. Added `kernel/pci.h` and `kernel/pci.c`: PCI configuration mechanism #1 reads through ports `0xCF8/0xCFC`, a bounded bus queue follows configured PCI-to-PCI bridge secondary buses, multifunction devices expose functions 1–7 only when function 0 advertises them, and a queued-bus bitmap prevents duplicate/cyclic scans. Device records include B/D/F location, vendor/device IDs, revision, programming interface, class/subclass, header type, and interrupt line/pin. Kernel startup retains up to four class-`02` network-controller records through a small accessor API for future drivers.

Added `tests/test_pci.c` and `make check-pci`. Synthetic configuration fixtures cover absent functions, multifunction enumeration, non-bridge header types, duplicate bridges, a malformed back-edge, bus 255, decoded identity/class/interrupt fields, and invalid callback arguments. The scanner's injected configuration-read callback keeps traversal tests independent of privileged port I/O. Kernel startup invokes the real port-I/O scan while maskable interrupts are still disabled. Updated the README checklist to mark the Ethernet II core and PCI discovery subtasks complete while leaving the networking milestone open; `docs/v86-networking.md` now marks discovery as complete and makes BAR/resource setup, PCI command-register handling, and the first NIC driver the next dependency.

This is discovery only, not working networking. The module does not size or assign BARs, write PCI configuration space, enable I/O/memory decoding or bus mastering, configure interrupt routing, or initialize a NIC. No NE2K/VirtIO driver, ARP/IPv4 stack, or v86 network backend exists, and no network connectivity is claimed. The previous IDE/developer-tooling milestone remains incomplete because AsterOS still lacks a transient-program loader and native TinyLang execution; the current networking window remains active.

PR #38 merged as `0a9f8d0a7da86742287f007c085d182068af80b9`. PR [CI #44173922007](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44173922007) and [build/ISO #44173921937](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44173921937) passed. Main-branch [CI #44174163385](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44174163385), [build/release #44174163407](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44174163407), and [Pages deployment #44174163423](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/44174163423) all succeeded. Validation included the full host regression suite (`PCI enumeration: tests passed`), TinyLang checks, i686 cross-compiler/linker/assembler checks, the kernel build, GRUB ISO generation, QEMU ISO boot smoke test, browser demo tests, and Pages deployment. Workflows forced JavaScript actions through Node 24. The main build published [release v0.1.84](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.84) against the merge commit with the build archive, bootable ISO, and SHA-256 manifest. This status/checklist-only follow-up uses `[skip ci]` to avoid generating a duplicate source-identical release.

## 2026-11-16 — Establish a driver-neutral Ethernet II network core

Advanced the active November 16–29 networking-foundation window with the first guest-side network core. Added `kernel/net.h` and `kernel/net.c`: a fixed four-interface registry, eight EtherType handler slots, validation for interface names/unicast MACs/68–1500-byte MTUs, link-state controls, synchronous transmit callbacks, and bounded Ethernet II receive dispatch. Receive rejects short/oversized frames and IEEE 802.3 length fields before dispatching the payload by EtherType. The kernel initializes the core at startup and links it into the i386 image. Added `tests/test_net.c` with a mock driver covering invalid and duplicate interfaces, registry limits, link transitions, minimum/maximum MTU boundaries, transmit success/failure, malformed frames, missing handlers, and EtherType dispatch.

This is deliberately not a claim of working networking. No PCI enumerator or NE2K/VirtIO driver exists yet, so no interface registers at boot; there is also no ARP/IP/DHCP/UDP/TCP stack or configured v86 network backend. The browser selector only chooses the emulated NIC exposed to the guest. Updated the root README and `docs/v86-networking.md` with the interface contract and a staged PCI/driver/protocol/backend sequence. The prior IDE/developer-tooling checklist item remains open because there is still no transient-program loader or in-OS TinyLang compiler; the networking window also remains open.

PR #37 merged as `47ab5d7893bf0d9c17b00c758e76b5f5cf9ee461`. PR validation [CI #43954489980](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43954489980) and [build/ISO #43954490126](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43954490126) passed; the branch-push CI [#43954478835](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43954478835) also passed. Main-branch [CI #43954661909](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43954661909), [build/release #43954662033](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43954662033), and [Pages deployment #43954661864](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43954661864) all succeeded. Validation included the full host regression suite (including `network core: tests passed`), TinyLang checks, the i386 cross-toolchain/kernel build, GRUB ISO generation, and the repository's bounded QEMU ISO boot smoke test. All workflows forced JavaScript actions through Node 24. Published [release v0.1.83](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.83) against the merge commit with the build archive, bootable ISO, and SHA-256 manifest.

The daily engineering guardrails now record GitHub's updated runtime dates: Node 24 became the default for hosted JavaScript actions on June 16, 2026, and Node 20 was removed on September 23, 2026. The existing workflows already force Node 24 and require no CI migration in this run.

## 2026-11-15 — Coalesce laptop touchpad double-tap clicks

Added a PIT-backed 300 ms left-click coalescing window so two quick left-button tap pulses reported by a laptop touchpad produce one desktop activation, matching a physical left click. Pointer motion and right/middle buttons remain immediate. A single left click is intentionally delayed up to 300 ms while the OS waits to see whether a second tap arrives; rapid repeated left clicks from a regular mouse are coalesced too because the current PS/2 input stream does not identify the device source. This depends on touchpad firmware reporting tap-to-click as standard PS/2 left-button events; raw Synaptics/absolute touchpad gesture support is not implemented. Added regression tests for single clicks, rapid double taps, later independent clicks, and 32-bit timer wraparound. The 32-bit i386 protected-mode target and existing boot path are unchanged. PR #36 merged as `796c0dfcba5be6a180f7fc8a5ef85a30ef172493`. PR validation [Build and test AsterOS #43773859194](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43773859194) and [Build AI-OS #43773863838](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43773863838) passed. Merge-triggered [CI #43773964669](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43773964669), [Pages deployment #43773964687](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43773964687), and [build/release #43773964695](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43773964695) all succeeded, including the i386 build, GRUB ISO generation, and QEMU boot smoke test. The main build published [release v0.1.82](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.82) against the merge commit with the build archive, bootable ISO, and SHA-256 manifest. The active November 2–15 IDE/developer-tooling milestone remains open; this input enhancement does not change its checklist status.

## 2026-11-15 — TinyLang quoted ASCII byte strings

The active November 2–15 IDE/developer-tooling milestone remains open. Extended TinyLang's existing `db` directive to accept double-quoted ASCII strings mixed with numeric byte operands. Strings support `\\n`, `\\r`, `\\t`, `\\0`, `\\"`, `\\\`, and `\\xHH`; comment markers and label colons are recognized only outside quoted strings. Added `toolchain/examples/strings.tl` and regression coverage for exact emitted bytes, commas and comment punctuation inside strings, URL-like colons, escaped quotes/backslashes, all documented escapes, non-ASCII input, malformed escapes, unterminated strings, and missing separators. The flat i386 image format and 0x100 load base are unchanged. PR #35 merged as `59ba557ca93a398eeeee8073fb2bdd344cd84c91`. Final PR workflows [Build AI-OS #43757274150](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43757274150) and [Build and test AsterOS #43757274163](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43757274163) passed, including TinyLang tests, i386 cross-toolchain/kernel build, GRUB ISO generation, and QEMU boot smoke tests. Merge-triggered [build/release #43757394850](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43757394850) and [Pages deployment #43757394941](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43757394941) also succeeded. The build published [release v0.1.80](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.80) against the merge commit with the build archive, bootable ISO, and SHA-256 manifest. Workflows continue to force JavaScript actions through Node 24. This is still host-side compiler tooling; AsterOS has no transient-program loader or native TinyLang execution path, so the IDE milestone is not complete. The follow-up status-only push also ran the normal main workflows and published a source-identical docs-only [release v0.1.81](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.81); use `[skip ci]` in future status-only commit messages to avoid redundant release version bumps.

## 2026-11-14 — TinyLang duplicate-label diagnostics identify the first definition

The active November 2–15 IDE/developer-tooling milestone remains open. TinyLang now records the source line where each label is first defined and reports both locations when a duplicate is encountered (for example, `line 5: duplicate label 'first'; first defined on line 2`). The CLI regression includes a leading comment and blank line to verify source-line accounting and confirms that a rejected compile does not create an executable. The compiler's `compile_source()` return type, symbol addresses, jump fixups, and emitted program bytes are unchanged. Updated the TinyLang guide. PR #34 merged as `5fedfac55238c2244b66525039c954add055f3b3`. Final PR checks [Build and test AsterOS #43639738170](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43639738170), [Build AI-OS #43639738193](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43639738193), and branch-push [CI #43639733260](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43639733260) all passed. Merge-triggered [CI #43639861487](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43639861487), [build/release #43639861453](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43639861453), and [Pages deployment #43639861527](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43639861527) also succeeded. Validation included the full TinyLang suite, keyboard/terminal/desktop/PS/2 tests, i386 cross-toolchain and kernel build, bootable GRUB ISO, QEMU ISO boot smoke test, artifact packaging/checksums, and browser demo deployment. The main build published [release v0.1.79](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.79) against the merge commit with the build archive, ISO, and SHA-256 manifest. The workflows continue to force JavaScript actions through Node 24. This remains host-side compiler tooling; AsterOS still has no transient-program loader or native TinyLang execution path, so the milestone is not complete.

## 2026-11-13 — One-command TinyLang inspection bundle

The active November 2–15 IDE/developer-tooling milestone remains open. Added `make inspect SOURCE=...` to collect a TinyLang source's flat `.com` image, deterministic `.map` symbol addresses, and source-correlated `.lst` byte listing in one directory (default `build/inspect/`, overridable with `INSPECT_DIR`). Added `check-inspect` to `make check`; it verifies all three artifacts, the expected label address and resolved jump bytes, and byte-for-byte equivalence with the normal example image. Root and toolchain documentation now describe the workflow. This remains host-side tooling and does not claim in-OS program execution. PR #33 merged as `eb86a969090fd92a9176549fd2cddc802608524b`. Final PR workflows [Build and test AsterOS #43501061483](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43501061483) and [Build AI-OS #43501061406](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43501061406) passed; their logs show the inspection bundle and exact map/listing checks succeeded. Main-branch [CI #43501321863](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43501321863), [build/release #43501321995](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43501321995), and [Pages deployment #43501321832](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43501321832) all passed. The main build generated the i386 kernel, bootable ISO, and QEMU ISO smoke test, and published [release v0.1.78](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.78) against the merge commit with the build archive, ISO, and SHA-256 checksums. Workflows continue to set `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`.

## 2026-11-12 — Keep TinyLang listing images after Make completes

The first full `make check` log showed GNU Make deleting `build/listings/*.com` as intermediate files after producing the `.lst` outputs. Marked the companion images `.SECONDARY` and extended `check-listings` to assert every image remains present after the target finishes. This keeps the documented `make listings` output available for inspection after Make exits. PR #32 merged as `ef909198ddc3d494b1f031d5e94eaeac02996e2b`. Its final PR workflows [Build and test AsterOS #43305654385](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305654385) and [Build AI-OS #43305654340](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305654340) passed. The branch-push CI [#43305646783](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305646783) also passed; its log shows each of the three `.com` companion images remained present after `make check` (no intermediate-file cleanup), and the i386 ISO/QEMU smoke test passed. Main-branch CI [#43305825678](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305825678), build/release [#43305825505](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305825505), and Pages deployment [#43305825497](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305825497) all succeeded. Release [v0.1.77](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.77) targets the merge commit and includes the build archive, ISO, and SHA-256 checksums.

## 2026-11-12 — Generate source listings for the TinyLang example collection

The active November 2–15 IDE/developer-tooling milestone remains open. Extended the source-listing workflow with `make listings`, which creates a `.lst` and matching `.com` image for every bundled TinyLang example under `build/listings/`. Added `check-listings` to `make check`; each listing rule verifies that its sidecar is non-empty and its companion image matches the normal example build byte-for-byte. This gives the beginner toolchain a one-command reference set without changing executable bytes or claiming in-OS execution. PR #31 merged as `0e3b91f5f74a64b94bcc4245a22ecd38f0e4ff55`. Its PR workflows [Build and test AsterOS #43305047350](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305047350) and [Build AI-OS #43305047360](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305047360) passed, including the new listing generation checks and i386 ISO/QEMU smoke test. Main-branch CI [#43305238223](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305238223), build/release [#43305238067](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305238067), and Pages deployment [#43305238039](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/43305238039) all succeeded. Release [v0.1.76](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.76) targets the merge commit and includes the build archive, ISO, and SHA-256 checksums. The subsequent PR #32 fixed Make's removal of listing companion images, and v0.1.77 contains that follow-up.

## 2026-11-10 — Prevent TinyLang builds from overwriting their source

The active November 2–15 IDE/developer-tooling milestone remains open. Review of the new `--map` and custom-output workflow found a destructive edge case: the compiler rejected map/source and map/output collisions, but still allowed the executable output to name the source file itself. The CLI now rejects source/output aliases before reading or writing artifacts, including normalized paths, symlinks, and existing hard links; the same alias-aware check protects map/source and map/output destinations. Regression coverage verifies that direct, symlink, and hard-link output aliases fail without changing source contents. The local environment could not resolve github.com, so checkout-based validation was unavailable; GitHub Actions supplied the build/test environment. Final PR-head workflows [Build AI-OS #42897136546](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42897136546) and [Build and test AsterOS #42897136593](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42897136593) both passed. After merge, [main build/release #42897351983](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42897351983), [kernel/ISO/QEMU CI #42897352091](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42897352091), and [Pages deployment #42897352043](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42897352043) also succeeded. Their logs confirm the direct, symlink, and hard-link collision regressions, TinyLang suite, i386 cross-toolchain/kernel build, bootable ISO generation, QEMU ISO boot smoke test, and browser demo checks all passed. Release [v0.1.75](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.75) targets merge commit `4ce37e3257cabe800ad4c62c6ba3217cea28481e` and includes the build archive, ISO, and SHA-256 checksums.

## 2026-11-09 — TinyLang symbol maps for label and jump inspection

The active November 2–15 IDE/developer-tooling milestone remains open. TinyLang now exposes its existing label addresses through an optional `--map PATH` compiler output, and `make compile` forwards an optional `MAP=...` destination. The deterministic map lists each symbol's 0x100-based load address and offset within the flat image, sorted by address and name; it leaves executable bytes unchanged and is deliberately unavailable in `--check` mode. Regression coverage checks exact map contents for aliases at the same address, relative-jump layout, nested map paths, invalid option combinations, path collisions, and no artifacts after unresolved-label errors. `make check-compile` now exercises the Make-level `MAP` path against the jump-over-data example. Final PR-head validation passed: [Build and test AsterOS #42697516267](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42697516267) and [Build AI-OS #42697516334](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42697516334) both succeeded. The logs confirm exact TinyLang symbol-map regression output, the Make-level `MAP` path, unchanged program bytes, i386 kernel compilation, bootable ISO generation, and the `qemu-system-i386` boot smoke test; browser demo tests and release packaging also passed. After merge, [main CI #42697717762](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42697717762), [main build/release #42697717592](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42697717592), and [Pages deployment #42697717550](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42697717550) all succeeded. Release [v0.1.74](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.74) targets the merged feature commit and includes the build archive, ISO, and checksums.

## 2026-11-07 — Add a one-command TinyLang source build target

The active November 2–15 IDE/developer-tooling milestone remains open. The compiler could already build arbitrary files, but users had to remember its Python invocation; `make program` only built the fixed hello example and `make examples` built the repository collection. Added `make compile SOURCE=... [OUTPUT=...]` so a beginner can build an edited source through the same Make workflow, with an automatically created destination directory and a predictable default output name. Added `check-compile` to `make check`; it verifies both the derived default path and an explicit nested output against the known-good example images byte-for-byte. Root and toolchain documentation now show the workflow. Outputs remain host-generated flat images; no native loader or in-OS execution is claimed. PR #27 merged as `0f43f6153b95bf3d1804185b90cf71743ff0d664`. PR workflows [Build AI-OS #179](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42410766908) and [Build and test AsterOS #300](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42410766928) passed, including the new `check-compile` regression, host tests, i386 toolchain/kernel build, ISO generation, and QEMU boot smoke test. The final main-branch runs [build/release #42410878736](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42410878736), [CI/QEMU #42410878780](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42410878780), and [Pages deployment #42410878771](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42410878771) also succeeded. Release [v0.1.72](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/releases/tag/v0.1.72) targets the merge commit and includes the build archive, ISO, and checksums.

## 2026-11-06 — Build and validate the TinyLang example collection

The active November 2–15 IDE/developer-tooling milestone remains open. Until now, `make program` built only `hello.tl`, so the repository had no single command to compile and keep a growing beginner example set healthy. Added `make examples` to compile every `toolchain/examples/*.tl` source into `build/examples/*.com`; `make check` now builds and verifies that complete collection. Added arithmetic and jump-over-data examples covering decimal/hex operands, relative forward jumps, inline labels, and byte data. TinyLang regression tests compile every example, require a non-empty image ending in the current `exit` opcode, and assert exact bytes for the two new examples. These remain host-built flat images; the kernel still has no transient-program loader, so this work does not claim in-OS execution.

Final PR-head and main-branch validation passed: [PR CI #42290952030](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42290952030), [PR build/ISO/QEMU #42290951876](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42290951876), [main CI/ISO/QEMU #42291101979](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42291101979), [release packaging/publication #42291102236](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42291102236), and [browser demo deployment #42291102170](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/42291102170) all succeeded.

## 2026-11-05 — TinyLang malformed-instruction diagnostics

The active November 2–15 IDE/developer-tooling milestone remains open. TinyLang previously reported a generic unknown-statement error when a recognized instruction had missing operands or an invalid register, making beginner mistakes harder to correct. The compiler now distinguishes malformed `mov`, `add`, `sub`, `int`, `jmp`, `db`, and `exit` statements; it shows each instruction's expected operand form, identifies unsupported `mov` registers, and explains the current EAX-only restriction for `add`/`sub`. Regression tests cover missing operands, missing commas, unsupported registers, extra `exit` operands, and source-line attribution. The host TinyLang suite and example compilation pass locally; full i386 build, ISO/QEMU validation, and release are pending CI.

## 2026-11-04 — Define TinyLang numeric literal syntax

The active November 2–15 IDE/developer-tooling milestone remains open. TinyLang's documented syntax says decimal or hexadecimal, but `int(token, 0)` rejected zero-padded decimal values such as `0008` and also inherited undocumented Python forms such as binary prefixes and digit separators. Numeric parsing now accepts unsigned decimal and `0x` hexadecimal explicitly; leading zeroes stay decimal, malformed forms receive source-line diagnostics, and 32-bit overflow is checked before conversion so huge operands cannot trigger Python's integer-string digit limit. Regression coverage exercises every immediate-bearing instruction, zero-padded decimal, uppercase hexadecimal, invalid host-language forms, and decimal/hex overflow. The compiler, tests, and style/toolchain documentation are updated; full repository CI, ISO/QEMU validation, and release are pending.

## 2026-11-03 — Reject malformed TinyLang byte lists

The active November 2–15 IDE/developer-tooling milestone remains open. TinyLang previously filtered empty comma-separated `db` operands, so typos such as `db 1,,2` silently emitted a different image; a bare `db` also fell through to a generic unknown-statement error. The compiler now reports an empty byte list or empty byte operand with the source line and rejects leading, repeated, and trailing commas. Valid byte lists retain their exact output. Regression tests cover valid boundary bytes, bare `db`, `db 1,,2`, `db 1,`, `db ,1`, and a malformed list on line 2. PR #23 code commit `a8857bcfe657c9836bd40e1cd4cf3897e268030c` passed [Build and test AsterOS run #272](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41710213148) and [Build AI-OS run #170](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41710213203): TinyLang tests, browser regression tests, i386 toolchain/kernel build, ISO generation, QEMU ISO boot smoke test, packaging, and checksum generation all succeeded. This status update requires the PR checks to rerun on the final documentation commit before merge. A local checkout/test run was unavailable because this environment cannot resolve github.com.

## 2026-11-02 — TinyLang inline labels and source-line diagnostics

The active November 2–15 IDE/developer-tooling milestone prioritizes useful compiler diagnostics and a practical TinyLang workflow. The style guide already allowed labels to share a line with an instruction, but the compiler only recognized a label when the colon ended the entire statement. TinyLang now records a label before compiling any same-line instruction, preserving the existing flat-image address and relative-jump fixup model. Second-pass undefined-label and out-of-range jump errors now include the originating source line. Regression tests cover inline forward labels and exact relative-jump bytes, undefined labels on the first and later lines, and duplicate labels on the second line. The toolchain README documents the supported syntax and diagnostics. Main-branch validation passed: [kernel/ISO/QEMU run](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41520454211), [release packaging/publication run](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41520454367), and [Pages deployment](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41520455401). The release workflow completed successfully for the validated v0.1.67 build.

## 2026-11-01 — Desktop milestone completed; Alt+F4 close shortcut

The desktop now recognizes Alt+F4 from either left or right Alt in the PS/2 Set 1 decoder and routes it through the existing explicit-close path. The shortcut dismisses an open context menu, closes the active application using the same terminal-state policy as Esc/Q/X, and is harmless on the desktop with no active window. Host regression tests cover both Alt keys, release handling, F4 without Alt, and modifier reset.

The October 19–November 1 desktop milestone is complete: the VGA shell now has consistent single-window focus switching, keyboard and mouse open/close paths, taskbar minimize/restore, target-aware context menus, persistent terminal state across app switches, and bounded PS/2 mouse initialization with keyboard-only fallback. The GUI remains layered above the i386 kernel; no larger graphics stack was introduced.

PR #21 merged as `19d8b48d8ff4df40569116ae6dbd2499877979a2`. Pull-request workflows passed `make check`, i386 kernel/ISO builds, QEMU ISO boot smoke testing, and browser demo regression tests. Main-branch workflows [41345552266](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41345552266), [41345552221](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41345552221), and [41345552248](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/41345552248) all passed; the Pages deployment succeeded. Release v0.1.65 was published with the bootable ISO, build archive, and SHA-256 checksums.

The QEMU check is an automated boot smoke test, not an interactive Alt+F4 demonstration. A local interactive emulator session was unavailable because this environment could not resolve github.com. The next scheduled development window is November 2–15 for IDE and developer tooling; connect TinyLang diagnostics and a practical edit/build/run workflow without claiming native/self-hosting support.

## 2026-10-31 — Context-menu close action follows its target

The active October 19–November 1 desktop milestone remains open. The context menu previously labeled its final action based only on whether any app was active, and always closed that active app. Right-clicking a different taskbar app or a desktop area could therefore show “Close window” and close an unrelated foreground app. The menu now shows “Close window” only when the context target is the foreground app; otherwise it shows “Show desktop”, which preserves terminal draft/output state. Added host regression coverage for matching, mismatched, desktop, and invalid targets. Final PR workflows passed host regression tests, TinyLang checks, i386 toolchain/kernel and ISO builds, QEMU ISO boot smoke test, and browser demo tests on commit `96fe2547db19a057f457ea9c5135b30eeb80d614`.

## 2026-10-30 — Bound PS/2 mouse initialization waits

The active October 19–November 1 desktop milestone remains open. The polling kernel previously waited forever for PS/2 controller input/output status and accepted any response byte after enabling the mouse, so absent or unresponsive auxiliary hardware could hang boot. Added a bounded, host-testable status-wait helper, require the mouse's 0xFA streaming-mode acknowledgement, and continue the keyboard-driven desktop if initialization fails. Auxiliary bytes are still drained but ignored unless initialization succeeds. Added wait-success, masked-status, exact-timeout, null-reader, and zero-attempt regression tests. The Makefile now runs those tests and links the helper into the i386 kernel.

PR #18 merged as `52fbb0228eadc9601a19c1aea440a2a5339d699a`. Host tests, existing keyboard/terminal/desktop/TinyLang checks, i386 toolchain and kernel checks, ISO generation, QEMU boot smoke test, and build artifact upload passed in both PR workflows. Tag v0.1.62 resolves to the source containing this change; the available GitHub integration does not expose a separate release-asset inventory, and no interactive no-mouse QEMU test was performed.

The CI logs also exposed a non-fatal Node 20 runtime warning from `actions/upload-artifact@v5` despite `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24=true`. Follow-up workflow maintenance upgrades artifact upload to v7, Pages actions to their Node 24-native major versions, and `softprops/action-gh-release` to v3. Keep the Node 24 force enabled; do not use the insecure Node 20 fallback.

## 2026-10-29 — Preserve terminal state across desktop focus changes

The active October 19–November 1 desktop milestone remains open. Switching away from Terminal no longer clears its last result/output, and restoring it after minimizing or using another application returns to the same terminal view and unfinished draft. Explicitly closing Terminal clears its draft and visible result; closing a different app no longer discards the terminal draft. Removed the single `minimized_app` marker because it incorrectly coupled terminal state preservation to the last minimized app. Added a host-testable close policy regression test. Build/ISO/QEMU validation and release are pending.

## 2026-10-28 — Taskbar minimize and restore

The active October 19–November 1 desktop milestone remains open. Clicking the active app's taskbar button now minimizes the single foreground view to the desktop; selecting that app again restores its previous terminal output and unfinished input. Clicking Start also returns to the desktop while retaining the minimized-app marker. Explicit close still discards the terminal draft and clears the marker. Added host-testable helpers for taskbar minimize decisions and activation output-reset policy, with regression coverage for restore versus app-switch behavior. The current CI workflows already force JavaScript actions to Node 24. Validation and release are pending for this change.

## 2026-10-27 — Context-menu window targeting and focus preservation

The active October 19–November 1 desktop milestone remains open. Context-menu Open now resolves clicks inside the foreground window to that application, rather than returning no target because normal hit testing correctly blocks click-through. App activation is centralized so clicking an already active taskbar item or reopening the same app does not clear its terminal output or unfinished input. Switching between apps with Tab, the taskbar, or context actions preserves the terminal draft; explicit window close still discards it. Added host regression tests for foreground-window context targets and focus-change detection. The existing Node 24-forced CI workflows remain current; validation and release are pending for this change.



## 2026-10-26 — Context-menu keyboard navigation

The active October 19–November 1 desktop milestone remains open. The context menu now has a visible selected row and supports Up/Down (or W/S) navigation with wraparound plus Enter/Space activation; Escape still dismisses it. Keyboard and mouse activation share the same action handler so menu behavior stays consistent. Host-testable row navigation coverage was added to `tests/test_desktop_input.c`. CI run [40384985686](https://github.com/ThatOneMemeGuyFromYoutube/ai-os/actions/runs/40384985686) passed on commit `83e2b41`: host regression tests, TinyLang checks, i386 cross-toolchain/kernel build, bootable ISO build, and QEMU ISO smoke test all succeeded. The PR-specific build/release workflow runs are still in progress; publish a new release only after the merge-triggered main build succeeds.


## 2026-10-25 — Context-menu boundary handling

The desktop context menu now uses host-testable placement and hit-test helpers in `kernel/desktop_input.c`. The menu stays inside the 80x25 VGA text grid, and clicks on its border or outside it dismiss the menu without accidentally selecting an item. Regression tests cover the three action rows, all borders, outside clicks, and bottom-right placement. Source review also caught and fixed an over-escaped NUL literal in the Open action's terminal reset.

This advances the active October 19–November 1 desktop milestone but does not complete it; focus, window lifecycle, and other desktop behavior remain. CI run 40226928274 passed host tests, i386 kernel and ISO builds, and the QEMU ISO smoke test for the code change. Local checkout is unavailable in this environment because github.com DNS resolution fails.

## 2026-10-17 — Terminal history integration and branch compatibility

Implemented the history API previously declared in `kernel/terminal.h` and switched the VGA GUI shell to use the same state object instead of maintaining separate history buffers. The input limit now reuses `ASTEROS_TERMINAL_LINE_MAX`, keeping the GUI and API buffer contracts aligned. Empty-history `!!` no longer overwrites the last-command slot. Host regression tests cover no-history repeat, successful repeat, an undersized destination that must remain unchanged, truncation to the UI limit, and clearing.

The integration passed the repository's PR workflows: host keyboard/terminal and TinyLang tests, i386 cross-toolchain checks, kernel and ISO builds, and the QEMU ISO smoke test. The active October 8–18 command/input checklist is complete; the next scheduled window is October 19–November 1 for window-system and desktop behavior.

Branch audit found no other ahead-only implementation that could be safely merged as-is: the remaining keyboard branch uses the older `keyboard_decode`/`keyboard_reset` ABI, while current `main` uses `keyboard_decode_scancode`/`keyboard_reset_state`; the old GUI branch contributes an obsolete build workflow, not a missing desktop feature. Those snapshots were not merged over newer code.

## 2026-10-12 — Terminal command parsing

The terminal now uses a standalone command parser instead of matching raw input strings inside the VGA renderer. Command names are case-insensitive, trailing whitespace is tolerated, unsupported arguments are rejected explicitly, `echo` preserves spacing within its text, and `!!` is parsed as a distinct repeat request. The `history` view snapshots the previous command before rendering, fixing the earlier self-reporting bug; `history clear` clears that snapshot. Host regression tests cover aliases, whitespace, argument handling, history commands, and unknown input.

The terminal remains a demo shell: its `pwd`, `apps/ls`, and Files/Programs views do not provide filesystem or transient-process services.

## 2026-10-11 — Keyboard input foundation

The PS/2 Set 1 decoder is now a standalone, host-testable kernel module wired into the existing polling input path. It handles printable keys, Shift/Caps Lock, Escape, Tab, Enter, Backspace, and GUI up/down navigation. The new regression test runs as part of `make check`; this remains a polling decoder, not an interrupt-driven keyboard subsystem.

The GUI now labels the Files view as presentation-only and the Programs view as a built-in application inventory; the terminal identifies its shell behavior as a demo because filesystem and transient-process services are not wired yet. Keep the active README milestone open while command parsing and input ergonomics remain unfinished.

## 2026-08-26

AsterOS skeleton created. The repository now documents the intended Concurrent CP/M-inspired architecture, has a 32-bit i386 build skeleton, a multiboot-compatible entry stub, a tiny kernel/CCP placeholder, a beginner program example, and a staged path toward an in-OS compiler and self-hosting.

Next useful implementation step: establish the protected-mode runtime and keyboard/console service ABI, then turn the CCP placeholder into an interactive command processor.
