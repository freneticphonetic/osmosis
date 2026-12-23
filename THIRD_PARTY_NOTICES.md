# Third-party source inventory

Original project material remains under OS/mosis License 1.0. The native x86-64 environment incorporates these four **unmodified** upstream files from FreeBSD `stable/15`, pinned commit [cd903f17443d4aca206ba6fee6ab61c6a0ce7633](https://github.com/freebsd/freebsd-src/commit/cd903f17443d4aca206ba6fee6ab61c6a0ce7633):

- `sys/libkern/memcmp.c` → `vendor/freebsd/libkern/memcmp.c`, BSD-3-Clause, Regents of the University of California. Used for ELF identification and archive paths.
- `sys/libkern/strnlen.c` → `vendor/freebsd/libkern/strnlen.c`, BSD-2-Clause, David Schultz. Used for bounded archive and filename parsing.
- `sys/libkern/strcmp.c` → `vendor/freebsd/libkern/strcmp.c`, BSD-3-Clause, Regents of the University of California. Used in native userspace command handling.
- `sys/libkern/strlcpy.c` → `vendor/freebsd/libkern/strlcpy.c`, ISC license, Todd C. Miller; OpenBSD origin as recorded in the upstream source. Used for bounded child argument and command path copies in the kernel and userspace.

Complete applicable license notices are contained in each source file and must accompany redistribution as required. Original local headers under `vendor/freebsd/include/sys/` provide only needed declarations, `size_t` and include guards. No FreeBSD kernel-wide headers, runtime or build system required. The native kernel statically links the sources and the userspace programs link the two string routines. Shell-driven guest integration tests exercise the imported functionality.

FreeBSD queue macros and ELF header imports remain deferred; the current array scheduler and narrow structs avoid larger dependencies. Limine was deferred in favor of the existing Multiboot QEMU contract. The new page-backed heap is an original implementation suited to the existing contiguous-page allocator; wholesale FreeBSD allocator adoption was not selected without its supporting VM and synchronization infrastructure. This is selective upstream incorporation, not a FreeBSD kernel fork.

GCC, binutils, NASM, Python and QEMU are external development tools, not bundled into the repository.
