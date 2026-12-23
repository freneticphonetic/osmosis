#!/usr/bin/env python3
"""Compile the current freestanding C baseline and inspect real build artifacts."""
import argparse
import shlex
import struct
import subprocess
import tempfile
from pathlib import Path


def require(condition, message):
    if not condition:
        raise SystemExit(message)


def run(*args):
    subprocess.run(args, check=True)


def elf32(path, kind):
    data = path.read_bytes()
    require(len(data) >= 52 and data[:7] == b"\x7fELF\x01\x01\x01",
            f"{path.name}: expected little-endian ELF32")
    actual, machine, version, entry = struct.unpack_from("<HHII", data, 16)
    require((actual, machine, version) == (kind, 3, 1),
            f"{path.name}: unexpected ELF type, machine or version")
    if kind == 2:
        require(entry != 0, f"{path.name}: missing entry point")
    return data


def check_archive(archive, entries):
    data = archive.read_bytes()
    offset = 0
    for name, payload in entries:
        require(offset + 68 <= len(data), "truncated initramfs header")
        field, size = struct.unpack_from("<64sI", data, offset)
        require(field == name.encode().ljust(64, b"\0"),
                f"unexpected initramfs entry: {field!r}")
        offset += 68
        require(size == len(payload) and data[offset:offset+size] == payload,
                f"{name}: incorrect initramfs payload")
        offset += size
        pad = (-size) % 4
        require(data[offset:offset+pad] == b"\0" * pad, "invalid padding")
        offset += pad
    require(data[offset:] == b"\0" * 68, "invalid initramfs terminator")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ("cc", "cflags", "user-ldflags", "objcopy", "python"):
        parser.add_argument("--" + option, required=True)
    args = parser.parse_args()
    cc = shlex.split(args.cc)
    flags = shlex.split(args.cflags)
    with tempfile.TemporaryDirectory(prefix="osmosis-check-") as tmp:
        temp = Path(tmp)
        sources = sorted(list(Path("src/kernel").rglob("*.c")) + list(Path("src/arch/i386").rglob("*.c")))
        require(bool(sources), "no kernel C sources found")
        for i, source in enumerate(sources):
            obj = temp / f"source-{i}.o"
            run(*cc, *flags, "-c", str(source), "-o", str(obj))
            elf32(obj, 1)
        print(f"PASS: {len(sources)} kernel C translation units compiled as ELF32", flush=True)
        demo = temp / "hello_user.elf"
        run(*cc, *flags, *shlex.split(args.user_ldflags), "-o", str(demo),
            "user/hello_user.c")
        payload = elf32(demo, 2)
        print("PASS: userspace demo linked as executable ELF32", flush=True)
        archive = temp / "initramfs.bin"
        run(*shlex.split(args.python), "scripts/mkinitramfs.py", str(archive),
            str(demo), "initramfs/hello.txt")
        check_archive(archive, [("bin/hello_user", payload),
                                ("init/hello.txt", Path("initramfs/hello.txt").read_bytes())])
        print("PASS: initramfs entry names, contents, alignment and terminator", flush=True)
        obj = temp / "initramfs.o"
        run(*shlex.split(args.objcopy), "-I", "binary", "-O", "elf32-i386",
            "-B", "i386", "--rename-section",
            ".data=.initramfs,alloc,load,readonly,data,contents", str(archive), str(obj))
        run(*shlex.split(args.objcopy), "--add-section", ".note.GNU-stack=/dev/null",
            "--set-section-flags", ".note.GNU-stack=readonly", str(obj))
        elf32(obj, 1)
        print("PASS: initramfs converted into ELF32 linkable object", flush=True)


if __name__ == "__main__":
    main()
