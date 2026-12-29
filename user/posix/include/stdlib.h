#ifndef OSMOSIS_STDLIB_H
#define OSMOSIS_STDLIB_H
#include <stddef.h>
void *malloc(size_t);
void free(void *);
void *calloc(size_t,size_t);
void *realloc(void *,size_t);
long strtol(const char *,char **,int);
int atoi(const char *);
_Noreturn void exit(int);
#endif
