# OS/mosis

**Correctness First. Clarity Always.**

OS/mosis is an independent operating-system project developing a coherent, inspectable computing environment under user authority. Established, appropriately licensed source is welcome when it fits the architecture.

## Native interactive environment (v0.4.0 development)

The native x86-64 kernel boots directly into a ring-3 serial userspace shell. It loads separate ELF64 executables from a read-only archive and supports timer scheduling, distinct virtual address spaces, process creation/wait/exit, child fault recovery, a page-backed kernel heap, multiple file descriptors, and bounded user-buffer validation. The shell launches independent utilities rather than implementing them in the kernel.

This is a verified **interactive development OS**, not a daily-driver release. Its current console is serial, its filesystem is an embedded read-only archive, and it has no persistent storage, networking, broad drivers, graphical environment, SMP, or full POSIX compatibility. The original i386 regression path remains available.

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
cat /init/hello.txt
echo hello OS/mosis
run /bin/echo an independent program
selftest
exit
```

Local builds do not require GitHub Actions. The experimental [browser build](web/README.md) uses GitHub Pages. See [development](docs/DEVELOPMENT.md), [native architecture](docs/NATIVE64.md), [interactive verification](docs/INTERACTIVE_VERIFICATION.md), and the [roadmap](docs/ROADMAP.md).

`make` remains the original i386 build for compatibility. To use its interactive diagnostic shell:

```sh
make
./scripts/qemu.sh -kernel build/kernel.bin -serial stdio
```

## Philosophy and provenance

See the [manifesto](manifesto.md), [source map](STRUCTURE.md) and [contributor guidance](AGENTS.md). The native source incorporates four pinned FreeBSD libkern source files (one originates in OpenBSD); their original copyright and license notices are retained. See [third-party notices](THIRD_PARTY_NOTICES.md). The original project license remains [OS/mosis License 1.0](LICENSE).

The independent kernel and future separate FreeBSD-derived OS remain distinct development directions.
