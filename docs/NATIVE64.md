# Native x86-64 interactive development OS

The native implementation lives in `src/arch/x86_64/` and `src/native/`; separately compiled ELF64 user programs live in `user/native/`. Its ABI is independent of the i386 demo.

## Boot and CPU

Multiboot 1 starts in protected mode. The GNU assembler trampoline checks long mode and NX, builds four-level paging, enables PAE, EFER.LME/NXE and CR0.PG/WP, loads a 64-bit GDT and calls native C. The native kernel is ELF64; the ELF32 low-address container satisfies QEMU's Multiboot loader without changing the machine code. Single CPU, 64-bit TSS supervisor stack, IDT, DPL3 interrupt gate, PIT/PIC timer at about 100 Hz. Only timer IRQ enabled. Serial UART input is polled by the shell through a nonblocking syscall; a lone yielding task sleeps until the next timer tick rather than continuously spinning. No FPU/SIMD context, SMP, APIC, EFI or hardware boot qualification.

## Memory and heap

Multiboot memory map, usable frames below 1 GiB, reserved/free/allocated physical page state, checked free, zero on allocation and release. The native heap allocates contiguous physical page arenas, aligns payloads to 16 bytes, splits free blocks, coalesces neighboring free blocks, and releases entirely empty arenas. Allocation sizes are bounded to 1 MiB; fragmentation or lack of contiguous physical memory may cause allocation failure. Used for live task records and their descriptor tables. Single-core kernel, normally with interrupts masked; not SMP-safe. Invalid kernel frees fail integrity checks.

Distinct task page tables map a 2 MiB user window (0x40000000–0x40200000); user segments use 4 KiB pages, loadable W^X and NX stack with guard page. The supervisor identity map remains writable/executable in 2 MiB pages; kernel W^X remains open. Native programs are static ELF64 with validated headers, offsets, segment bounds and entry. Failed loads roll back page allocation, including failures after mapping a first segment. No ASLR, dynamic linking or relocations.

## Lifecycle

The loader runs `/bin/shell` as PID 1. Spawn loads a separate static ELF64 executable from the archive with an optional NUL-terminated argument string (127 bytes maximum). Each process has its own virtual address space and register context; the shared supervisor interrupt stack is safe for the current uniprocessor interrupt design. A 16-slot task table includes runnable, waiting and zombie records. PIDs increase monotonically. Timer round-robin and yield switch CR3 and CPU context. A parent may wait for one of its own children by PID; wait returns the child's exit status, either immediately for a zombie or after blocking. Exit releases the address space; the task record survives only until wait/reaping. Orphans are detached and auto-reaped; zombie orphans are immediately reaped.

Ordinary ring-3 CPU faults terminate only the offending process with status 128 + exception vector. NMI, double fault, machine check, and kernel exceptions are fatal, not normal child exits. Root shell exit drains surviving orphans and requires full frame reclamation before debug-exit success. This is not a general POSIX fork/exec/signals/job-control API; there is no persistent init supervisor or background shell syntax.

## Archive and console

The embedded archive contains 15 separately linked programs, original text fixture and an intentionally malformed ELF used for loader rollback testing. The flat read-only archive provides exact absolute path lookup and indexed name enumeration (not hierarchical directories or a mountable VFS). FDs 3–7 provide five independent readable file descriptors per task, with independent offsets. FDs 1 and 2 write to serial with newline translation. Only PID 1 can read the serial console via fd 0; empty input returns -11. No general stdin inheritance, pipes, writable filesystem, terminal driver or environment variables.

The shell implements command parsing, help, pwd (fixed root), status and exit; external commands are loaded from `/bin/` or an explicit absolute path. Commands use a single raw trailing argument string, without quoting, globbing, expansion, redirection or pipes. The `ls`, `cat`, `echo`, and self-test utilities run as distinct ELF64 processes.

## ABI

`int 0x80` in long mode: RAX syscall number and signed result; RDI, RSI, RDX arguments. Program entry is a C-style function with the raw argument-string pointer in RDI and an ABI-aligned 4-page guarded stack. No Linux or FreeBSD binary compatibility.

| Number | Call | Arguments | Result |
| --- | --- | --- | --- |
| 0 | write | fd, pointer, count | bytes or negative errno |
| 1 | exit | status | does not return |
| 2 | getpid | — | PID |
| 3 | yield | — | 0 |
| 4 | open | absolute path pointer | read-only fd or negative errno |
| 5 | read | fd, pointer, count | bytes, EOF 0 or negative errno |
| 6 | close | fd | 0 or negative errno |
| 7 | spawn | absolute executable path pointer, optional argument pointer | child PID or negative errno |
| 8 | wait | child PID | status 0–255 or negative errno |
| 9 | readdir | archive index, destination, capacity | name length, end 0 or negative errno |
| 10 | seek | fd, signed offset, origin (0 start, 1 current, 2 end) | new offset or negative errno |
| 11 | ticks | — | PIT interrupt count since initialization |

Seek is bounded to the existing read-only file, including EOF. Invalid seeks leave the offset unchanged. Ticks are guest timer interrupts, not wall-clock time. New independent utilities: uname, pid, wc and uptime.

User pointers and page permissions are checked before access. Read/write size is capped at 4096 bytes. Paths are at most 63 bytes. Error numbers follow conventional errno values but this is an independent ABI.

## Verification

`make run64` provides the live serial shell. `make qemu64` drives the same guest console via local QEMU pipes, validates command results and protection-fault addresses/error bits, checks repeated spawn/wait, file descriptor and task table exhaustion, orphan reaping, and compares physical page counts. It requires both serial success marker and actual emulator exit status 33. See [interactive verification](INTERACTIVE_VERIFICATION.md). The i386 build remains a verified regression path.

## mist — German profanity utility

`mist` is a native freestanding ELF64 command in `/bin`, with intensity flags `-1` through `-4`, road rage `-r`, developer mode `-d`, translation `-t`, stderr `-e`, repetition `-n COUNT`, exit status `-x STATUS`, database listing `-l`, help `-h` and version `-v`. Options are separate tokens. Random selection uses guest ticks and PID, not cryptographic entropy. Both output descriptors currently share the serial console. UTF-8 output is emitted as bytes. The guest verification script exercises the utility; results depend on the build run.

## Manual pages and pagers

Native `man`, `more`, and `less` read archive files. Manuals are plain text in `/usr/share/man/man1`; `man -c NAME` bypasses paging. Pagers use 20 rows and nominal 80 columns, Enter for one row, space for a page, q to quit, and less supports b for back. Browser input submits a line, so enter the key then Send. Serial input is restricted to PID 1 and its foreground wait chain. No pipes, terminal sizing, roff formatting or search yet. Guest tests cover manual lookup and interactive quit.

Pager control keys q, b and space are line-submitted (follow with Enter), matching the browser serial form and preventing a trailing newline from reaching the shell.

## Experimental vi

Native `/bin/vi` is a line-submitted modal editor with an 8192-byte RAM buffer, existing-file loading, insertion, movement, deletion, printing and dirty-buffer protection. Each command requires Enter; a line containing only `.` exits insert mode. The archive is read-only, so saving is explicitly rejected. Full-screen terminal control, persistent writes, undo and search remain future work. See `man vi`.
