#include "osmosis/native/kernel.h"
#include <sys/libkern.h>
struct node {const char *name;const unsigned char *data;size_t size;};
#define ARCHIVE_MAX_NODES 64
static struct node nodes[ARCHIVE_MAX_NODES];
static unsigned count;
extern unsigned char archive_start[],archive_end[];
int archive_init(void){
    const unsigned char *base=archive_start;
    size_t size=(size_t)(archive_end-archive_start),off=0;
    count=0;
    while(size-off>=68){
        const unsigned char *p=base+off;
        uint32_t n;copy(&n,p+64,4);off+=68;
        if(!p[0]&&!n)return off==size;
        size_t len=strnlen((const char *)p,64);
        if(!len||len==64||count==ARCHIVE_MAX_NODES||n>size-off)return 0;
        size_t aligned=((size_t)n+3)&~3ULL;
        if(aligned>size-off)return 0;
        for(unsigned i=0;i<count;i++)if(strnlen(nodes[i].name,64)==len&&!memcmp(nodes[i].name,p,len))return 0;
        nodes[count++]=(struct node){(const char *)p,base+off,n};
        off+=aligned;
    }
    return 0;
}
int archive_find(const char *path,const unsigned char **data,size_t *size){
    size_t len=strnlen(path,64);
    if(!len||len==64)return 0;
    for(unsigned i=0;i<count;i++)if(strnlen(nodes[i].name,64)==len&&!memcmp(nodes[i].name,path,len)){
        *data=nodes[i].data;*size=nodes[i].size;return 1;
    }
    return 0;
}

int archive_name(unsigned i,const char **name){
    if(i>=count)return 0;
    *name=nodes[i].name;return 1;
}
