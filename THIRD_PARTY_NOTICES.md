# Third-party source inventory

Original project material remains under OS/mosis License 1.0. The native x86-64 kernel additionally incorporates these two **unmodified** upstream files from FreeBSD `stable/15`, pinned commit [cd903f17443d4aca206ba6fee6ab61c6a0ce7633](https://github.com/freebsd/freebsd-src/commit/cd903f17443d4aca206ba6fee6ab61c6a0ce7633):

- `sys/libkern/memcmp.c` → `vendor/freebsd/libkern/memcmp.c`, BSD-3-Clause, Regents of the University of California. Used for ELF identification and archive paths.
- `sys/libkern/strnlen.c` → `vendor/freebsd/libkern/strnlen.c`, BSD-2-Clause, David Schultz. Used for bounded archive and filename parsing.

The complete applicable license notices are contained in each source file and must accompany redistribution as required. The only dependency adaptations are two original local headers under `vendor/freebsd/include/sys/` supplying the needed declarations and include guard. No FreeBSD kernel-wide headers, runtime or build system are required. The native kernel statically links both implementations; real guest ELF and archive tests execute them.

FreeBSD queue macros and ELF header imports are deferred; the current narrow structures and array scheduler avoid larger dependencies. Limine was deferred in favor of the existing QEMU Multiboot contract and GNU toolchain, which was sufficient to establish long mode. This is selective upstream incorporation, not a FreeBSD kernel fork.

GCC, binutils, NASM, Python and QEMU are external development tools, not bundled into the repository.
