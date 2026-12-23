# Active implementation audit

Historical pre-modernization audit. See [native architecture](NATIVE64.md) for the newly implemented path.

Scope: source inspection of baseline `8d0e5f97ddf072060e1003f4e98793c38bbcd91c`, not a runtime or security certification. The rehabilitation leaves the active kernel source intact. Dispositions describe prioritized future work, not blanket instructions to discard existing code.

## Retain

- **Diagnostics** (`src/kernel/kprintf.c`, `panic.c`, `src/arch/i386/serial.c`): early serial diagnostics and panic visibility are valuable. Keep functionality; port the hardware backends and strengthen formatting and exception context as needed.
- **Build baseline** (`Makefile`, `build/linker.ld`, `scripts/qemu.sh`): retain the runnable i386 target and source layout until a verified successor exists. Expand the checks rather than removing the existing boot test.
- **Demo and fixtures** (`user/hello_user.c`, `initramfs/hello.txt`): retain as regression fixtures. Success here is not evidence of a general userland.
- **Archive builder** (`scripts/mkinitramfs.py`): retain the deterministic two-entry fixture generator while evaluating a standard archive format.

## Revise

- **Physical memory** (`src/kernel/pmm.c`): bitmap covers up to 4 GiB, with linear allocation scans. Reservation and allocation share the same bit representation; free does not distinguish a reserved frame from an allocated frame. Preserve memory-map handling concepts; introduce ownership, alignment validation, wider physical addresses, explicit reservations, and tests for sparse/overlapping ranges.
- **Heap** (`src/kernel/kmalloc.c`): useful mapped-page growth and free list, capped at 2 MiB. No double-free detection or coalescing. Require allocator invariants, fragmentation and failure tests, and evaluate established allocation primitives.
- **Initramfs and VFS** (`src/kernel/vfs.c`): bounds checks and read-only lookup/read work at the source level; fixed 32-node flat path array, no directory semantics, mount abstraction, descriptor management or writable storage. Preserve bounded parsing tests; revise interfaces and evaluate reusable archive and filesystem code.
- **Kernel initialization and console** (`src/kernel/kernel.c`, `tty.c`, `shell.c`): preserve early bring-up and the diagnostic shell as debugging tools, port VGA assumptions and make the normal interactive shell an actual userspace program.
- **Keyboard and timing** (`src/arch/i386/keyboard.c`, `pit.c`): retain PS/2 and PIT as baseline hardware paths if useful; abstract input and clocks for newer hardware, rather than representing these as complete modern drivers.

## Replace or substantially redesign

- **Boot and CPU machinery** (`src/arch/i386/boot/`, `src/kernel/boot.c`, GDT/IDT, ISR, IRQ, TSS and syscall assembly): 32-bit Multiboot/protected mode, legacy interrupt architecture and i386 calling conventions. Establish native x86-64 entry, long-mode CPU state, memory-map handoff and interrupt handling. Evaluate established boot protocols before writing another bootloader.
- **Virtual memory** (`src/arch/i386/paging.c`): one shared 32-bit directory, low identity window capped at 64 MiB in normal use, 4 KiB pages. Retain mapping/permission contracts where useful; replace architecture-specific tables and add independent address spaces, systematic permission enforcement, frame ownership and teardown.
- **ELF loader and execution** (`src/kernel/userland.c`): fixed ELF32 load/stack region, synchronous execution in a shared address space; partial mapping failure can leave earlier allocations. Replace with ELF64 validation, transactional load/unload, per-process state, guarded stack and failure recovery.
- **Syscalls** (`src/arch/i386/syscall.c`, shared syscall numbers and demo wrappers): three-call `int 0x80` interface; stdout only, fixed PID, synchronous exit. Redesign around process state, descriptor tables, validated user copies and a native ABI. Preserve negative tests for bad pointers and unsupported calls.
- **Scheduling/processes**: not implemented as a general subsystem. Introduce independently scheduled tasks, lifecycle, reaping and address spaces. No existing general process abstraction to port.
- **Device/storage/network infrastructure**: no production driver framework, block device subsystem, persistent filesystem or network stack. Evaluate mature components and interfaces at pinned revisions once kernel contracts are established. Avoid importing a driver whose bus, DMA, interrupt and synchronization dependencies do not exist.

## Remove from the active tree

- The duplicate historical `legacy/osmosis_repo` source and documents. They remain available in Git history at the preserved baseline; no history rewrite.
- The tracked generated boot GIF; regenerate as a local build artifact. The rendering script remains.
- Historical requirements for hand-authored-only implementations and artificially restricted increments. Replace with provenance, technical fit and evidence-based acceptance criteria.

## Plan II investigation gates

For each candidate, inventory its actual files, transitive dependencies, licenses, architecture and assumptions. Compare direct import, narrow adaptation, independent functional implementation and rejection. Select the least costly maintainable option that passes real target tests. No candidate is approved merely by appearing on this list.

Start with suitable FreeBSD freestanding utility code and headers, a mature boot protocol, ELF definitions and portable data structures; do not attempt wholesale FreeBSD VM or driver imports without compatible internal contracts. The separately planned FreeBSD-derived OS can inherit the mature base system instead.

See [roadmap](ROADMAP.md), [current paging](PAGING.md), [current syscall ABI](SYSCALLS.md) and [verification](VERIFICATION.md).
