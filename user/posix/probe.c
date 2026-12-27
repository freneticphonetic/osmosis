#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
static int fail(void){const char *s="POSIX subset FAIL\n";write(2,s,strlen(s));return 1;}
int main(int argc,char **argv){
    if(argc!=3||strcmp(argv[1],"alpha")||strcmp(argv[2],"beta")||argv[3])return fail();
    if(getpid()<=0)return fail();
    int fd=open("/init/hello.txt",O_RDONLY);if(fd<0)return fail();
    char b[32];memset(b,0,sizeof b);
    if(read(fd,b,5)!=5||memcmp(b,"hello",5))return fail();
    if(lseek(fd,-1,SEEK_END)!=20||read(fd,b,1)!=1||b[0]!='\n')return fail();
    if(read(fd,b,1)!=0||close(fd)!=0)return fail();
    if(read(fd,b,1)!=-1||errno!=EBADF)return fail();
    if(open("/missing",O_RDONLY)!=-1||errno!=ENOENT)return fail();
    if(open("/init/hello.txt",O_WRONLY)!=-1||errno!=EROFS)return fail();
    memcpy(b,"abcdef",7);memmove(b+1,b,5);if(memcmp(b,"aabcde",6))return fail();
    char cwd[64];
    if(!getcwd(cwd,sizeof cwd))return fail();
    if(chdir("/init")||!getcwd(cwd,sizeof cwd)||strcmp(cwd,"/init"))return fail();
    if(getcwd(cwd,1)||errno!=ERANGE)return fail();
    if(chdir("hello.txt")!=-1||errno!=ENOTDIR)return fail();
    if(chdir("missing/..")!=-1||errno!=ENOENT)return fail();
    fd=open("./hello.txt",O_RDONLY);if(fd<0||close(fd))return fail();
    if(chdir("../..")||!getcwd(cwd,sizeof cwd)||strcmp(cwd,"/"))return fail();
    const char *s="POSIX subset PASS\n";return write(1,s,strlen(s))==(ssize_t)strlen(s)?0:1;
}
