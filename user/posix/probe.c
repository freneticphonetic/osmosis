#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <termios.h>
#include <sys/ioctl.h>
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
    fd=open("/tmp/probe",O_CREAT|O_RDWR|O_TRUNC,0600);if(fd<0)return fail();
    if(write(fd,"abc",3)!=3||lseek(fd,5,SEEK_SET)!=5||write(fd,"z",1)!=1||close(fd))return fail();
    fd=open("/tmp/probe",O_RDONLY);if(fd<0||read(fd,b,6)!=6||memcmp(b,"abc\0\0z",6)||close(fd))return fail();
    fd=open("/tmp/probe",O_WRONLY|O_APPEND);if(fd<0||write(fd,"!",1)!=1||close(fd))return fail();
    fd=open("/tmp/probe",O_RDONLY);if(fd<0||read(fd,b,7)!=7||memcmp(b,"abc\0\0z!",7)||close(fd))return fail();
    if(open("/tmp/probe",O_CREAT|O_EXCL|O_RDWR,0600)!=-1||errno!=17)return fail();
    struct stat st;
    if(stat("/tmp/probe",&st)||st.st_size!=7||!S_ISREG(st.st_mode))return fail();
    if(stat("/tmp",&st)||!S_ISDIR(st.st_mode))return fail();
    if(fstat(1,&st)||!S_ISCHR(st.st_mode))return fail();
    if(rename("/tmp/probe","/tmp/renamed")||stat("/tmp/probe",&st)!=-1||errno!=ENOENT)return fail();
    fd=open("/tmp/renamed",O_RDONLY);if(fd<0||fstat(fd,&st)||st.st_size!=7||close(fd))return fail();
    if(unlink("/tmp/renamed")||stat("/tmp/renamed",&st)!=-1)return fail();
    if(unlink("/init/hello.txt")!=-1||errno!=EROFS)return fail();
    fd=open("/tmp/truncate",O_CREAT|O_RDWR|O_TRUNC,0600);
    if(fd<0||ftruncate(fd,10)||fstat(fd,&st)||st.st_size!=10||close(fd))return fail();
    struct termios settings;
    if(!isatty(0)||tcgetattr(0,&settings)||!(settings.c_lflag&ICANON))return fail();
    struct winsize window;
    if(ioctl(0,TIOCGWINSZ,&window)||window.ws_col!=80||window.ws_row!=24)return fail();
    void *old=sbrk(0);if(old==(void *)-1)return fail();
    char *m=malloc(160);if(!m||!((unsigned long)m%16==0))return fail();
    memset(m,'q',160);char *grown=realloc(m,300);
    if(!grown||memcmp(grown,"qqqq",4))return fail();
    free(grown);
    char *fresh=calloc(32,4);if(!fresh)return fail();
    for(int i=0;i<128;i++)if(fresh[i])return fail();
    free(fresh);
    if(!strstr("historical vi","vi")||strcmp(strdup("working"),"working"))return fail();
    if(sbrk(0)==(void *)-1)return fail();
    const char *s="POSIX subset PASS\n";return write(1,s,strlen(s))==(ssize_t)strlen(s)?0:1;
}
