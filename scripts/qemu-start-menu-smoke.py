#!/usr/bin/env python3
"""Exercise the pixel-backed desktop through QEMU PS/2 input and its cell shadow."""
import argparse
import os
import socket
import subprocess
import struct
import sys
import tempfile
import time
from pathlib import Path

TEXT_BUFFER_SYMBOL = "asteros_gui_text_buffer"
TEXT_BUFFER_BYTES = 80 * 25 * 2
TEXT_BUFFER_ADDRESS = None


class QemuMonitor:
    def __init__(self, connection):
        self.connection = connection
        self.read_prompt()

    def read_prompt(self, timeout=5.0):
        deadline = time.monotonic() + timeout
        received = bytearray()
        while b"(qemu) " not in received:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise TimeoutError("QEMU monitor did not return its prompt")
            self.connection.settimeout(remaining)
            chunk = self.connection.recv(4096)
            if not chunk:
                raise RuntimeError("QEMU monitor disconnected")
            received.extend(chunk)
        return bytes(received)

    def command(self, command, timeout=5.0):
        self.connection.sendall(command.encode("ascii") + b"\n")
        return self.read_prompt(timeout).decode("utf-8", "replace")


def connect_monitor(path, process, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError("QEMU exited before its monitor became ready")
        connection = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        try:
            connection.connect(path)
            return QemuMonitor(connection)
        except (FileNotFoundError, ConnectionRefusedError):
            connection.close()
            time.sleep(0.05)
    raise TimeoutError("QEMU monitor socket was not ready")


def find_elf_symbol(kernel, symbol):
    image = kernel.read_bytes()
    if len(image) < 52 or image[:4] != b"\x7fELF" or image[4] != 1 or image[5] != 1:
        raise RuntimeError("QEMU smoke requires a little-endian ELF32 kernel")
    header = struct.unpack_from("<HHIIIIIHHHHHH", image, 16)
    section_offset = header[5]
    section_entry_size = header[10]
    section_count = header[11]
    if section_entry_size < 40 or section_offset + section_entry_size * section_count > len(image):
        raise RuntimeError("kernel ELF section table is invalid")

    sections = []
    for index in range(section_count):
        offset = section_offset + index * section_entry_size
        sections.append(struct.unpack_from("<IIIIIIIIII", image, offset))

    for section in sections:
        if section[1] != 2:  # SHT_SYMTAB
            continue
        string_index = section[6]
        entry_size = section[9]
        if string_index >= len(sections) or entry_size < 16:
            continue
        strings_section = sections[string_index]
        strings = image[strings_section[4]:strings_section[4] + strings_section[5]]
        start = section[4]
        end = start + section[5]
        for offset in range(start, end - 15, entry_size):
            name_offset, value, size = struct.unpack_from("<III", image, offset)
            if name_offset >= len(strings):
                continue
            name_end = strings.find(b"\0", name_offset)
            if name_end < 0:
                continue
            name = strings[name_offset:name_end].decode("utf-8", "replace")
            if name == symbol:
                if size < TEXT_BUFFER_BYTES or value + TEXT_BUFFER_BYTES > 0x100000000:
                    raise RuntimeError(f"ELF symbol {symbol} has an invalid extent")
                return value
    raise RuntimeError(f"ELF symbol {symbol} was not found in {kernel}")


def read_text_buffer(monitor, destination):
    if TEXT_BUFFER_ADDRESS is None:
        raise RuntimeError("kernel text-buffer address was not resolved")
    destination.unlink(missing_ok=True)
    response = monitor.command(
        f'pmemsave {TEXT_BUFFER_ADDRESS:#x} {TEXT_BUFFER_BYTES} "{destination.as_posix()}"'
    )
    if "Error" in response or not destination.is_file():
        raise RuntimeError(f"QEMU could not save the kernel cell buffer: {response.strip()}")
    raw = destination.read_bytes()
    if len(raw) != TEXT_BUFFER_BYTES:
        raise RuntimeError(f"unexpected cell-buffer dump size: {len(raw)}")
    characters = raw[0::2]
    return [
        characters[row * 80:(row + 1) * 80].decode("latin-1")
        for row in range(25)
    ]


def wait_for_screen(monitor, destination, process, predicate, description,
                    timeout):
    deadline = time.monotonic() + timeout
    last_rows = []
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError(f"QEMU exited while waiting for {description}")
        last_rows = read_text_buffer(monitor, destination)
        if predicate(last_rows):
            return last_rows
        time.sleep(0.1)
    visible = "\n".join(last_rows[:22])
    raise TimeoutError(f"timed out waiting for {description}\n{visible}")


def send_key(monitor, key, hold_ms=100):
    monitor.command(f"sendkey {key} {hold_ms}")


def send_text(monitor, text):
    for character in text:
        if character == " ":
            send_key(monitor, "spc", 80)
        elif character.isascii() and character.isalpha():
            send_key(monitor, character.lower(), 80)
        else:
            raise ValueError(f"unsupported QEMU test character: {character!r}")


def run(args):
    global TEXT_BUFFER_ADDRESS
    iso = Path(args.iso).resolve()
    kernel = Path(args.kernel).resolve()
    if not kernel.is_file():
        raise FileNotFoundError(f"kernel ELF not found: {kernel}")
    TEXT_BUFFER_ADDRESS = find_elf_symbol(kernel, TEXT_BUFFER_SYMBOL)
    if not iso.is_file():
        raise FileNotFoundError(f"ISO not found: {iso}")
    build_dir = Path(args.build_dir).resolve()
    build_dir.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="qemu-start-menu-", dir=build_dir) as temp:
        monitor_path = os.path.join(temp, "monitor.sock")
        screen_path = Path(temp) / "text-buffer.bin"
        command = [
            args.qemu,
            # Standard VGA exposes the 32-bpp VBE mode requested by AsterOS.
            "-vga", "std",
            "-cdrom", str(iso),
            "-boot", "d",
            "-display", "none",
            "-serial", "none",
            "-monitor", f"unix:{monitor_path},server,nowait",
            "-no-reboot",
            "-no-shutdown",
        ]
        process = subprocess.Popen(
            command, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
        )
        monitor = None
        try:
            monitor = connect_monitor(monitor_path, process, args.timeout)
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "AsterOS" in rows[0],
                "the AsterOS desktop", args.timeout,
            )

            # Exercise app help from the actual running guest.
            send_key(monitor, "t")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "AsterOS terminal" in rows[5],
                "the Terminal application", 3.0)
            send_text(monitor, "help files")
            send_key(monitor, "ret")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Browse and open files" in rows[10] and
                             "no disk mount" in rows[13],
                "Files help and storage limitations", 3.0)
            send_text(monitor, "help ide")
            send_key(monitor, "ret")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Edit TinyLang source" in rows[10] and
                             "F5 does not compile" in rows[13],
                "IDE help and compiler limitations", 3.0)
            send_text(monitor, "apps")
            send_key(monitor, "ret")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: all(name in " ".join(rows[9:15]) for name in
                    ("Terminal","Files","Programs","About","Settings","IDE")),
                "the complete shell application inventory", 3.0)
            send_text(monitor, "menu")
            send_key(monitor, "ret")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Select an application" in rows[5],
                "return from Terminal to desktop", 3.0)

            # The kernel must select the pixel cell compositor before its
            # first draw while retaining the kernel cell shadow buffer read by this test.
            send_key(monitor, "a")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Pixel framebuffer renderer active" in rows[16] and
                             "VGA fallback retained" in rows[16],
                "active framebuffer GUI backend and retained text fallback", 3.0)
            send_key(monitor, "esc")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Select an application" in rows[5],
                "return from About to desktop", 3.0)

            # Exercise the actual Set-1 Ctrl+Esc path and menu renderer.
            send_key(monitor, "ctrl-esc")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "AsterOS Start" in rows[14] and "Run..." in rows[21],
                "the Start menu", 3.0,
            )

            # Select Run, submit an invalid command, then cancel without
            # disturbing the desktop or foreground application.
            for _ in range(6):
                send_key(monitor, "down", 80)
            send_key(monitor, "ret")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "Run AsterOS application" in rows[9],
                "the Run dialog", 3.0,
            )
            send_text(monitor, "bogus")
            send_key(monitor, "ret")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "Unknown app" in rows[14],
                "safe rejection of an unknown Run command", 3.0,
            )
            send_key(monitor, "esc")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "Select an application" in rows[5],
                "Run cancellation", 3.0,
            )

            # Launch Files through Run and verify Tab switches to Programs.
            send_key(monitor, "ctrl-esc")
            for _ in range(6):
                send_key(monitor, "down", 80)
            send_key(monitor, "ret")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "Run AsterOS application" in rows[9],
                "the second Run dialog", 3.0,
            )
            send_text(monitor, "files")
            send_key(monitor, "ret")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "Files" in rows[4],
                "launch of the Files application", 3.0,
            )
            send_key(monitor, "tab")
            wait_for_screen(
                monitor, screen_path, process,
                lambda rows: "Programs" in rows[4],
                "taskbar-style application switching with Tab", 3.0,
            )

            # Exercise the guest IDE rather than relying only on host-side GUI
            # event tests. The editor starts with the seeded HELLO.TL source.
            send_key(monitor, "ctrl-esc")
            for _ in range(3):
                send_key(monitor, "down", 80)
            send_key(monitor, "ret")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "TinyLang source editor" in rows[5],
                "launch of the TinyLang IDE", 3.0)
            send_key(monitor, "f5")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Syntax/labels OK" in rows[18],
                "guest-side TinyLang validation", 3.0)

            # Insert an invalid statement at the initial source cursor. F5
            # must report the line and highlight it instead of claiming a build.
            send_text(monitor, "bad")
            send_key(monitor, "f5")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Line 1: Unknown or malformed statement" in rows[18],
                "guest IDE source-line diagnostic", 3.0)

            # Save the edited source, make another edit, and prove that Open
            # refuses to discard it. Save again, then reopen the same file.
            send_key(monitor, "ctrl-s")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Saved in RAM" in rows[18],
                "IDE save to the RAM filesystem", 3.0)
            send_key(monitor, "x")
            send_key(monitor, "ctrl-o")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Unsaved edits" in rows[18],
                "IDE dirty-buffer protection", 3.0)
            send_key(monitor, "ctrl-s")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Saved in RAM" in rows[18],
                "saving before reopening", 3.0)
            send_key(monitor, "ctrl-o")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Open TinyLang file" in rows[9],
                "IDE open prompt", 3.0)
            send_key(monitor, "ret")
            wait_for_screen(monitor, screen_path, process,
                lambda rows: "Loaded from volatile RAM" in rows[18],
                "IDE file reload", 3.0)
            print("qemu IDE smoke: F5 diagnostics, RAM save/open, and dirty-buffer protection passed")

            print("qemu desktop smoke: shell help/catalog, Start, Run rejection/cancel, Files launch, and Tab switching passed")
        finally:
            if monitor is not None:
                monitor.connection.close()
            process.terminate()
            try:
                process.wait(timeout=2.0)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--qemu", default="qemu-system-i386")
    parser.add_argument("--iso", required=True)
    parser.add_argument("--kernel", required=True)
    parser.add_argument("--build-dir", default="build")
    parser.add_argument("--timeout", type=float, default=12.0)
    args = parser.parse_args()
    try:
        run(args)
    except Exception as error:
        print(f"qemu start-menu smoke: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
