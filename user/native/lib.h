#ifndef OSMOSIS_USER_LIB_H
#define OSMOSIS_USER_LIB_H
#include "osmosis/native/abi.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/libkern.h>
static inline long call(long n,long a,long b,long c){
    long ret;__asm__ volatile("int $0x80":"=a"(ret):"a"(n),"D"(a),"S"(b),"d"(c):"memory","cc");return ret;
}
static inline size_t length(const char *s){size_t n=0;while(s[n])n++;return n;}
static inline int equal(const char *a,const char *b){return strcmp(a,b)==0;}
static inline void write_bytes(const char *s,size_t n){call(OS_WRITE,1,(long)s,n);}
static inline void say(const char *s){write_bytes(s,length(s));}
static inline void num(long x){
    char digits[24];unsigned n=0;unsigned long v;
    if(x<0){say("-");v=0-(unsigned long)x;}else v=(unsigned long)x;
    do{digits[n++]=(char)('0'+v%10);v/=10;}while(v);
    while(n)write_bytes(&digits[--n],1);
}
static inline _Noreturn void quit(int status){call(OS_EXIT,status,0,0);for(;;){}}
static inline long spawn(const char *path,const char *arg){return call(OS_SPAWN,(long)path,(long)arg,0);}
static inline long waitpid(long pid){return call(OS_WAIT,pid,0,0);}
#endif
