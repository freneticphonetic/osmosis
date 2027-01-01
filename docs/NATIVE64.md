# Native x86-64 interactive development OS

The native implementation lives in `src/arch/x86_64/` and `src/native/`; separately compiled ELF64 user programs live in `user/native/`. Its ABI is independent of the i386 demo.

## Boot and CPU

Multiboot 1 starts in protected mode. The GNU assembler trampoline checks long mode and NX, builds four-level paging, enables PAE, EFER.LME/NXE and CR0.PG/WP, loads a 64-bit GDT and calls native C. The native kernel is ELF64; the ELF32 low-address container satisfies QEMU's Multiboot loader without changing the machine code. Single CPU, 64-bit TSS supervisor stack, IDT, DPL3 interrupt gate, PIT/PIC timer at about 100 Hz. Only timer IRQ enabled. Serial UART input is polled by the shell through a nonblocking syscall; a lone yielding task sleeps until the next timer tick rather than continuously spinning. No FPU/SIMD context, SMP, APIC, EFI or hardware boot qualification.

## Memory and heap

Multiboot memory map, usable frames below 1 GiB, reserved/free/allocated physical page state, checked free, zero on allocation and release. The native heap allocates contiguous physical page arenas, aligns payloads to 16 bytes, splits free blocks, coalesces neighboring free blocks, and releases entirely empty arenas. Allocation sizes are bounded to 1 MiB; fragmentation or lack of contiguous physical memory may cause allocation failure. Used for live task records and their descriptor tables. Single-core kernel, normally with interrupts masked; not SMP-safe. Invalid kernel frees fail integrity checks.

Distinct task page tables map a 2 MiB user window (0x40000000–0x40200000); user segments use 4 KiB pages, loadable W^X and NX stack with guard page. The supervisor identity map remains writable/executable in 2 MiB pages; kernel W^X remains open. Native programs are static ELF64 with validated headers, offsets, segment bounds and entry. Failed loads roll back page allocation, including failures after mapping a first segment. Each static image receives a page-backed program break used by guest sbrk and libc allocation; fork makes eager copies of mapped pages, not copy-on-write mappings. No ASLR, dynamic linking or relocations.

## Lifecycle

The loader runs `/bin/shell` as PID 1. Spawn loads a separate static ELF64 executable from the archive with an optional NUL-terminated argument string (127 bytes maximum). Each process has its own virtual address space and register context; the shared supervisor interrupt stack is safe for the current uniprocessor interrupt design. A 16-slot task table includes runnable, waiting and zombie records. PIDs increase monotonically. Timer round-robin and yield switch CR3 and CPU context. A parent may wait for one of its own children by PID; wait returns the child's exit status, either immediately for a zombie or after blocking. Exit releases the address space; the task record survives only until wait/reaping. Orphans are detached and auto-reaped; zombie orphans are immediately reaped.

Ordinary ring-3 CPU faults terminate only the offending process with status 128 + exception vector. NMI, double fault, machine check, and kernel exceptions are fatal, not normal child exits. Root shell exit drains surviving orphans and requires full frame reclamation before debug-exit success. In addition to spawn/wait, a bounded POSIX-style subset now supports eager-memory fork, static ELF exec, direct process signals and pipes. This is not a general POSIX process groups, sessions, signal-mask or job-control implementation; there is no persistent init supervisor or background shell syntax.

## Archive, volatile filesystem and console

The embedded immutable archive contains the native ELF64 binaries, manual pages, a text fixture, and an intentionally malformed ELF for loader rollback tests. The read-only base is supplemented by a bounded shared volatile `/tmp` RAM store (16 regular files, 16 KiB each). The guest supports file creation, write/append, seek, truncate, rename and unlink as well as a small stat/fstat subset. No disk persistence, mountable VFS, directory creation or permission enforcement exists.

There are eight file descriptor slots per process. Serial descriptors 0–2 are default standard I/O; a duplicated pipe may replace one of these slots. Pipes use 4096-byte ring buffers and explicit read/write reference counts, with bounded atomicity and yielding libc wrappers. Fork and spawn inherit descriptors; ordinary file offsets are currently copied, not POSIX-shared. Serial input is owned by the foreground wait chain rooted at PID 1; terminal modes cover canonical/raw input and echo control, with a default 80×24 size. There is no PTY or fully interactive browser terminal emulator.

The shell implements command parsing, help, pwd, status and exit; external commands load from `/bin/` or explicit paths. Shell-spawned arguments are still whitespace-split, without quoting, globbing, expansion, redirection or pipeline syntax. Guest libc execve uses its separate bounded argv/environment packet. The guest libc supports additional POSIX-style APIs; this does not yet make the command interpreter a POSIX shell.

## ABI

`int 0x80` in long mode: RAX syscall number and signed result; RDI, RSI, RDX arguments. Program entry is a C-style function with the raw argument-string pointer in RDI and an ABI-aligned 4-page guarded stack. No Linux or FreeBSD binary compatibility.

| Number | Call | Arguments |
| --- | --- | --- |
| 0 | write | fd, pointer, count |
| 1 | exit | status |
| 2 | getpid | none |
| 3 | yield | none |
| 4 | open | path, flags |
| 5 | read | fd, pointer, count |
| 6 | close | fd |
| 7 | spawn | path, arguments |
| 8 | wait | child PID |
| 9 | readdir | index, destination, length |
| 10 | seek | fd, offset, origin |
| 11 | ticks | none |
| 12 | chdir | path |
| 13 | getcwd | buffer, capacity |
| 14 | sbrk | signed increment |
| 15 | stat | path, output |
| 16 | fstat | fd, output |
| 17 | unlink | path |
| 18 | rename | old path, new path |
| 19 | ftruncate | fd, new length |
| 20 | tty_get | fd, output |
| 21 | tty_set | fd, input |
| 22 | fork | none |
| 23 | getppid | none |
| 24 | exec | path, arguments |
| 25 | pipe | int[2] output |
| 26 | dup | fd |
| 27 | dup2 | fd, target |
| 28 | kill | PID, signal |
| 29 | signal | signal, handler, return trampoline |
| 30 | sigreturn | none |
| 31 | wait_status | child PID; POSIX-style encoded status |
| 32 | execv | path and bounded argv/envp packet |

Seek on archive files is bounded to EOF; writable RAM files permit sparse offsets within file capacity. Invalid seeks leave the offset unchanged. Ticks are guest timer interrupts, not wall-clock time. New independent utilities: uname, pid, wc and uptime.

User pointers and page permissions are checked before access. Read/write size is capped at 4096 bytes. Paths are at most 63 bytes. Error numbers follow conventional errno values but this is an independent ABI.

## Verification

`make run64` provides the live serial shell. `make qemu64` drives the same guest console via local QEMU pipes, validates command results and protection-fault addresses/error bits, checks repeated spawn/wait, file descriptor and task table exhaustion, orphan reaping, and compares physical page counts. It requires both serial success marker and actual emulator exit status 33. See [interactive verification](INTERACTIVE_VERIFICATION.md). The i386 build remains a verified regression path.

## mist — German profanity utility

`mist` is a native freestanding ELF64 command in `/bin`, with intensity flags `-1` through `-4`, road rage `-r`, developer mode `-d`, translation `-t`, stderr `-e`, repetition `-n COUNT`, exit status `-x STATUS`, database listing `-l`, help `-h` and version `-v`. Options are separate tokens. Random selection uses guest ticks and PID, not cryptographic entropy. Both output descriptors currently share the serial console. UTF-8 output is emitted as bytes. The guest verification script exercises the utility; results depend on the build run.

## Manual pages and pagers

Native `man`, `more`, and `less` read archive files. Manuals are plain text in `/usr/share/man/man1`; `man -c NAME` bypasses paging. Pagers use 20 rows and nominal 80 columns, Enter for one row, space for a page, q to quit, and less supports b for back. Browser input submits a line, so enter the key then Send. Serial input is restricted to PID 1 and its foreground wait chain. Pager and manual commands do not yet implement pipes, dynamic terminal layout, roff formatting or search. Guest tests cover manual lookup and interactive quit.

Pager control keys q, b and space are line-submitted (follow with Enter), matching the browser serial form and preventing a trailing newline from reaching the shell.

## Experimental vi

Native `/bin/vi` is a line-submitted modal editor with an 8192-byte RAM buffer, existing-file loading, insertion, movement, deletion, printing and dirty-buffer protection. Each command requires Enter; a line containing only `.` exits insert mode. The archive is read-only, so saving is explicitly rejected. Full-screen terminal control, persistent writes, undo and search remain future work. See `man vi`.
