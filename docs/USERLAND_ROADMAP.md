# Userland development

## Implemented baseline

One ELF32 demo in the current page directory, a dedicated ring-0 return stack and three `int 0x80` calls: `write`, `exit`, `getpid`. There is no real process table, scheduler, descriptor table, libc or persistent filesystem. `SYSCALLS.md` records the exact existing ABI.

## Next operating environment

Design the native x86-64 ABI, loader, address-space ownership, scheduler and teardown together. Investigate POSIX-shaped interfaces and FreeBSD conventions without implying binary compatibility. Adopt established source when dependencies and licensing fit. A coherent initial userspace should support:

- Independent programs with isolated memory and per-process kernel stacks.
- Process creation, scheduling, termination and reaping; document spawn or fork/exec choice.
- Descriptor-backed standard streams, file open/read/write/close where supported, executable lookup and robust failure codes.
- A real userspace shell and separately linked utilities. Redirection, pipes and signals should follow actual tested requirements, not compile-only placeholders.
- A reproducible boot-to-shell path with fixtures, negative tests and resource accounting.

Persistent storage, terminal job control and a richer shell such as zsh are future capabilities, not compulsory for the initial modernization release. The previous 32-bit demo remains a regression comparison until the replacement is verified.
