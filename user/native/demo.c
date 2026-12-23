#include "osmosis/native/abi.h"
#include <stdint.h>
static long call(long n,long a,long b,long c){long ret;__asm__ volatile("int $0x80":"=a"(ret):"a"(n),"D"(a),"S"(b),"d"(c):"memory","cc");return ret;}
static void say(const char *s){long n=0;while(s[n])n++;call(OS_WRITE,1,(long)s,n);}
static void quit(int status){call(OS_EXIT,status,0,0);for(;;){}}
static volatile unsigned marker;
void _start(void){
#if TASK_ID == 3
    say("PID 3: probing supervisor-only kernel page\n");
    marker=*(volatile unsigned *)0x100000;
    quit(1);
#else
    marker=TASK_ID*100;
    if(call(OS_GETPID,0,0,0)!=TASK_ID)quit(1);
    if(call(OS_WRITE,1,0x100000,1)!=-14||call(999,0,0,0)!=-38)quit(2);
    if(call(OS_WRITE,1,0x401fffff,2)!=-14)quit(3);
    if(call(OS_OPEN,(long)"/init/hello.txt",0,0)!=3)quit(4);
    if(call(OS_READ,3,0x40000000,1)!=-14)quit(9);
    char buf[32];long n=call(OS_READ,3,(long)buf,sizeof buf);
    if(n!=21||buf[0]!='h'||buf[n-1]!='\n')quit(5);
    if(call(OS_READ,3,(long)buf,1)!=0||call(OS_CLOSE,3,0,0)!=0)quit(6);
    if(call(OS_READ,3,(long)buf,1)!=-9)quit(7);
    say(TASK_ID==1?"PID 1: descriptor and negative syscall tests passed\n":"PID 2: descriptor and negative syscall tests passed\n");
    for(volatile unsigned i=0;i<20000000;i++){}
    call(OS_YIELD,0,0,0);
    if(marker!=TASK_ID*100)quit(8);
    say(TASK_ID==1?"PID 1: private data preserved\n":"PID 2: private data preserved\n");
    quit(0);
#endif
}
