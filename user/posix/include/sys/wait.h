#ifndef OS_WAIT_H
#define OS_WAIT_H
#include <sys/types.h>
#define WIFEXITED(s) (1)
#define WEXITSTATUS(s) (((s)>>8)&255)
pid_t waitpid(pid_t,int *,int);
pid_t wait(int *);
#endif
