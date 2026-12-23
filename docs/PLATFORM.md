# Platform direction

## Now

Native x86-64 is the primary development architecture, with a tested Multiboot QEMU handoff, long-mode paging, CPU tables, ELF64 tasks and a native syscall ABI, page-backed kernel heap and interactive serial userspace. See [native architecture](NATIVE64.md). The original i386 kernel remains a verified regression baseline and retains its interactive diagnostic shell: [paging](PAGING.md), [syscalls](SYSCALLS.md).

## Next

Expand the interactive native kernel toward persistent use: block devices, hierarchical VFS, writable storage, terminal/input, driver interfaces and kernel memory protection. Evaluate established UEFI boot infrastructure and hardware boot only when the interfaces and tests warrant it. Limine stays a candidate; native QEMU boot currently needs neither its code nor dependencies. Respect pointer widths, overflow checks, ownership, page permissions and resource lifetimes.

## Distinct project

The separate FreeBSD-derived operating environment is a complementary future project. This repository remains an independent kernel, incorporating selected upstream components under their original licenses. Neither project is subordinate to the other.
