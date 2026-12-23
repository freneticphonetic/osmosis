#include "lib.h"
static volatile unsigned marker;
void _start(const char *arg){
    (void)arg;
#if TASK_ID == 3
    say("probing supervisor-only kernel page\n");
    marker=*(volatile unsigned *)0x100000;
    quit(1);
#else
    marker=TASK_ID*100;
    long own_pid=call(OS_GETPID,0,0,0);
    if(own_pid<=1)quit(1);
    if(call(OS_WRITE,1,0x100000,1)!=-14||call(999,0,0,0)!=-38)quit(2);
    if(call(OS_WRITE,1,0x401fffff,2)!=-14)quit(3);
    long fd=call(OS_OPEN,(long)"/init/hello.txt",0,0);
    long fd2=call(OS_OPEN,(long)"/init/hello.txt",0,0);
    if(fd!=3||fd2!=4)quit(4);
    if(call(OS_READ,fd,0x40000000,1)!=-14)quit(9);
    char buf[32];long n=call(OS_READ,fd,(long)buf,sizeof buf);
    if(n!=21||buf[0]!='h'||buf[n-1]!='\n')quit(5);
    if(call(OS_READ,fd2,(long)buf,1)!=1||buf[0]!='h')quit(10);
    if(call(OS_READ,fd,(long)buf,1)!=0||call(OS_CLOSE,fd,0,0)!=0||call(OS_CLOSE,fd2,0,0)!=0)quit(6);
    if(call(OS_READ,fd,(long)buf,1)!=-9)quit(7);
    say(TASK_ID==1?"task1 descriptor and negative syscall tests passed\n":"task2 descriptor and negative syscall tests passed\n");
    for(volatile unsigned i=0;i<20000000;i++){}
    call(OS_YIELD,0,0,0);
    if(marker!=TASK_ID*100)quit(8);
    say(TASK_ID==1?"task1 private data preserved\n":"task2 private data preserved\n");
    quit(0);
#endif
}
