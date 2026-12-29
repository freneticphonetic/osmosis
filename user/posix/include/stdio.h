#ifndef OSMOSIS_STDIO_H
#define OSMOSIS_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#define EOF (-1)
#define BUFSIZ 512
typedef struct os_file FILE;
extern FILE *stdin,*stdout,*stderr;
FILE *fopen(const char *,const char *);
FILE *fdopen(int,const char *);
int fclose(FILE *);
size_t fread(void *,size_t,size_t,FILE *);
size_t fwrite(const void *,size_t,size_t,FILE *);
int fgetc(FILE *);
int getchar(void);
int fputc(int,FILE *);
int putchar(int);
int ungetc(int,FILE *);
char *fgets(char *,int,FILE *);
int fputs(const char *,FILE *);
int puts(const char *);
int fflush(FILE *);
int feof(FILE *);
int ferror(FILE *);
void clearerr(FILE *);
int fileno(FILE *);
int fseek(FILE *,long,int);
long ftell(FILE *);
void rewind(FILE *);
int printf(const char *,...);
int fprintf(FILE *,const char *,...);
int vfprintf(FILE *,const char *,va_list);
int snprintf(char *,size_t,const char *,...);
int vsnprintf(char *,size_t,const char *,va_list);
void perror(const char *);
#endif
