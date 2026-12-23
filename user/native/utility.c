#include "lib.h"
void _start(const char *arg){
#if UTIL == 1
    (void)arg;
    char name[OS_PATH_MAX];
    for(long i=0;;i++){
        long n=call(OS_READDIR,i,(long)name,sizeof name);
        if(n<0)quit(1);
        if(!n)break;
        say("/");say(name);say("\n");
    }
#elif UTIL == 2
    if(!*arg){say("usage: cat PATH\n");quit(2);}
    long fd=call(OS_OPEN,(long)arg,0,0);
    if(fd<0){say("cat: open failed ");num(fd);say("\n");quit(1);}
    char b[128];
    for(;;){
        long n=call(OS_READ,fd,(long)b,sizeof b);
        if(n<0)quit(1);
        if(!n)break;
        write_bytes(b,(size_t)n);
    }
    if(call(OS_CLOSE,fd,0,0))quit(1);
#elif UTIL == 3
    say(arg);say("\n");
#elif UTIL == 4
    if(equal(arg,"guard")){
        volatile unsigned char value=*(volatile unsigned char *)0x401fb000;
        (void)value;
    }else if(equal(arg,"nx")){
        volatile unsigned char stack_code=0xc3;
        uintptr_t addr=(uintptr_t)&stack_code;
        __asm__ volatile("jmp *%0"::"r"(addr):"memory");
    }else if(equal(arg,"write")){
        *(volatile unsigned char *)0x40000000=0;
    }else __asm__ volatile("ud2");
    quit(1);
#elif UTIL == 5
    (void)arg;
    if(spawn("/bin/echo","orphan child completed")<=0)quit(1);
#elif UTIL == 6
    (void)arg;
#else
#error unknown utility
#endif
    quit(0);
}
