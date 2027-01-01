#ifndef OS_WAIT_H
#define OS_WAIT_H
#include <sys/types.h>
#define WIFEXITED(s) (((s)&127)==0)
#define WEXITSTATUS(s) (((s)>>8)&255)
#define WIFSIGNALED(s) (((s)&127)!=0&&((s)&127)!=127)
#define WTERMSIG(s) ((s)&127)
pid_t waitpid(pid_t,int *,int);
pid_t wait(int *);
#endif
