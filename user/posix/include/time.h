#ifndef OSMOSIS_TIME_H
#define OSMOSIS_TIME_H
#include <sys/types.h>
typedef long time_t;
struct timespec {time_t tv_sec;long tv_nsec;};
#define CLOCK_MONOTONIC 1
#define CLOCK_REALTIME 0
int clock_gettime(int,struct timespec *);
time_t time(time_t *);
#endif
