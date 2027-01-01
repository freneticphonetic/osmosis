#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <stdarg.h>
#include <signal.h>
#include <sys/wait.h>
#include "osmosis/native/abi.h"
int errno;
static unsigned tty_rows=24,tty_cols=80;
static long raw(long n,long a,long b,long c){
    long ret;
    __asm__ volatile("int $0x80":"=a"(ret):"a"(n),"D"(a),"S"(b),"d"(c):"memory","cc");
    return ret;
}
static long result(long r){if(r<0){errno=(int)-r;return -1;}return r;}
int open(const char *p,int flags,...){
    return (int)result(raw(OS_OPEN,(long)p,flags,0));
}
ssize_t read(int fd,void *p,size_t n){
    long r;do{r=raw(OS_READ,fd,(long)p,n>4096?4096:n);if(r==-EAGAIN)raw(OS_YIELD,0,0,0);}while(r==-EAGAIN);
    return result(r);
}
ssize_t write(int fd,const void *p,size_t n){
    long r;do{r=raw(OS_WRITE,fd,(long)p,n>4096?4096:n);if(r==-EAGAIN)raw(OS_YIELD,0,0,0);}while(r==-EAGAIN);
    return result(r);
}
void *sbrk(intptr_t n){long r=raw(OS_SBRK,(long)n,0,0);return r<0?(errno=(int)-r,(void *)-1):(void *)(uintptr_t)r;}
int stat(const char *path,struct stat *out){return (int)result(raw(OS_STAT,(long)path,(long)out,0));}
int fstat(int fd,struct stat *out){return (int)result(raw(OS_FSTAT,fd,(long)out,0));}
int unlink(const char *path){return (int)result(raw(OS_UNLINK,(long)path,0,0));}
int rename(const char *a,const char *b){return (int)result(raw(OS_RENAME,(long)a,(long)b,0));}
int ftruncate(int fd,off_t n){if(n<0){errno=EINVAL;return -1;}return (int)result(raw(OS_FTRUNC,fd,n,0));}
int isatty(int fd){struct os_tty_state t;return raw(OS_TTY_GET,fd,(long)&t,0)==0?1:(errno=ENOTTY,0);}
int tcgetattr(int fd,struct termios *out){
    if(!out){errno=EFAULT;return -1;}
    struct os_tty_state t;
    if(result(raw(OS_TTY_GET,fd,(long)&t,0))<0)return -1;
    memset(out,0,sizeof *out);out->c_lflag=t.flags;
    tty_rows=t.rows;tty_cols=t.cols;return 0;
}
int tcsetattr(int fd,int action,const struct termios *cfg){
    if(!cfg){errno=EFAULT;return -1;}
    if(action!=TCSANOW&&action!=TCSADRAIN&&action!=TCSAFLUSH){errno=EINVAL;return -1;}
    if(cfg->c_lflag&~(ICANON|ECHO)){errno=EINVAL;return -1;}
    struct os_tty_state t={cfg->c_lflag,tty_rows,tty_cols};
    return (int)result(raw(OS_TTY_SET,fd,(long)&t,0));
}
void cfmakeraw(struct termios *cfg){if(cfg){cfg->c_lflag&=~(ICANON|ECHO);}}
int ioctl(int fd,unsigned long request,...){
    va_list ap;va_start(ap,request);void *arg=va_arg(ap,void *);va_end(ap);
    if(!arg){errno=EFAULT;return -1;}
    struct os_tty_state t;
    if(result(raw(OS_TTY_GET,fd,(long)&t,0))<0)return -1;
    if(request==TIOCGWINSZ){
        struct winsize *w=arg;w->ws_row=(unsigned short)t.rows;w->ws_col=(unsigned short)t.cols;w->ws_xpixel=w->ws_ypixel=0;return 0;
    }
    if(request==TIOCSWINSZ){
        struct winsize *w=arg;t.rows=w->ws_row;t.cols=w->ws_col;
        if(result(raw(OS_TTY_SET,fd,(long)&t,0))<0)return -1;
        tty_rows=t.rows;tty_cols=t.cols;return 0;
    }
    errno=EINVAL;return -1;
}
int close(int fd){return (int)result(raw(OS_CLOSE,fd,0,0));}
off_t lseek(int fd,off_t off,int whence){return result(raw(OS_SEEK,fd,off,whence));}
pid_t getpid(void){return (pid_t)raw(OS_GETPID,0,0,0);}
pid_t getppid(void){return (pid_t)raw(OS_GETPPID,0,0,0);}
pid_t fork(void){return (pid_t)result(raw(OS_FORK,0,0,0));}
int pipe(int fds[2]){return (int)result(raw(OS_PIPE,(long)fds,0,0));}
int dup(int fd){return (int)result(raw(OS_DUP,fd,0,0));}
int dup2(int fd,int target){return (int)result(raw(OS_DUP2,fd,target,0));}
pid_t waitpid(pid_t pid,int *status,int options){
    if(options){errno=EINVAL;return -1;}
    long r=result(raw(OS_WAIT_STATUS,pid,0,0));if(r<0)return -1;
    if(status)*status=(int)r;
    return pid;
}
pid_t wait(int *status){(void)status;errno=ENOSYS;return -1;}
int kill(int pid,int sig){return (int)result(raw(OS_KILL,pid,sig,0));}
int raise(int sig){return kill(getpid(),sig);}
static _Noreturn void signal_return(void){raw(OS_SIGRETURN,0,0,0);for(;;){}}
sighandler_t signal(int sig,sighandler_t fn){
    if(sig<=0||sig>=32||sig==SIGKILL){errno=EINVAL;return (sighandler_t)-1;}
    long r=raw(OS_SIGNAL,sig,(long)fn,(long)signal_return);
    if(r<0){errno=(int)-r;return (sighandler_t)-1;}
    return (sighandler_t)r;
}
extern char **environ;
static int pack_exec_strings(struct os_exec_packet *packet,char *const strings[],
                             unsigned *count,unsigned offsets[OS_EXEC_ITEMS]){
    if(!strings)return 0;
    for(unsigned i=0;strings[i];i++){
        if(i>=OS_EXEC_ITEMS){errno=E2BIG;return -1;}
        size_t n=strlen(strings[i])+1;
        if(n>OS_EXEC_BYTES-packet->used){errno=E2BIG;return -1;}
        offsets[i]=packet->used;
        memcpy(packet->bytes+packet->used,strings[i],n);
        packet->used+=(unsigned)n;(*count)++;
    }
    return 0;
}
int execve(const char *path,char *const argv[],char *const envp[]){
    if(!path||!argv||!argv[0]){errno=EINVAL;return -1;}
    struct os_exec_packet packet={0};
    packet.magic=OS_EXEC_MAGIC;
    if(pack_exec_strings(&packet,argv,&packet.argc,packet.argv_offsets)<0)return -1;
    if(pack_exec_strings(&packet,envp,&packet.envc,packet.env_offsets)<0)return -1;
    return (int)result(raw(OS_EXECV,(long)path,(long)&packet,0));
}
int execv(const char *path,char *const argv[]){
    return execve(path,argv,environ);
}
int execl(const char *path,const char *first,...){
    char *argv[32];unsigned i=0;va_list ap;va_start(ap,first);
    const char *p=first;
    while(p&&i<31){argv[i++]=(char *)p;p=va_arg(ap,const char *);}
    va_end(ap);
    if(p){errno=EINVAL;return -1;}
    argv[i]=NULL;return execv(path,argv);
}
_Noreturn void _exit(int status){raw(OS_EXIT,status,0,0);for(;;){}}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
void *memcpy(void *d,const void *s,size_t n){unsigned char *a=d;const unsigned char *b=s;for(size_t i=0;i<n;i++)a[i]=b[i];return d;}
void *memset(void *d,int c,size_t n){unsigned char *a=d;for(size_t i=0;i<n;i++)a[i]=(unsigned char)c;return d;}
void *memmove(void *d,const void *s,size_t n){unsigned char *a=d;const unsigned char *b=s;if((unsigned long)a<(unsigned long)b){for(size_t i=0;i<n;i++)a[i]=b[i];}else{while(n){n--;a[n]=b[n];}}return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;for(size_t i=0;i<n;i++)if(x[i]!=y[i])return x[i]-y[i];return 0;}
int chdir(const char *p){return (int)result(raw(OS_CHDIR,(long)p,0,0));}
char *getcwd(char *p,size_t n){if(!p||!n){errno=EINVAL;return 0;}return result(raw(OS_GETCWD,(long)p,n,0))<0?0:p;}
