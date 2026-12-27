#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include "osmosis/native/abi.h"
int errno;
static long raw(long n,long a,long b,long c){
    long ret;
    __asm__ volatile("int $0x80":"=a"(ret):"a"(n),"D"(a),"S"(b),"d"(c):"memory","cc");
    return ret;
}
static long result(long r){if(r<0){errno=(int)-r;return -1;}return r;}
int open(const char *p,int flags,...){
    if(flags!=O_RDONLY){errno=(flags==O_WRONLY||flags==O_RDWR)?EROFS:EINVAL;return -1;}
    return (int)result(raw(OS_OPEN,(long)p,0,0));
}
ssize_t read(int fd,void *p,size_t n){return result(raw(OS_READ,fd,(long)p,n>4096?4096:n));}
ssize_t write(int fd,const void *p,size_t n){return result(raw(OS_WRITE,fd,(long)p,n>4096?4096:n));}
int close(int fd){return (int)result(raw(OS_CLOSE,fd,0,0));}
off_t lseek(int fd,off_t off,int whence){return result(raw(OS_SEEK,fd,off,whence));}
pid_t getpid(void){return (pid_t)raw(OS_GETPID,0,0,0);}
_Noreturn void _exit(int status){raw(OS_EXIT,status,0,0);for(;;){}}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
void *memcpy(void *d,const void *s,size_t n){unsigned char *a=d;const unsigned char *b=s;for(size_t i=0;i<n;i++)a[i]=b[i];return d;}
void *memset(void *d,int c,size_t n){unsigned char *a=d;for(size_t i=0;i<n;i++)a[i]=(unsigned char)c;return d;}
void *memmove(void *d,const void *s,size_t n){unsigned char *a=d;const unsigned char *b=s;if((unsigned long)a<(unsigned long)b){for(size_t i=0;i<n;i++)a[i]=b[i];}else{while(n){n--;a[n]=b[n];}}return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;for(size_t i=0;i<n;i++)if(x[i]!=y[i])return x[i]-y[i];return 0;}
int chdir(const char *p){return (int)result(raw(OS_CHDIR,(long)p,0,0));}
char *getcwd(char *p,size_t n){if(!p||!n){errno=EINVAL;return 0;}return result(raw(OS_GETCWD,(long)p,n,0))<0?0:p;}
