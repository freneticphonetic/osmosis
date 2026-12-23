# Platform direction

## Now

The freestanding i386 kernel is the existing regression baseline: Multiboot, 32-bit protected mode, PIC/PIT, 4 KiB paging, ELF32 and synchronous ring-3 execution. Its current interfaces are documented in `PAGING.md` and `SYSCALLS.md`. The project's rehabilitation does not alter the kernel ABI or boot chain.

## Next

Native x86-64 is the primary modernization target. Evaluate an established bootloader (Limine is a candidate), a UEFI disk image, explicit firmware memory-map ownership, a documented address-space layout, exception and interrupt handling, ELF64 and native userspace/syscall conventions. Keep the old path until the replacement passes equivalent boot and user-mode tests; long-term i386 support is not a requirement.

Architecture-specific details should remain behind interfaces where useful. Respect pointer widths, overflow checks, page permissions and resource lifetimes. Adopt standards and upstream components when they reduce implementation and maintenance cost. Keep portability proportional to actual goals; do not introduce disconnected future-platform scaffolding.

## Distinct project

A separate FreeBSD-derived operating environment using a mature FreeBSD base is a complementary future effort. This repository remains the independently developed OS/mosis kernel, with permission to integrate directly or adapt suitable upstream code. Neither repository is subordinate to the other. No FreeBSD source has been incorporated in this baseline.
