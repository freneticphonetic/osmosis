#!/usr/bin/env python3
"""Audit a pinned upstream historical vi before attempting a guest build.

This script intentionally fails when the port is not ready. A host-linux
executable cannot be substituted for a guest OS/mosis ELF64 program.
"""
from pathlib import Path
import re
import subprocess
import sys

src = Path("vendor/heirloom-ex-vi")
required = ["LICENSE", "ex.c", "ex.h", "ex_tty.c", "ex_vmain.c", "ex_unix.c", "Makefile.in"]
for name in required:
    if not (src / name).is_file():
        raise SystemExit(f"missing pinned historical vi source: {name}")
pin = "3f1e9786d249d18012600ae21175eb3521579402"
rev = subprocess.check_output(["git", "-C", str(src), "rev-parse", "HEAD"], text=True).strip()
if rev != pin:
    raise SystemExit(f"historical vi revision mismatch: {rev} != {pin}")
required_interfaces = {
    "POSIX termios terminal driver": (src / "ex_tty.c", r"tcsetattr|ioctl"),
    "process creation for shell escapes": (src / "ex_unix.c", r"fork\s*\("),
    "process pipes for filters": (src / "ex_unix.c", r"pipe\s*\("),
    "Unix signals": (src / "ex.c", r"signal\s*\("),
    "dynamic heap": (src / "malloc.c", r"sbrk\s*\("),
    "real visual-mode command dispatcher": (src / "ex_vmain.c", r"vmain\s*\("),
}
for title, (path, expression) in required_interfaces.items():
    if not re.search(expression, path.read_text()):
        raise SystemExit(f"missing expected upstream interface: {title}")
print("HISTORICAL VI SOURCE AUDIT PASS: exact pinned upstream revision and source interfaces")
print("Guest port is NOT COMPLETE: no guest libc, termios, process and filesystem support sufficient to link/run Heirloom ex/vi.")
