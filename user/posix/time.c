#include <time.h>
#include <errno.h>
#include "osmosis/native/abi.h"
int clock_gettime(int clockid,struct timespec *value){
    if(!value){errno=EFAULT;return -1;}
    if(clockid!=CLOCK_MONOTONIC){errno=ENOSYS;return -1;}
    long ticks;__asm__ volatile("int $0x80":"=a"(ticks):"a"(OS_TICKS),"D"(0),"S"(0),"d"(0):"memory","cc");
    if(ticks<0){errno=(int)-ticks;return -1;}
    value->tv_sec=ticks/100;value->tv_nsec=(ticks%100)*10000000L;return 0;
}
time_t time(time_t *where){(void)where;errno=ENOSYS;return -1;}
