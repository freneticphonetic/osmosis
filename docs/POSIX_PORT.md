# POSIX and historical vi port

Target POSIX.1-2024 source compatibility; no conformance claim. Historical Heirloom ex/vi is pinned as a submodule at 3f1e9786d249d18012600ae21175eb3521579402. Initialize with `git submodule update --init vendor/heirloom-ex-vi`. Preserve upstream licenses. Existing experimental vi remains until the upstream editor passes guest tests.

Acceptance gates:

- Writable filesystem: create, truncate, rename, unlink, stat, directories and file round trips.
- Guest libc: argv/envp, allocation, stdio, errno, strings, locale, regex, time and descriptor operations. Audit upstream undefined symbols.
- Terminal: termios raw/canonical modes, echo, window sizing, Escape and browser key transport.
- Processes: fork/exec, wait status, signals, pipes, dup, process groups and shell redirection. No fake success stubs.
- Cross-link upstream ex/vi as guest ELF64; test insert, Escape, navigation, save, reopen and quit in QEMU and browser.
- Expand shell and utilities and run standards-based conformance tests.

Status: pinned source dependency only; upstream vi is not yet executable in the guest. Existing ABI is not POSIX conformant.

First writable filesystem increment: `/tmp` supports volatile regular files, 16 slots of 16 KiB each, shared across guest processes, create/exclusive/truncate/append, independent offsets and sparse zero fill. Archive remains immutable. No unlink, rename, mkdir, stat, permission enforcement or persistence yet. CI fetches only the pinned vi submodule and verifies its commit. Upstream vi is still not linked.

## Historical implementation audit

CI now validates the pinned Heirloom ex/vi sources and audits required terminal, process and heap interfaces with `scripts/audit_historical_vi.py`. **This is a source audit, not a working native vi port.** Original Heirloom needs a substantive POSIX runtime (stdio, allocation, terminal modes, signals, fork/pipe/dup/exec, and filesystem metadata). Its native binary is not produced or packaged by this audit. Do not label the synthetic `/bin/vi` as historical vi or claim POSIX conformance.
