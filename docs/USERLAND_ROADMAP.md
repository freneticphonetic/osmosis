# Userland roadmap

## Current

Native x86-64 boots directly into a ring-3 serial shell. Launch and wait for separate static ELF64 programs from the archive. The page-backed kernel heap, timer scheduling, distinct address spaces, per-task descriptors, and ordinary child fault recovery are exercised by repeated shell-driven integration tests. See [native architecture](NATIVE64.md). The original synchronous i386 demo remains documented in [SYSCALLS.md](SYSCALLS.md).

## Next coherent milestone

- Broaden VFS to hierarchical directories and explicit mount/device interfaces; establish a block-device abstraction and persistent writable storage using appropriately licensed mature components where viable.
- Separate a real terminal/input service from the serial debug console and support stdin/stdout descriptor inheritance, pipes and arguments beyond one raw string.
- Add a more general userspace runtime, process environment, init and shutdown lifecycle.
- Improve native kernel memory protection and driver infrastructure; qualify hardware/UEFI boot.
- Build tests for persistence across reboots, malformed storage input, hardware failure and userland recovery.

Networking, broad hardware support, full POSIX compatibility and a graphical environment remain future engineering decisions, not current release claims.
