#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
struct block {size_t bytes;struct block *next;unsigned free,reserved;uintptr_t padding;};
_Static_assert(sizeof(struct block)%16==0,"allocator header alignment");
static struct block *head;
static size_t align16(size_t n){return (n+15)&~(size_t)15;}
static void split(struct block *b,size_t need){
    if(b->bytes<need+sizeof *b+16)return;
    struct block *next=(void *)((char *)(b+1)+need);
    next->bytes=b->bytes-need-sizeof *b;next->next=b->next;next->free=1;next->reserved=0;
    b->bytes=need;b->next=next;
}
void *malloc(size_t size){
    if(!size)size=1;
    if(size>(size_t)-1-4096){errno=ENOMEM;return NULL;}
    size_t need=align16(size);
    if(!need){errno=ENOMEM;return NULL;}
    for(struct block *b=head;b;b=b->next)if(b->free&&b->bytes>=need){
        split(b,need);b->free=0;return b+1;
    }
    size_t chunk=(need+sizeof(struct block)+4095)&~(size_t)4095;
    if(chunk<need||chunk>(size_t)0x7fffffff){errno=ENOMEM;return NULL;}
    struct block *b=sbrk((intptr_t)chunk);
    if(b==(void *)-1)return NULL;
    b->bytes=chunk-sizeof *b;b->next=NULL;b->free=1;b->reserved=0;
    if(!head)head=b;else{
        struct block *p=head;while(p->next)p=p->next;p->next=b;
    }
    split(b,need);b->free=0;return b+1;
}
void free(void *ptr){
    if(!ptr)return;
    struct block *b=(struct block *)ptr-1;
    b->free=1;
    for(struct block *p=head;p&&p->next;){
        if(p->free&&p->next->free&&(char *)(p+1)+p->bytes==(char *)p->next){
            p->bytes+=sizeof *p+p->next->bytes;p->next=p->next->next;
        }else p=p->next;
    }
}
void *calloc(size_t n,size_t size){
    if(size&&n>(size_t)-1/size){errno=ENOMEM;return NULL;}
    size_t total=n*size;void *p=malloc(total);
    if(p){memset(p,0,total);}
    return p;
}
void *realloc(void *p,size_t size){
    if(!p)return malloc(size);
    if(!size){free(p);return NULL;}
    struct block *b=(struct block *)p-1;
    if(b->bytes>=size)return p;
    void *q=malloc(size);if(!q)return NULL;
    memcpy(q,p,b->bytes);free(p);return q;
}
