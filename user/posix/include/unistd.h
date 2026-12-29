#ifndef OS_UNISTD_H
#define OS_UNISTD_H
#include <sys/types.h>
#include <stdint.h>
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
ssize_t read(int,void *,size_t);
ssize_t write(int,const void *,size_t);
int close(int);
int unlink(const char *);
int rename(const char *,const char *);
int ftruncate(int,off_t);
void *sbrk(intptr_t);
int isatty(int);
off_t lseek(int,off_t,int);
pid_t getpid(void);
pid_t getppid(void);
pid_t fork(void);
int pipe(int [2]);
int dup(int);
int dup2(int,int);
int execv(const char *,char *const[]);
int execve(const char *,char *const[],char *const[]);
int execl(const char *,const char *,...);
int chdir(const char *);
char *getcwd(char *,size_t);
_Noreturn void _exit(int);
#endif
