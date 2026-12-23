# Userland roadmap

## Current

The native self-test executes three statically linked ELF64 programs from an embedded read-only archive in separate page tables. The two successful tasks have private data, independent descriptors, timer preemption and explicit yield. The third task probes supervisor-page protection. All tasks are reaped; the kernel then exits the emulator. The original i386 synchronous demo is documented in [SYSCALLS.md](SYSCALLS.md).

The native API is not yet a shell or general process runtime. See [native architecture](NATIVE64.md).

## Next

- General process launch, wait and fault recovery, with a documented executable and stack ABI.
- Actual userspace shell with input and independently loaded utilities.
- General descriptor tables and filesystem operations, including errors, permissions and lifetime.
- A freestanding userspace support library and established source reuse where appropriate.
- Reproducible boot-to-shell and multi-process failure tests.

Writable persistent storage, networking, advanced drivers, POSIX compatibility and a graphical environment are future engineering decisions, not current release claims.
