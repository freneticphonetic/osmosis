#ifndef OSMOSIS_STAT_H
#define OSMOSIS_STAT_H
#include <sys/types.h>
#include <stdint.h>
struct stat {uint64_t st_size;uint32_t st_mode,st_nlink;};
#define S_IFMT 0170000
#define S_IFREG 0100000
#define S_IFDIR 0040000
#define S_IFCHR 0020000
#define S_ISREG(m) (((m)&S_IFMT)==S_IFREG)
#define S_ISDIR(m) (((m)&S_IFMT)==S_IFDIR)
#define S_ISCHR(m) (((m)&S_IFMT)==S_IFCHR)
int stat(const char *,struct stat *);
int fstat(int,struct stat *);
#endif
