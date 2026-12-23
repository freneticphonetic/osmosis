# v0.4.0 interactive verification

Date: 2026-12-23. Baseline: merged v0.3.0 commit `df15d0d`. Local QEMU 10.0.13 (Debian 13 extracted toolchain), NASM 2.16.03, GCC 14.2.0, GNU ld 2.44, TCG, one virtual CPU, default PC model. No GitHub Actions or physical hardware verification.

## Executed tests

- `make check-tools`, `make check`: PASS; original 20 i386 C translation units and ELF32/embedded archive checks.
- `make qemu`: PASS; original i386 kernel actually boots, executes its demonstration and exits with the expected status.
- `make native-clean && make qemu64`: PASS; clean native ELF64 kernel, 11 separate ELF64 executables, read-only archive and Multiboot container built, actual serial shell started. The local harness drove help, ls, cat, echo, direct path launch, missing commands, missing file, two selftest invocations, a subsequent command and exit.
- Two selftests: validated missing and malformed executables (including a deliberately invalid second load segment after the first segment is mapped), invalid user pointers, non-child wait, independent fd offsets, fd exhaustion, private data, timer scheduling, block/wait, double wait rejection, full task table and reuse, orphan reaping, and error-status propagation.
- Precisely checked 10 intentional faults: twice each, supervisor-page read (error 5), illegal instruction (vector 6), unmapped guard page (error 4), NX stack execution (error 0x15), and write to read-only user text (error 7). Shell survives and executes further external commands.
- Heap boot test: alignment, reuse and zeroing, splitting/coalescing, multi-page allocation, zero/oversized request rejection and complete arena reclamation. Full process run exercises heap-backed task records repeatedly.
- [Captured serial transcript](verification/interactive64-boot.log): 45 ordinary process exits (including the deliberately unsuccessful missing-file utility), 10 intentional user faults, 27 timer switches, 32,369 physical free pages before and after. QEMU status 33 and OSMOSIS64 PASS marker both observed.

## Final clean and repeat runs

| Guest RAM | Free pages initially | Free pages after reaping | Normal exits / faults | Timer switches | QEMU status |
| --- | ---: | ---: | --- | ---: | ---: |
| 128 MiB (clean) | 32369 | 32369 | 45 / 10 | 27 | 33 |
| 32 MiB | 7793 | 7793 | 45 / 10 | 27 | 33 |
| 64 MiB | 15985 | 15985 | 45 / 10 | 24 | 33 |
| 256 MiB | 65137 | 65137 | 45 / 10 | 26 | 33 |
| 128 MiB repeat 1 | 32369 | 32369 | 45 / 10 | 26 | 33 |
| 128 MiB repeat 2 | 32369 | 32369 | 45 / 10 | 28 | 33 |
| 128 MiB repeat 3 | 32369 | 32369 | 45 / 10 | 26 | 33 |

Timer switches naturally vary. RAM variants use `python3 scripts/verify_shell.py --qemu qemu-system-x86_64 --kernel build/native/boot.elf --log /tmp/osmosis-32M.log --memory 32M` and equivalent memory values. Verification is real guest execution, not source-only validation.

## Remaining limitations

Serial console, single raw argument string, read-only flat archive, 5 open file descriptors per process beyond stdout/stderr/stdin, 16 occupied task slots, limited static ELF64 format, single CPU; no general POSIX runtime, persistent storage, FPU context, broad device drivers, physical hardware test, graphical environment or full kernel W^X. Heap needs contiguous physical runs; no SMP locking. A kernel fault remains fatal. These tests are not a security certification.
