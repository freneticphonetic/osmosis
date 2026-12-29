#!/usr/bin/env python3
"""Pack native executables and fixture using the existing archive format."""
import struct
import sys
from pathlib import Path
from mkinitramfs import write_entry

if len(sys.argv) < 3:
    raise SystemExit("usage: mknative_archive.py output executable ...")
with Path(sys.argv[1]).open("wb") as out:
    for filename in sys.argv[2:]:
        path = Path(filename)
        write_entry(out, f"bin/{path.stem}", path.read_bytes())
    # Exercise rollback after the first valid segment has already been mapped.
    # The second loadable segment's file size is deliberately made invalid.
    sample = next(Path(name) for name in sys.argv[2:] if Path(name).stem == "task1")
    bad = bytearray(sample.read_bytes())
    phoff = struct.unpack_from("<Q", bad, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", bad, 54)
    loads = [phoff+i*phsize for i in range(phnum)
             if struct.unpack_from("<I", bad, phoff+i*phsize)[0] == 1]
    if len(loads) < 2:
        raise SystemExit("task1 must have two load segments for rollback fixture")
    header = loads[1]
    memsz = struct.unpack_from("<Q", bad, header+40)[0]
    struct.pack_into("<Q", bad, header+32, memsz+1)
    write_entry(out, "test/bad-elf", bad)
    write_entry(out, "init/hello.txt", Path("initramfs/hello.txt").read_bytes())
    for page in sorted(Path("initramfs/man").glob("man*/*")):
        if page.is_file():
            write_entry(out, "usr/share/man/" + page.relative_to("initramfs/man").as_posix(), page.read_bytes())
    out.write(bytes(68))
