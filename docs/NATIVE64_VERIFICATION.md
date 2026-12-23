# Native modernization verification

Historical v0.3.0 record. For current results see [v0.4.0 interactive verification](INTERACTIVE_VERIFICATION.md).

2026-12-23; based on merged Plan I commit `7c4ce89`. Verification executed locally using GCC/GNU binutils, NASM 2.16.03, and QEMU 10.0.13 (Debian 13 amd64 packages downloaded via signed APT indexes, extracted to the workspace without root). QEMU TCG, 128 MiB RAM, single processor, PC machine default. No physical hardware boot or throughput benchmarking performed.

## Actual runs

- `make check-tools`: PASS with the extracted tools on PATH.
- `make check`: PASS, all 20 original i386 kernel C units, ELF32 user executable and archive validation.
- `make qemu`: PASS, full NASM/GCC link and original i386 timer/ring-3 demo, debug-exit status 33; [serial capture](verification/i386-boot.log).
- `make native-clean && make qemu64`: PASS, clean ELF64 kernel and user executables build, archive and Multiboot container, actual successful guest termination. Subsequent changes and repeat boots also passed.
- Native final guest: [serial capture](verification/native64-boot.log). Initial physical free-page count 32,383; truncated ELF rejected; three independently mapped tasks loaded from archive. Both normal programs report descriptor/negative syscall tests passed and private data preserved; PID 3 produces the expected user read protection fault at 0x100000, error code 5. Two normal exits, one expected fault, 14 timer switches in this captured run, 32,383 free pages after reaping. Native runner requires the final PASS line and actual exit status 33. Timer switch count varies across runs.
- Three additional consecutive native guest runs passed, including complete page reclamation and actual exit 33.

## Previous Actions failure

The previous Plan I workflow (run 51457838342, job 159015284284) compiled the kernel, booted it, completed the user demo with exit 0 and printed its success marker, but the emulator did not terminate before the host timeout. Local reproduction exhibited the same failure on both kernels even with a 32-bit debug-port write. Removing QEMU's `-no-shutdown` flag fixed actual exit status; the i386 debug port write is now explicitly 32-bit. The owner requested retiring the automatic GitHub workflow; its sole YAML file was removed. No failure is reclassified based on a message alone.

## Limits

This is a native self-test kernel, not a hardware-qualified daily driver. No general heap or interactive native shell, writable storage, broad drivers, SMP, FPU context management, general process creation/recovery or full POSIX ABI. The kernel identity map does not yet enforce kernel W^X. The fault probe and negative syscall tests do not constitute comprehensive security certification.
