#ifndef OSMOSIS_NATIVE_ABI_H
#define OSMOSIS_NATIVE_ABI_H
enum { OS_WRITE, OS_EXIT, OS_GETPID, OS_YIELD, OS_OPEN, OS_READ, OS_CLOSE,
       OS_SPAWN, OS_WAIT, OS_READDIR, OS_SEEK, OS_TICKS, OS_CHDIR, OS_GETCWD, OS_SBRK, OS_STAT, OS_FSTAT, OS_UNLINK, OS_RENAME, OS_FTRUNC, OS_TTY_GET, OS_TTY_SET, OS_FORK, OS_GETPPID, OS_EXEC, OS_PIPE, OS_DUP, OS_DUP2, OS_KILL, OS_SIGNAL, OS_SIGRETURN, OS_WAIT_STATUS, OS_EXECV };
#define OS_TTY_ICANON 1U
#define OS_TTY_ECHO 2U
struct os_tty_state { unsigned flags,rows,cols; };
struct os_stat { unsigned long size;unsigned mode,nlink; };
#define OS_PATH_MAX 64
#define OS_ARG_MAX 128
#define OS_FD_MAX 8
#define OS_EXEC_MAGIC 0x5845534fU
#define OS_EXEC_ITEMS 16
#define OS_EXEC_BYTES 512
/* Self-contained argv/envp transfer: offsets reference bytes[]. */
struct os_exec_packet {
    unsigned magic,argc,envc,used;
    unsigned argv_offsets[OS_EXEC_ITEMS],env_offsets[OS_EXEC_ITEMS];
    char bytes[OS_EXEC_BYTES];
};
#endif
