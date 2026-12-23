# Development and verification

The currently supported build is a freestanding i386 kernel using an x86 Linux host or compatible cross-toolchain. Install these tools yourself on Debian/Ubuntu: `sudo apt-get install build-essential binutils gcc-multilib nasm python3 qemu-system-x86 python3-pil` (Pillow is only needed for boot GIF rendering). On other systems use equivalent packages. No project command implicitly installs packages. QEMU can run the boot test without hardware acceleration.

```sh
make check-tools  # full build and emulator dependency check
make check        # compile all C objects; link ELF32 demo; verify initramfs
make              # assemble and link complete kernel
make qemu         # instrumented rebuild, boot, exit code 33 required
```

`make check` uses a temporary directory, never modifies build outputs, and fails on an unexpected ELF or initramfs structure. It is intentionally independent of NASM and QEMU; it cannot certify the kernel boots. `make qemu` uses a 15-second timeout by default (`QEMU_TIMEOUT` is adjustable). Set `QEMU_BIN=qemu-system-x86_64` for an alternate emulator. A missing tool is not a passing test.

For interactive use, run `make` then `./scripts/qemu.sh -kernel build/kernel.bin -serial stdio`. The shell is a kernel diagnostic shell; serial output mirrors diagnostics, while keyboard input is PS/2. A graphical QEMU window is normally needed for interactive keyboard input.

CI runs the same host checks, full build and boot verification, followed by a generated preview artifact. Retain the boot log even on failure. For cross compilation use `make CROSS=i686-elf-` or explicit `CC`, `LD`, `OBJCOPY`, `NASM`, `PYTHON` overrides. Any changes to these build rules must be verified against the actual target, not inferred from source alone.
