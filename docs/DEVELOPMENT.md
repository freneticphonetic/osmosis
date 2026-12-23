# Local development and verification

Use GCC, binutils, make, NASM, Python 3 and QEMU on an x86-64 Linux host. Debian/Ubuntu example: `sudo apt-get install build-essential binutils gcc-multilib nasm python3 qemu-system-x86`. Pillow is optional for the historical GIF renderer. Project commands do not install packages automatically. QEMU runs without hardware acceleration.

```sh
make native      # build native ELF64 kernel, ELF64 programs and archive
make run64       # actual interactive serial shell; type exit to stop
make qemu64      # drive shell tests, capture serial log, require exit code 33
make check       # host-only i386 artifact checks
make check-tools # legacy full-build tool check
make qemu        # complete i386 boot regression
```

Use `CC64`, `LD64`, `OBJCOPY64`, and `QEMU64` to choose native tools. The i386 build accepts `CROSS=i686-elf-` and the original overrides. Use `QEMU_BIN=qemu-system-x86_64` for the i386 launcher if needed. `make native-clean` resets only native output; `make clean` resets legacy output.

The local native runner `scripts/verify_shell.py` drives commands through the real serial console and captures output at `build/native/boot.log`, checks command output, fault addresses, resource counts, terminal marker and real QEMU exit status, and fails on timeout. The i386 runner prints to the terminal; use `set -o pipefail; make qemu 2>&1 | tee /tmp/osmosis-i386.log` in Bash to retain the transcript while preserving status. Do not use QEMU's `-no-shutdown` with the debug-exit test: QEMU 10 honors that option by not exiting after the guest requests shutdown.

The automated GitHub workflow has been removed by project-owner direction; explicit local verification replaces it. Retain evidence in the verification record when making release claims. No CI result is inferred from compilation alone.
