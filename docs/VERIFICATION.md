# Rehabilitation verification record

Historical Plan I record. Superseded for current runtime results by [native and legacy boot verification](NATIVE64_VERIFICATION.md); the automated workflow described here has since been retired.

Date: 2026-12-23. Baseline: `8d0e5f97ddf072060e1003f4e98793c38bbcd91c`.
Scope: repository rehabilitation, not a new kernel implementation or boot certification.

## Executed host checks

- `make check` — PASS. All 20 active kernel C translation units compiled to little-endian i386 ELF relocatable objects using the real freestanding build flags; the userspace program linked into an ELF32 executable with a nonzero entry; the initramfs entry names, lengths, payloads, padding and terminator matched expectations; the archive was converted into an ELF32 linkable object.
- `make check-tools` — FAIL (missing NASM and qemu-system-i386). GCC, ld, objcopy, Python and timeout were available.
- `make` — BLOCKED at the first NASM compilation, executable unavailable. No complete kernel was linked.
- `make qemu` — BLOCKED by the same assembly dependency, before emulator invocation. No guest runtime result or new boot image is claimed.

The full CI build and QEMU boot remain required before claiming the baseline boots in this revision. CI workflow now executes the host checks, followed by the full build and QEMU boot, captures the boot log and uploads artifacts even on failure. Workflow execution itself has not been verified in this local environment.

## Source preservation

The rehabilitation does not change active kernel C or assembly, headers, user demo, initramfs fixtures, or kernel linker script. The historical duplicate and generated GIF are removed from the active tree only. The original commit remains in Git history and is designated by the local pre-rehabilitation tag.

## Limits and next checks

Host artifact validation does not exercise ring-3 execution, mapping or permissions, allocation, interrupts or syscall behavior. Run the full CI job with dependencies installed, inspect serial logs and require the expected QEMU exit status. A modernized release needs additional negative and multi-process tests; this revision does not pretend to supply them.
