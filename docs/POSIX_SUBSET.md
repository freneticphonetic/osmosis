# POSIX-oriented userspace runtime

This is a deliberately limited source compatibility layer, not POSIX conformance or Linux/BSD binary compatibility.

Build with `make native`. The runtime archive is `build/native/posix/libc.a`, startup object is `build/native/posix/crt.o`, and public headers are under `user/posix/include`. The native.mk rules for head and posixprobe are examples of linking a conventional C main against these artifacts.

Supported subset: read-only absolute and relative path open, descriptor read/write/close, bounded lseek, getpid, _exit, errno translation, basic string/memory operations, chdir and getcwd. strcmp reuses the existing FreeBSD libkern import. Other runtime functions and head are original small implementations, not imported upstream utilities.

Limitations: fixed argv[0], whitespace-only argument splitting, no environment, no quoting, no stdin for non-shell tasks, no writable files, no seek beyond EOF, no malloc, stdio, fork, exec, signals, pipes, or threads. Transfers may be short at 4096 bytes. errno is process-local but not thread-local. No claim of full standard semantics.

Native regression and WASM smoke test require the POSIX subset probe. The native suite additionally checks head and missing files.

Next: improve startup ABI, add a userspace allocator and stat, then evaluate pinned upstream libc components and portable BSD utilities against explicit dependency and licensing inventories. Do not import a whole libc before its required kernel interfaces are understood.

Directories are implicit archive prefixes, not writable directory objects. Each process inherits its parent's cwd and changes it independently. Root clamps parent traversal. Directory opens are rejected; directory enumeration remains the original flat archive listing. Paths are limited to 63 bytes plus NUL. getcwd requires a caller-provided buffer. Shell cd without an argument selects root, not HOME.

## Kernel foundation increment

Guest address spaces now grow an independent page-backed program break with bounded `sbrk` and rollback on allocation failure. A basic console-line mode and terminal settings interface is added (ICANON/ECHO, 80×24 default); this is not full POSIX termios or a real terminal emulator. Metadata syscalls provide stat and fstat for the archive, RAM files and terminal. Volatile `/tmp` supports unlink, rename and ftruncate, including unlink-while-open descriptor lifetimes. POSIX conformance is not claimed.

## Process, signal and pipe stage

Added copy-on-fork address spaces, process-preserving exec of static guest ELF programs, child waiting, a bounded kernel pipe ring and descriptor duplication. File descriptor inheritance is supported, but regular-file offsets are currently copied rather than shared open-file descriptions. Signals support process-directed delivery, default termination, ignore, one active user handler and explicit return restoration. Signals are not yet POSIX-complete (no signal masks, sigaction, groups or complete wait status). Pipe operations are limited to 4096 bytes in flight, use yielding wrappers for blocking operations and have no nonblocking/poll/select support. The guest runtime's exec arguments remain whitespace-flattened with no environment or quoting; waitpid currently supports only specific child PID with options=0. `wait()` deliberately reports ENOSYS rather than returning false success. This remains a porting foundation, not POSIX conformance.

## libc I/O and utility stage

Added a small unbuffered stdio implementation (FILE, fopen/fclose/fread/fwrite/fgetc/fputc/fgets/fputs, fseek/ftell, printf/fprintf/vfprintf/snprintf/vsnprintf), ASCII ctype helpers, and CLOCK_MONOTONIC based on PIT ticks. Floating-point formatting, locale, setvbuf buffering, thread safety, and realtime clock are absent. errno values and function coverage are incomplete. The vi port will require more than this; this stage is separately testable in the guest.
