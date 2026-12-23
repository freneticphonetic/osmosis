#ifndef OSMOSIS_FREEBSD_LIBKERN_SHIM_H
#define OSMOSIS_FREEBSD_LIBKERN_SHIM_H
#include <stddef.h>
int memcmp(const void *, const void *, size_t);
size_t strnlen(const char *, size_t);
int strcmp(const char *,const char *);
size_t strlcpy(char *,const char *,size_t);
#endif
