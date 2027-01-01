#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdio.h>
#include <ctype.h>
#include <time.h>
static volatile int signal_seen;
static void handler(int signum){signal_seen=signum;}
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
    fd=open("/tmp/unlinked",O_CREAT|O_RDWR|O_TRUNC,0600);
    if(fd<0||write(fd,"live",4)!=4||unlink("/tmp/unlinked")||lseek(fd,0,SEEK_SET)!=0||read(fd,b,4)!=4||memcmp(b,"live",4)||close(fd))return fail();
    if(stat("/tmp/unlinked",&st)!=-1||errno!=ENOENT)return fail();
    fd=open("/tmp/truncate",O_CREAT|O_RDWR|O_TRUNC,0600);
    if(fd<0||ftruncate(fd,10)||fstat(fd,&st)||st.st_size!=10||close(fd))return fail();
    struct termios settings;
    if(!isatty(0)||tcgetattr(0,&settings)||!(settings.c_lflag&ICANON))return fail();
    struct winsize window;
    if(ioctl(0,TIOCGWINSZ,&window)||window.ws_col!=80||window.ws_row!=24)return fail();
    struct termios saved=settings;
    cfmakeraw(&settings);
    if(tcsetattr(0,TCSANOW,&settings)||tcgetattr(0,&settings)||(settings.c_lflag&ICANON))return fail();
    if(tcsetattr(0,TCSANOW,&saved))return fail();
    pid_t ttykid=fork();if(ttykid<0)return fail();
    if(!ttykid){struct termios child_tty=saved;cfmakeraw(&child_tty);if(tcsetattr(0,TCSANOW,&child_tty))_exit(41);_exit(0);}
    int tty_status;
    if(waitpid(ttykid,&tty_status,0)!=ttykid||!WIFEXITED(tty_status)||WEXITSTATUS(tty_status))return fail();
    if(tcgetattr(0,&settings)||!(settings.c_lflag&ICANON))return fail();
    struct winsize original_window=window;
    window.ws_col=100;
    if(ioctl(0,TIOCSWINSZ,&window)||ioctl(0,TIOCGWINSZ,&window)||window.ws_col!=100)return fail();
    if(ioctl(0,TIOCSWINSZ,&original_window))return fail();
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
    if(signal(SIGUSR1,handler)==(sighandler_t)-1||raise(SIGUSR1)||signal_seen!=SIGUSR1)return fail();
    if(signal(SIGUSR1,SIG_IGN)==(sighandler_t)-1||raise(SIGUSR1))return fail();
    int dup_ends[2];if(pipe(dup_ends))return fail();
    int copied=dup(dup_ends[1]);
    if(copied<0||dup2(dup_ends[1],7)!=7||write(7,"D",1)!=1||close(7)||close(copied)||close(dup_ends[1]))return fail();
    if(read(dup_ends[0],b,1)!=1||b[0]!='D'||close(dup_ends[0]))return fail();
    int shared=open("/tmp/shared",O_CREAT|O_RDWR|O_TRUNC,0600);
    if(shared<0||write(shared,"abcd",4)!=4||lseek(shared,0,SEEK_SET)!=0)return fail();
    pid_t sharekid=fork();if(sharekid<0)return fail();
    if(!sharekid){char two[2];if(read(shared,two,2)!=2||memcmp(two,"ab",2))_exit(44);_exit(0);}
    int sharestatus;
    if(waitpid(sharekid,&sharestatus,0)!=sharekid||!WIFEXITED(sharestatus)||WEXITSTATUS(sharestatus))return fail();
    if(read(shared,b,2)!=2||memcmp(b,"cd",2)||close(shared))return fail();
    int memory_marker=17;pid_t isolated=fork();if(isolated<0)return fail();
    if(!isolated){memory_marker=29;_exit(memory_marker);}
    int isolation_status;
    if(waitpid(isolated,&isolation_status,0)!=isolated||memory_marker!=17||WEXITSTATUS(isolation_status)!=29)return fail();
    int ends[2];if(pipe(ends))return fail();
    pid_t kid=fork();if(kid<0)return fail();
    if(!kid){close(ends[0]);if(write(ends[1],"child",5)!=5)_exit(21);close(ends[1]);_exit(23);}
    close(ends[1]);if(read(ends[0],b,5)!=5||memcmp(b,"child",5)||close(ends[0]))return fail();
    int status;if(waitpid(kid,&status,0)!=kid||!WIFEXITED(status)||WEXITSTATUS(status)!=23)return fail();
    kid=fork();if(kid<0)return fail();
    if(!kid){char *args[]={"echo","fork-exec",NULL};execv("/bin/echo",args);_exit(127);}
    if(waitpid(kid,&status,0)!=kid||WEXITSTATUS(status)!=0)return fail();
    kid=fork();if(kid<0)return fail();
    if(!kid){
        char *args[]={"custom-name","a b","two",NULL};
        char *env[]={"OSMOSIS_TEST=ok",NULL};
        execve("/bin/execprobe",args,env);_exit(127);
    }
    if(waitpid(kid,&status,0)!=kid||!WIFEXITED(status)||WEXITSTATUS(status))return fail();
    kid=fork();if(kid<0)return fail();
    if(!kid){for(;;)getpid();}
    if(kill(kid,SIGTERM)||waitpid(kid,&status,0)!=kid||!WIFSIGNALED(status)||WTERMSIG(status)!=SIGTERM)return fail();
    /* SIGKILL must terminate a CPU-bound guest even without syscalls. */
    if(signal(SIGKILL,handler)!=(sighandler_t)-1||errno!=EINVAL)return fail();
    kid=fork();if(kid<0)return fail();
    if(!kid){for(;;){__asm__ volatile("":::"memory");}}
    if(kill(kid,SIGKILL)||waitpid(kid,&status,0)!=kid||!WIFSIGNALED(status)||WTERMSIG(status)!=SIGKILL)return fail();
    FILE *stream=fopen("/tmp/stdio","w+");if(!stream)return fail();
    if(fprintf(stream,"%s %d %x","stdio",17,31)!=11)return fail();
    if(fseek(stream,0,SEEK_SET))return fail();
    char line[32];if(!fgets(line,sizeof line,stream)||strcmp(line,"stdio 17 1f")||fclose(stream))return fail();
    if(snprintf(line,sizeof line,"%04d %s",42,"ok")!=7||strcmp(line,"0042 ok"))return fail();
    if(!isalpha('A')||!isdigit('9')||tolower('X')!='x'||toupper('p')!='P')return fail();
    struct timespec clock;
    if(clock_gettime(CLOCK_MONOTONIC,&clock)||clock.tv_nsec<0||clock.tv_nsec>=1000000000L)return fail();
    const char *s="POSIX subset PASS\n";return write(1,s,strlen(s))==(ssize_t)strlen(s)?0:1;
}
