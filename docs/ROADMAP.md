# Development roadmap

## Plan I — Repository rehabilitation (proposed v0.2.0)

Preserve the original commit and tag, remove redundant historical copies, rewrite governing documents, audit the active implementation, add reproducible host checks and document the full build/boot verification path. Keep the existing kernel unchanged unless a necessary narrowly scoped build fix is identified. See `SUBSYSTEM_AUDIT.md` and `VERIFICATION.md`.

## Plan II — Substantial modernization (proposed v0.3.0)

A coherent release, not a mandated sequence of tiny patches:

1. Select actual upstream source at pinned revisions. Evaluate FreeBSD `sys/libkern`, `sys/sys/queue.h`, ELF definitions and other compatible sources; consider Limine boot infrastructure. Audit dependencies and license notices; record accepted and rejected candidates. No import is obligatory if integration cost exceeds benefit.
2. Establish native x86-64 startup, memory maps, long-mode paging, exceptions, interrupt/timer support, ELF64 and native syscall ABI. Keep the old path until the replacement passes equivalent tests.
3. Improve physical/virtual allocation and heap integrity; enforce ownership, page permissions and complete teardown.
4. Implement actual process representation, isolated address spaces, scheduling, syscall validation and exit/reaping. Verify at least two independent programs, including negative access tests.
5. Add descriptor-backed VFS operations, native userspace shell and separate utilities loaded from files. Investigate writable persistence; include it only if functional and verified, otherwise report it as deferred.
6. Validate native 64-bit boot, resource cleanup, negative syscall/executable cases, imported functionality, clean build and bootable image. Record exact provenance and limitations.

Full FreeBSD binary compatibility, broad device support, GUI, SMP, full POSIX, advanced storage and Workshop integration are not release promises. They remain open engineering decisions.

## Plan II progress and remaining work

Implemented and boot-tested: native startup, page ownership, per-process virtual address spaces, static ELF64 loader, timer preemption, three task fixtures, user-buffer validation, read-only archive descriptors, fault probe and full task reclamation. Two pinned FreeBSD libkern imports are integrated. See [historical native verification](NATIVE64_VERIFICATION.md).

## v0.4.0 — Interactive environment

Implemented and verified: page-backed heap, spawn/wait, general ordinary user-fault recovery, serial ring-3 shell, separately linked utilities, multiple descriptors and archive name enumeration. See [interactive verification](INTERACTIVE_VERIFICATION.md). The next recommended coherent milestone is a hierarchical VFS and persistent storage, terminal/descriptor improvements, a general userspace runtime and stronger kernel protections. The native architecture is interactive but remains a development OS, not a daily driver.

## Separate FreeBSD-derived OS

A separate project using FreeBSD's production kernel and base system is complementary. It does not change this repository into a FreeBSD fork or require the two projects to share a Git tree. Its design and source integration are out of scope for Plan I and II.
