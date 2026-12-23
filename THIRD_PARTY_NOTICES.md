# Third-party source inventory

At the rehabilitation baseline, no FreeBSD or Limine source is incorporated in the active OS/mosis kernel or user program. The original repository license remains unchanged. External development tools (GCC, binutils, NASM, Python, QEMU) are not bundled into this source tree. GitHub-hosted CI actions are build-service dependencies, not kernel source.

For each future source import or bundled binary, record upstream repository, exact revision/hash, original paths, applicable license and copyright notices, local changes, dependency closure, where the component is used, and relevant tests. Keep notices with source; do not relicense imported code as project-specific work. A reference or research candidate is not an incorporation claim.

Plan II candidates (not imported): FreeBSD `sys/libkern`, `sys/sys/queue.h`, ELF definitions; Limine bootloader and protocol; other compatible open-source components selected by audit.
