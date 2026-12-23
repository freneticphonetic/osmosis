#!/usr/bin/env python3
"""Local QEMU serial log and explicit pass/exit validation."""
import argparse
import shlex
import subprocess
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--qemu", required=True)
p.add_argument("--kernel", required=True)
p.add_argument("--log", required=True)
p.add_argument("--marker", required=True)
p.add_argument("--timeout", type=int, default=30)
a = p.parse_args()
cmd = shlex.split(a.qemu) + ["-kernel", a.kernel, "-m", "128M", "-display",
    "none", "-serial", "stdio", "-monitor", "none", "-no-reboot",
    "-device", "isa-debug-exit,iobase=0xf4,iosize=0x04"]
try:
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       timeout=a.timeout)
    data, status = r.stdout, r.returncode
except subprocess.TimeoutExpired as e:
    data, status = e.stdout or b"", 124
Path(a.log).parent.mkdir(parents=True, exist_ok=True)
Path(a.log).write_bytes(data)
print(data.decode(errors="replace"))
print(f"Emulator exit: {status}; serial log: {a.log}")
if status != 33 or a.marker.encode() not in data:
    raise SystemExit(1)
