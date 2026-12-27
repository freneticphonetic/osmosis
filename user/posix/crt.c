#include <unistd.h>
#include <string.h>
#include "osmosis/native/abi.h"
extern int main(int,char **);
void _start(const char *arg){
    char buf[OS_ARG_MAX];char *argv[OS_ARG_MAX/2+2];
    size_t n=strlen(arg);if(n>=sizeof buf)_exit(2);
    memcpy(buf,arg,n+1);
    int argc=1;argv[0]=(char *)"program";
    char *p=buf;
    while(*p){while(*p==' '||*p=='\t')p++;if(!*p)break;
        argv[argc++]=p;while(*p&&*p!=' '&&*p!='\t')p++;if(*p)*p++=0;
    }
    argv[argc]=0;_exit(main(argc,argv));
}
