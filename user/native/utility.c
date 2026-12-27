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
#elif UTIL == 7
    (void)arg;
    say("OS/mosis native x86-64\n");
#elif UTIL == 8
    (void)arg;
    num(call(OS_GETPID,0,0,0));say("\n");
#elif UTIL == 9
    if(!*arg){say("usage: wc PATH\n");quit(2);}
    long fd=call(OS_OPEN,(long)arg,0,0);
    if(fd<0){say("wc: open failed ");num(fd);say("\n");quit(1);}
    unsigned long lines=0,words=0,bytes=0;int inside=0;
    char b[128];
    for(;;){
        long n=call(OS_READ,fd,(long)b,sizeof b);
        if(n<0){call(OS_CLOSE,fd,0,0);quit(1);}
        if(!n)break;
        bytes+=(unsigned long)n;
        for(long i=0;i<n;i++){
            char c=b[i];if(c=='\n')lines++;
            if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f')inside=0;
            else if(!inside){words++;inside=1;}
        }
    }
    if(call(OS_CLOSE,fd,0,0))quit(1);
    num((long)lines);say(" ");num((long)words);say(" ");num((long)bytes);say("\n");
#elif UTIL == 10
    (void)arg;
    long ticks=call(OS_TICKS,0,0,0);
    num(ticks);say(" ticks (approximately ");num(ticks/100);say(" seconds)\n");
#else
#error unknown utility
#endif
    quit(0);
}
