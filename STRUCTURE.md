# Source map

The repository contains the original i386 baseline and the native x86-64 development target. Historical duplicates have been removed; Git retains the pre-rehabilitation revision. No empty placeholder subsystem directories are created.

- `src/arch/i386/`: boot, CPU tables, traps, IRQs, timing, keyboard, serial, paging and syscall entry.
- `src/kernel/`: initialization, diagnostics, physical and heap allocation, kernel shell, VFS and demo loader.
- `include/osmosis/`: shared contracts and architecture-specific headers.
- `user/`: freestanding ELF32 demo and linker script.
- `initramfs/`: source files embedded in the kernel.
- `scripts/`: build and QEMU helpers, diagnostics and host-side checks.
- `build/linker.ld`: tracked kernel linker script; other build paths are generated.
- `docs/`: implementation reference, audit, roadmap and development setup.

Build flow: compile the user ELF; pack it and the text fixture in the initramfs; wrap the binary as an ELF object; assemble and compile kernel objects; link the kernel; boot and mount the archive; execute the demo in ring 3; return to the kernel shell or verification exit.

Plan II may add an architecture-specific x86-64 tree, auditable vendor imports and functional subsystem groupings when their build integration exists. Moves must update the build, tests and docs together; no layout change is obligatory merely for appearance.

Native target: `src/arch/x86_64/`, `src/native/`, `include/osmosis/native/`, `user/native/`, `vendor/freebsd/`, and `native.mk`. Build products are in `build/native/`. See [native architecture](docs/NATIVE64.md).
