# OS/mosis

**Correctness First. Clarity Always.**

OS/mosis is an independent operating-system project developing a coherent, inspectable computing environment under user authority. It combines original engineering with pragmatic reuse of established, appropriately licensed software. No implementation is sacred merely because it came first; no useful component is excluded merely because someone else wrote it.

## Current implementation

The repository currently contains the original freestanding i386 kernel, with Multiboot startup, protected-mode exception and interrupt handling, PIT timing, PS/2 input, serial/VGA diagnostics, physical frame allocation, paging, a small kernel heap, a read-only embedded initramfs, an ELF32 loader, and one synchronous ring-3 demo using `write`, `exit`, and `getpid`. The normal boot ends at a diagnostic **kernel** shell, not a userspace shell.

The repository-rehabilitation update changes the project direction, documentation and verification infrastructure, not these kernel capabilities. There is no general scheduler, isolated process address spaces, persistent writable storage, networking, native x86-64 implementation, or incorporated FreeBSD code yet. See [the audit](docs/SUBSYSTEM_AUDIT.md) and [verification record](docs/VERIFICATION.md) for the evidence and limitations.

## Direction

- Native x86-64 is the primary next architecture; i386 remains the existing verification baseline until the replacement earns its place.
- Established boot infrastructure, kernel utilities and suitable open-source components may be adopted directly, adapted or studied for functional reimplementation. FreeBSD is a principal candidate and architectural reference, not a claim of current derived lineage.
- Develop capabilities as coherent, verified engineering updates, with no artificial limit on the size of an implementation.
- A separate FreeBSD-derived operating system is a complementary future project, not part of this repository's current milestones.

Read the [manifesto](manifesto.md), [roadmap](docs/ROADMAP.md), [platform direction](docs/PLATFORM.md), [source map](STRUCTURE.md) and [contributor guidance](AGENTS.md).

## Build and verify

On a Linux x86-64 host with GCC, GNU binutils, make, NASM, Python 3 and QEMU (see [development setup](docs/DEVELOPMENT.md)):

```sh
make check-tools
make check
make
make qemu
```

`make check` runs host-side checks without NASM or QEMU. `make` builds the i386 kernel at `build/kernel.bin`. `make qemu` independently rebuilds the instrumented guest and requires the expected QEMU success exit code. These are distinct verification levels.

For the interactive kernel shell:

```sh
make
./scripts/qemu.sh -kernel build/kernel.bin -serial stdio
```

Use `make CROSS=i686-elf-` for an appropriate cross-toolchain. The [CI workflow](.github/workflows/boot-gif.yml) builds, verifies and captures the boot log. No setup script installs software implicitly.

## License and provenance

Original project work is governed by [OS/mosis License 1.0](LICENSE). Any integrated third-party material retains its applicable notices and license terms; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The repository's earlier implementation is available through Git history instead of a duplicated working-tree snapshot.
