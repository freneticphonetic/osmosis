#include "lib.h"
static void require(int ok,const char *name){if(!ok){say("SELFTEST FAIL: ");say(name);say("\n");quit(1);}}
void _start(const char *arg){
    (void)arg;
    require(spawn("/bin/no-such-file","")==-2,"missing image");
    require(spawn("/init/hello.txt","")==-8,"invalid ELF");
    require(spawn("/test/bad-elf","")==-8,"partial ELF rollback");
    require(call(OS_SPAWN,0x100000,0,0)==-14,"invalid spawn pointer");
    require(waitpid(1)==-10,"non-child wait");
    require(call(OS_READDIR,0,0x100000,64)==-14,"invalid listing pointer");
    long fds[OS_FD_MAX-3];
    for(unsigned i=0;i<OS_FD_MAX-3;i++){
        fds[i]=call(OS_OPEN,(long)"/init/hello.txt",0,0);
        require(fds[i]==(long)(i+3),"FD allocation");
    }
    require(call(OS_OPEN,(long)"/init/hello.txt",0,0)==-24,"FD exhaustion");
    char byte;
    long end=call(OS_SEEK,fds[0],0,2);
    require(end>0,"seek end");
    require(call(OS_READ,fds[0],(long)&byte,1)==0,"seek EOF");
    require(call(OS_SEEK,fds[0],-1,1)==end-1,"seek relative");
    require(call(OS_READ,fds[0],(long)&byte,1)==1&&byte=='\n',"seek last byte");
    require(call(OS_SEEK,fds[0],1,2)==-22,"seek past EOF");
    require(call(OS_SEEK,fds[0],(-9223372036854775807L-1),1)==-22,"seek signed overflow");
    require(call(OS_SEEK,fds[0],0,3)==-22,"seek invalid origin");
    require(call(OS_SEEK,0,0,0)==-9,"seek console");
    require(call(OS_SEEK,fds[0],0,0)==0,"seek start");
    require(call(OS_READ,fds[0],(long)&byte,1)==1&&byte=='h',"seek first byte");
    require(call(OS_READ,fds[1],(long)&byte,1)==1&&byte=='h',"seek independent descriptor");
    long before=call(OS_TICKS,0,0,0);
    call(OS_YIELD,0,0,0);
    require(call(OS_TICKS,0,0,0)>=before,"monotonic ticks");
    say("seek and timer ABI PASS\n");
    for(unsigned i=0;i<OS_FD_MAX-3;i++)require(call(OS_CLOSE,fds[i],0,0)==0,"FD close");
    long a=spawn("/bin/task1",""),b=spawn("/bin/task2",""),c=spawn("/bin/task3","");
    require(a>0&&b>0&&c>0&&a!=b&&b!=c,"independent PIDs");
    require(waitpid(a)==0,"task1 exit");require(waitpid(b)==0,"task2 exit");
    require(waitpid(c)==142,"page fault exit");require(waitpid(c)==-10,"double wait");
    long d=spawn("/bin/trap","");require(d>0&&waitpid(d)==134,"illegal instruction exit");
    d=spawn("/bin/trap","guard");require(d>0&&waitpid(d)==142,"guard page fault");
    d=spawn("/bin/trap","nx");require(d>0&&waitpid(d)==142,"NX stack fault");
    d=spawn("/bin/trap","write");require(d>0&&waitpid(d)==142,"read-only text fault");
    long children[16];unsigned count=0;
    for(;count<16;count++){
        long pid=spawn("/bin/quiet","");
        if(pid==-11)break;
        require(pid>0,"child slot allocation");children[count]=pid;
    }
    require(count>=13&&count<16,"task table exhaustion");
    for(unsigned i=0;i<count;i++)require(waitpid(children[i])==0,"reap full task table");
    say("task table exhaustion and reuse PASS\n");
    long orphan=spawn("/bin/orphan","");require(orphan>0&&waitpid(orphan)==0,"orphan parent");
    say("SELFTEST PASS: spawn wait fault recovery descriptors\n");quit(0);
}
