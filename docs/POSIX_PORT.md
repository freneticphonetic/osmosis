# Historical Heirloom ex/vi port to OS/mosis

Upstream source: https://github.com/n-t-roff/heirloom-ex-vi pinned at `3f1e9786d249d18012600ae21175eb3521579402` in `vendor/heirloom-ex-vi`. CI selectively initializes that submodule, verifies its commit and license, and runs `scripts/audit_historical_vi.py`.

**Historical vi is not yet a runnable OS/mosis guest ELF.** The existing `/bin/vi` remains an independent, experimental line-submitted editor; do not label it Berkeley vi.

## Implemented runtime foundations

- Page-backed user `sbrk`, a basic malloc family and independent forked address spaces.
- A bounded writable `/tmp` RAM store: create, read/write, truncate, rename, unlink, stat/fstat and file descriptor lifetimes.
- Selected terminal modes and dimensions via `tcgetattr`, `tcsetattr`, `ioctl`.
- Process fork, static exec, waitpid-by-ID, pipes, descriptor duplication and rudimentary process-directed signals.
- Small static guest libc with errno, strings, stdio, formatting, ctype and monotonic time, exercised in QEMU.

## Remaining compatibility gates

- Proper process arguments and environment, terminal state/restoration, escape-key handling and a VT-compatible browser terminal.
- Complete POSIX terminal and signal semantics, stable process group behavior and complete wait-status encoding.
- More libc coverage, including file metadata fields, robust tempfile operations, locale, wchar, regex, stdio semantics, setjmp/longjmp and a configuration satisfying actual Heirloom source dependencies.
- Executable ELF size and guest memory constraints, more complete filesystem semantics (directories, permissions, larger temporary files).
- An actual cross-build of *the upstream Heirloom source*, link against guest libc, boot tests of visual-mode editing, save, reopen and quit; verified behavior in browser and QEMU.
- Broader standards-oriented regression and differential tests.

Do not replace upstream code with a similarly named imitation or declare POSIX conformance. The development approach is to implement and test kernel/runtime dependencies without weakening existing boot/fault/memory regression coverage. See [guest runtime interface inventory](POSIX_SUBSET.md).
