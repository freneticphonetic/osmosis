# POSIX-oriented guest runtime

OS/mosis offers an experimentally tested **subset** of POSIX-style source interfaces, not POSIX conformance and not Linux/FreeBSD binary compatibility. Programs use a native `int 0x80` ABI with separately linked static ELF64 images.

Build `make native`, then `make qemu64`. The guest libc archive is `build/native/posix/libc.a`, startup object `build/native/posix/crt.o`, and headers `user/posix/include/`. The actual QEMU console tests run `/bin/posixprobe`; the browser smoke test exercises the same boot image.

## Memory

Each process has an independently protected 2 MiB user virtual window with a guarded stack. `sbrk` changes a bounded page-backed program break and rolls back failed growth; shrinking unmaps pages. The guest libc includes a 16-byte-aligned, first-fit `malloc`/`calloc`/`realloc`/`free` allocator with block splitting and merging. No virtual memory overcommit, mmap, ASLR, dynamic libraries or copy-on-write fork.

## Files and metadata

The embedded kernel archive remains immutable. A volatile shared `/tmp` filesystem holds up to 16 files of 16 KiB each. File operations include open/create, exclusive create, read/write, append, truncate, seek, rename, unlink, and unlink-while-open lifetime semantics. `stat` and `fstat` report size, mode and link count; conventional permissions are descriptive and **not enforced**. Implicit archive directories and `/tmp` have no mkdir/rmdir, mount or persistence. Paths are at most 63 UTF-8 bytes plus NUL; file transfers are limited to 4096 bytes per syscall.

## Processes, pipes, signals

`fork` creates an eagerly copied user address space, with the parent/child return-value convention. `execv`/`execve` replace a process with a static ELF64 image from the archive using a bounded argv/envp packet that preserves argv[0], whitespace in arguments, and up to 16 arguments and 16 environment entries (512 combined string bytes). `waitpid(pid,status,0)` waits for a named child; `spawn` is the older OS/mosis-specific entry point. No dynamic executable loading, executable search, unbounded argv/envp, process groups, sessions, job control or general wait-any-child. Legacy shell-spawned program startup still uses whitespace-only argument splitting and a fixed argv[0]; the new execve packet does not.

Kernel pipes have eight possible ring buffers, each holding at most 4096 bytes. `pipe`, `dup`, `dup2`, close and inheritance function. Userspace read/write wrappers yield on transient EAGAIN; there is no O_NONBLOCK, select/poll or atomic PIPE_BUF guarantee. Forked and duplicated regular-file descriptors now share seek offsets through reference-counted open-file descriptions.

Process-directed `kill`, `raise` and `signal` support default termination, ignore and a user signal handler with restored CPU state. SIGKILL is not catchable. No sigaction, mask manipulation, process groups, synchronous signal queue semantics or complete wait status. Guest libc `waitpid` now distinguishes exit and signal termination with a status-returning syscall; the original raw-status `OS_WAIT` ABI is unchanged. Complete job control and stopped/continued statuses remain unsupported. `wait()` explicitly returns ENOSYS.

## Terminal, libc and time

The serial terminal provides canonical/raw input selection, optional echo and a configurable row/column size through a small `termios`/`ioctl` interface. Foreground children restore prior terminal modes when they exit. It is not a PTY, and the browser's default console is line-submitted with optional direct keystrokes, not a complete VT terminal emulator. Terminal process ownership is restricted to the foreground wait chain. No line editing, signal-generating special characters, terminal speed/flow control, complete termios or multi-user tty subsystem.

Guest libc includes errno translation, descriptor and process functions, `sbrk` and allocation, basic stdio (`fopen`, `fclose`, `fread`, `fwrite`, `fgetc`, `fputc`, `fgets`, `fputs`, `printf`, `fprintf`, `snprintf`), strings/memory, ASCII ctype, and `clock_gettime(CLOCK_MONOTONIC)` from PIT ticks. stdio is unbuffered; floating point formatting, locale, wchar/regex, realtime clock, threads, standard process environment and much of libc remain unsupported. The imported FreeBSD libkern `strcmp` retains its original provenance.

## Status

This is a concrete and tested porting foundation for historical ex/vi, **not** a working port of historical vi. The pinned Heirloom source is fetched and source-audited by CI, but it is not yet linked or executed in OS/mosis. See [historical vi port gates](POSIX_PORT.md).
