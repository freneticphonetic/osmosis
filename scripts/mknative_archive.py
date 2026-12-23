#!/usr/bin/env python3
"""Pack the native programs and fixture using the existing archive format."""
import sys
from pathlib import Path

from mkinitramfs import write_entry

if len(sys.argv) != 5:
    raise SystemExit("usage: mknative_archive.py output task1 task2 task3")
with Path(sys.argv[1]).open("wb") as out:
    for i, path in enumerate(sys.argv[2:], 1):
        write_entry(out, f"bin/task{i}", Path(path).read_bytes())
    write_entry(out, "init/hello.txt", Path("initramfs/hello.txt").read_bytes())
    out.write(bytes(68))
