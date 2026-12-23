# OS/mosis

**Correctness First. Clarity Always.**

OS/mosis is an independent operating-system project developing a coherent, inspectable computing environment under user authority. Established, appropriately licensed source is welcome when it fits the architecture.

## Native x86-64 modernization (v0.3.0 development)

The native target boots in long mode, initializes CPU tables and a physical memory allocator, parses an embedded read-only archive, and loads three ELF64 programs in separate address spaces. It supports single-CPU timer-driven scheduling, user-mode traps, seven 64-bit-register syscalls, bounded user-buffer validation, file descriptors and task teardown. Two normal tasks complete and a third intentionally attempts to read a supervisor page. The test requires reclaimed physical pages and an actual QEMU success exit.

This is a verified native **development kernel**, not a daily-driver OS. It has no interactive native shell, SMP, general heap, broad drivers, writable storage, networking, or full POSIX compatibility. The original i386 diagnostic shell and boot path remain available.

## Build and verify locally

On an x86-64 Linux host with GCC, GNU binutils, make, NASM, Python 3 and QEMU:

```sh
make native      # build/native/kernel.elf (ELF64), boot.elf (Multiboot wrapper)
make qemu64      # run native verification, capture build/native/boot.log
make check       # i386 C compilation and archive validation
make qemu        # original i386 boot regression
```

No GitHub Actions workflow is required or installed. See [development](docs/DEVELOPMENT.md), [native architecture](docs/NATIVE64.md), [verification](docs/NATIVE64_VERIFICATION.md), and the [roadmap](docs/ROADMAP.md).

`make` remains the original i386 build for compatibility. To use its interactive diagnostic shell:

```sh
make
./scripts/qemu.sh -kernel build/kernel.bin -serial stdio
```

## Philosophy and provenance

See the [manifesto](manifesto.md), [source map](STRUCTURE.md) and [contributor guidance](AGENTS.md). The native source incorporates two FreeBSD libkern routines at a pinned revision; their original copyright and BSD licenses are retained. See [third-party notices](THIRD_PARTY_NOTICES.md). The original project license remains [OS/mosis License 1.0](LICENSE).

The independent kernel and the future separate FreeBSD-derived OS remain distinct development directions.
