# OS/mosis

**Correctness First. Clarity Always.**

An independent operating-system project developing a coherent, inspectable computing environment under user authority. Established, appropriately licensed source is welcome when it fits the architecture.

[![Native and browser verification](https://github.com/freneticphonetic/osmosis/actions/workflows/pages.yml/badge.svg)](https://github.com/freneticphonetic/osmosis/actions/workflows/pages.yml)

## [Boot OS/mosis in your browser](https://freneticphonetic.github.io/osmosis/)

The browser edition runs the compiled x86-64 guest through WebAssembly emulation. It is not a simulated shell or a reimplementation of the operating system in JavaScript. No local installation is required. Commands are line-submitted by default; an opt-in direct-keystroke mode sends arrows, Escape and control keys to raw-mode applications.

Try this in one boot session:

```text
osmosis> cd /init
osmosis> pwd
/init
osmosis> cat hello.txt
hello from initramfs
exit PID 2 status 0
status 0
osmosis> head ./hello.txt
hello from initramfs
exit PID 3 status 0
status 0
```

Process IDs may vary. Run `selftest` to exercise process creation, descriptors, fault recovery and other kernel interfaces. The browser environment is ephemeral.

## Native interactive environment (v0.4.0 development)

The native x86-64 kernel boots into a ring-3 serial userspace shell. Independent ELF64 programs run in separate virtual address spaces rather than as kernel shell commands.

| Component | Current implementation |
| --- | --- |
| Architecture | x86-64 long mode; original i386 regression target retained |
| Memory | Physical page allocator, page-backed kernel heap, separate process address spaces |
| Processes | Timer scheduling, creation, wait, exit, child fault recovery |
| Kernel ABI | 33 syscall interfaces, bounded user-buffer validation, multiple descriptors |
| Filesystem | Immutable archive plus volatile writable /tmp, per-process descriptors, stat/rename/unlink |
| Working directories | Per-process cwd, inheritance, chdir/getcwd, shell cd and pwd |
| Userspace | 23 ELF64 executables, including utilities and regression programs |
| C runtime | Static libc with allocator, stdio, ctype, fork/exec/pipes/signals and POSIX-style headers |
| Verification | Automated QEMU guest regression and WebAssembly smoke test |

The POSIX-oriented runtime is a limited **source compatibility** layer, not POSIX conformance or Linux/BSD binary compatibility. See [supported interfaces and limitations](docs/POSIX_SUBSET.md).

## Run and verify locally

On an x86-64 Linux host with GCC, GNU binutils, make, NASM, Python 3 and QEMU:

```sh
make run64       # interactive native serial shell; type exit to shut down
make qemu64      # exercise shell and failure cases; capture build/native/boot.log
make native      # build/native/kernel.elf (ELF64), boot.elf (Multiboot wrapper)
make check       # i386 C compilation and archive validation
make qemu        # original i386 boot regression
```

At the native prompt:

```text
help
ls
cd /init
pwd
cat hello.txt
head ./hello.txt
cd /
run /bin/echo an independent program
posixprobe alpha beta
selftest
exit
```

Local builds do not require GitHub Actions. The original i386 build remains the default `make` target:

```sh
make
./scripts/qemu.sh -kernel build/kernel.bin -serial stdio
```

## Development and verification

The browser deployment workflow builds the native guest, runs the QEMU regression suite, builds the pinned WebAssembly emulator, runs a browser-engine smoke test under Node, and publishes the verified distribution to GitHub Pages.

Human-directed exploratory testing complements automated regression checks. A passing emulated guest test is not a claim of physical hardware compatibility.

- [Development guide](docs/DEVELOPMENT.md)
- [Native architecture](docs/NATIVE64.md)
- [Interactive verification](docs/INTERACTIVE_VERIFICATION.md)
- [POSIX runtime](docs/POSIX_SUBSET.md)
- [Browser edition](web/README.md)
- [Roadmap](docs/ROADMAP.md)

## Scope and direction

OS/mosis is a verified interactive development OS, not an installable or daily-driver release. The native console is serial; storage is an immutable archive plus an ephemeral writable /tmp. Persistent storage, physical-hardware boot validation, broad drivers, networking, a graphical environment, SMP and full POSIX compatibility are not established.

A prospective next direction is bootable installation media for a deliberately selected hardware configuration, followed by persistent storage and independent disk boot. These are development objectives, not release commitments.

## Philosophy and provenance

See the [manifesto](manifesto.md), [source map](STRUCTURE.md) and [contributor guidance](AGENTS.md). The native source incorporates four pinned FreeBSD libkern source files (one originates in OpenBSD); their original copyright and license notices are retained. See [third-party notices](THIRD_PARTY_NOTICES.md). The original project license remains [OS/mosis License 1.0](LICENSE).

The independent kernel and future separate FreeBSD-derived OS remain distinct development directions.
