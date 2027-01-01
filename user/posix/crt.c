#include <unistd.h>
#include <string.h>
#include "osmosis/native/abi.h"
extern int main(int,char **);
static char *env_vector[OS_EXEC_ITEMS+1];
char **environ=env_vector;
void _start(const char *arg){
    const struct os_exec_packet *packet=(const struct os_exec_packet *)arg;
    if(packet->magic==OS_EXEC_MAGIC){
        if(!packet->argc||packet->argc>OS_EXEC_ITEMS||packet->envc>OS_EXEC_ITEMS)_exit(2);
        char *exec_argv[OS_EXEC_ITEMS+1];
        for(unsigned i=0;i<packet->argc;i++)exec_argv[i]=(char *)(packet->bytes+packet->argv_offsets[i]);
        exec_argv[packet->argc]=0;
        for(unsigned i=0;i<packet->envc;i++)env_vector[i]=(char *)(packet->bytes+packet->env_offsets[i]);
        env_vector[packet->envc]=0;
        _exit(main((int)packet->argc,exec_argv));
    }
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
