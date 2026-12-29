#include <string.h>
#include <stdlib.h>
#include <unistd.h>
int strncmp(const char *a,const char *b,size_t n){for(size_t i=0;i<n;i++){unsigned char x=(unsigned char)a[i],y=(unsigned char)b[i];if(x!=y)return (int)x-(int)y;if(!x)return 0;}return 0;}
char *strcpy(char *a,const char *b){char *r=a;while((*a++=*b++));return r;}
char *strncpy(char *a,const char *b,size_t n){char *r=a;size_t i=0;for(;i<n&&b[i];i++)a[i]=b[i];for(;i<n;i++)a[i]=0;return r;}
char *strcat(char *a,const char *b){strcpy(a+strlen(a),b);return a;}
char *strchr(const char *s,int c){do{if((unsigned char)*s==(unsigned char)c)return (char *)s;}while(*s++);return 0;}
char *strrchr(const char *s,int c){const char *p=0;do{if((unsigned char)*s==(unsigned char)c)p=s;}while(*s++);return (char *)p;}
char *strstr(const char *s,const char *needle){size_t n=strlen(needle);if(!n)return (char *)s;for(;*s;s++)if(!strncmp(s,needle,n))return (char *)s;return NULL;}
char *strdup(const char *s){size_t n=strlen(s)+1;char *p=malloc(n);if(p)memcpy(p,s,n);return p;}
long strtol(const char *s,char **end,int base){
    const char *p=s;while(*p==' '||*p=='\t'||*p=='\n')p++;
    int neg=0;if(*p=='+'||*p=='-')neg=*p++=='-';
    if(base==0)base=(*p=='0'&&(p[1]=='x'||p[1]=='X'))?16:(*p=='0'?8:10);
    if(base==16&&*p=='0'&&(p[1]=='x'||p[1]=='X'))p+=2;
    const char *first=p;unsigned long v=0;
    while(*p){int d=(*p>='0'&&*p<='9')?*p-'0':(*p>='a'&&*p<='z')?*p-'a'+10:(*p>='A'&&*p<='Z')?*p-'A'+10:99;
        if(d>=base){break;}
        v=v*(unsigned)base+(unsigned)d;
        p++;
    }
    if(end)*end=(char *)(p==first?s:p);
    return neg?-(long)v:(long)v;
}
int atoi(const char *s){return (int)strtol(s,NULL,10);}
_Noreturn void exit(int code){_exit(code);}
