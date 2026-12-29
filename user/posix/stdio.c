#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdint.h>
struct os_file {int fd,owned,error,eof,ungot;};
static FILE standard[3]={{0,0,0,0,-1},{1,0,0,0,-1},{2,0,0,0,-1}};
FILE *stdin=&standard[0],*stdout=&standard[1],*stderr=&standard[2];
FILE *fdopen(int fd,const char *mode){
    if(fd<0||!mode){errno=EINVAL;return NULL;}
    FILE *f=malloc(sizeof *f);if(!f)return NULL;
    *f=(FILE){fd,1,0,0,-1};return f;
}
FILE *fopen(const char *path,const char *mode){
    if(!path||!mode||!*mode){errno=EINVAL;return NULL;}
    int flags=0;
    if(*mode=='r')flags=O_RDONLY;
    else if(*mode=='w')flags=O_WRONLY|O_CREAT|O_TRUNC;
    else if(*mode=='a')flags=O_WRONLY|O_CREAT|O_APPEND;
    else{errno=EINVAL;return NULL;}
    if(mode[1]=='+')flags=(flags&~3)|O_RDWR;
    int fd=open(path,flags,0666);
    if(fd<0)return NULL;
    FILE *f=fdopen(fd,mode);
    if(!f){close(fd);return NULL;}
    return f;
}
int fclose(FILE *f){
    if(!f){errno=EINVAL;return EOF;}
    if(!f->owned)return 0;
    int r=close(f->fd);free(f);return r?EOF:0;
}
size_t fread(void *ptr,size_t size,size_t count,FILE *f){
    if(!f||(!ptr&&size&&count)){errno=EINVAL;return 0;}
    if(!size||!count)return 0;
    if(count>(size_t)-1/size){errno=EINVAL;f->error=1;return 0;}
    size_t total=size*count,done=0;
    if(f->ungot>=0){((unsigned char *)ptr)[done++]=(unsigned char)f->ungot;f->ungot=-1;}
    while(done<total){
        ssize_t r=read(f->fd,(char *)ptr+done,total-done);
        if(r<0){f->error=1;break;}
        if(!r){f->eof=1;break;}
        done+=(size_t)r;
    }
    return done/size;
}
size_t fwrite(const void *ptr,size_t size,size_t count,FILE *f){
    if(!f||(!ptr&&size&&count)){errno=EINVAL;return 0;}
    if(!size||!count)return 0;
    if(count>(size_t)-1/size){errno=EINVAL;f->error=1;return 0;}
    size_t total=size*count,done=0;
    while(done<total){
        ssize_t n=write(f->fd,(const char *)ptr+done,total-done);
        if(n<=0){f->error=1;break;}
        done+=(size_t)n;
    }
    return done/size;
}
int fgetc(FILE *f){
    if(!f)return EOF;
    if(f->ungot>=0){int c=f->ungot;f->ungot=-1;return c;}
    unsigned char c;ssize_t n=read(f->fd,&c,1);
    if(n==1)return c;
    if(n<0){f->error=1;}else{f->eof=1;}
    return EOF;
}
int getchar(void){return fgetc(stdin);}
int fputc(int c,FILE *f){
    if(!f)return EOF;
    unsigned char b=(unsigned char)c;
    if(write(f->fd,&b,1)!=1){f->error=1;return EOF;}
    return b;
}
int putchar(int c){return fputc(c,stdout);}
int ungetc(int c,FILE *f){
    if(!f||c==EOF||f->ungot>=0)return EOF;
    f->ungot=(unsigned char)c;f->eof=0;return f->ungot;
}
char *fgets(char *s,int cap,FILE *f){
    if(!s||cap<=0||!f)return NULL;
    int i=0;
    while(i+1<cap){int c=fgetc(f);if(c==EOF)break;s[i++]=(char)c;if(c=='\n')break;}
    if(!i)return NULL;
    s[i]=0;return s;
}
int fputs(const char *s,FILE *f){size_t n=strlen(s);return fwrite(s,1,n,f)==n?0:EOF;}
int puts(const char *s){return fputs(s,stdout)==EOF||fputc('\n',stdout)==EOF?EOF:0;}
int fflush(FILE *f){(void)f;return 0;}
int feof(FILE *f){return f?f->eof:0;}
int ferror(FILE *f){return f?f->error:0;}
void clearerr(FILE *f){if(f){f->error=f->eof=0;}}
int fileno(FILE *f){if(!f){errno=EINVAL;return -1;}return f->fd;}
int fseek(FILE *f,long pos,int origin){if(!f)return -1;long v=lseek(f->fd,pos,origin);if(v<0){f->error=1;return -1;}f->eof=0;f->ungot=-1;return 0;}
long ftell(FILE *f){return f?lseek(f->fd,0,SEEK_CUR):-1;}
void rewind(FILE *f){if(f){fseek(f,0,SEEK_SET);clearerr(f);}}
struct sink {FILE *file;char *text;size_t cap,len;int failed;};
static void emit(struct sink *out,char c){
    if(out->file){if(fputc(c,out->file)==EOF)out->failed=1;}
    else if(out->cap&&out->len+1<out->cap)out->text[out->len]=c;
    out->len++;
}
static void string_out(struct sink *out,const char *s,int count){
    if(!s)s="(null)";
    for(int i=0;s[i]&&(count<0||i<count);i++)emit(out,s[i]);
}
static void number_out(struct sink *out,unsigned long long v,unsigned base,int caps,int negative,int width,int zero){
    char digits[70];int n=0;
    do{unsigned d=(unsigned)(v%base);digits[n++]=(char)(d<10?'0'+d:(caps?'A':'a')+d-10);v/=base;}while(v);
    int total=n+(negative?1:0);
    if(negative&&zero)emit(out,'-');
    while(total<width){emit(out,zero?'0':' ');total++;}
    if(negative&&!zero)emit(out,'-');
    while(n)emit(out,digits[--n]);
}
static int vformat(struct sink *out,const char *fmt,va_list ap){
    for(const char *p=fmt;*p;p++){
        if(*p!='%'){emit(out,*p);continue;}
        p++;if(!*p)break;if(*p=='%'){emit(out,'%');continue;}
        int zero=0,width=0,length=0,precision=-1;
        if(*p=='0'){zero=1;p++;}
        while(*p>='0'&&*p<='9'){width=width*10+*p-'0';if(width>10000)width=10000;p++;}
        if(*p=='.'){p++;precision=0;while(*p>='0'&&*p<='9'){precision=precision*10+*p-'0';if(precision>10000)precision=10000;p++;}}
        if(*p=='l'){length=1;p++;if(*p=='l'){length=2;p++;}}
        else if(*p=='z'){length=3;p++;}
        if(*p=='s'){string_out(out,va_arg(ap,const char *),precision);}
        else if(*p=='c'){emit(out,(char)va_arg(ap,int));}
        else if(*p=='d'||*p=='i'){
            long long v=length==2?va_arg(ap,long long):length?va_arg(ap,long):va_arg(ap,int);
            unsigned long long abs=v<0?0-(unsigned long long)v:(unsigned long long)v;
            number_out(out,abs,10,0,v<0,width,zero);
        }else if(*p=='u'||*p=='x'||*p=='X'||*p=='o'||*p=='p'){
            unsigned long long v=*p=='p'?(uintptr_t)va_arg(ap,void *):length==2?va_arg(ap,unsigned long long):length?va_arg(ap,unsigned long):va_arg(ap,unsigned);
            unsigned base=(*p=='x'||*p=='X'||*p=='p')?16:(*p=='o'?8:10);
            if(*p=='p'){emit(out,'0');emit(out,'x');}
            number_out(out,v,base,*p=='X',0,width,zero);
        }else{emit(out,'%');emit(out,*p);}
    }
    if(!out->file&&out->cap){size_t i=out->len<out->cap?out->len:out->cap-1;out->text[i]=0;}
    return out->failed?-1:(int)out->len;
}
int vfprintf(FILE *f,const char *fmt,va_list args){
    struct sink out={.file=f};va_list ap;va_copy(ap,args);int n=vformat(&out,fmt,ap);va_end(ap);return n;
}
int vsnprintf(char *s,size_t n,const char *fmt,va_list args){
    if(!fmt||(!s&&n)){errno=EINVAL;return -1;}
    struct sink out={.text=s,.cap=n};va_list ap;va_copy(ap,args);int r=vformat(&out,fmt,ap);va_end(ap);return r;
}
int fprintf(FILE *f,const char *fmt,...){va_list ap;va_start(ap,fmt);int n=vfprintf(f,fmt,ap);va_end(ap);return n;}
int printf(const char *fmt,...){va_list ap;va_start(ap,fmt);int n=vfprintf(stdout,fmt,ap);va_end(ap);return n;}
int snprintf(char *s,size_t n,const char *fmt,...){va_list ap;va_start(ap,fmt);int r=vsnprintf(s,n,fmt,ap);va_end(ap);return r;}
void perror(const char *context){if(context&&*context){fputs(context,stderr);fputs(": ",stderr);}fprintf(stderr,"errno %d\n",errno);}
