#include "osmosis/native/kernel.h"

/* Page-backed arenas, 16-byte payload alignment; kernel is single-core with
 * interrupts masked while executing allocator calls. Empty arenas return to PMM. */
#define ALIGN 16UL
#define MAX_ALLOC (1024UL*1024UL)
struct block {size_t size;struct block *next,*prev;unsigned used; } __attribute__((aligned(16)));
struct arena {struct arena *next;size_t pages;struct block *first;} __attribute__((aligned(16)));
static struct arena *arenas;
static void heap_fail(void){print("heap invariant violation\n");stop(0);}
static size_t aligned(size_t n){return (n+ALIGN-1)&~(ALIGN-1);}
void *kalloc(size_t n){
    if(!n||n>MAX_ALLOC)return NULL;
    n=aligned(n);
    struct block *b=NULL;
    for(struct arena *a=arenas;a&&!b;a=a->next)
        for(struct block *q=a->first;q;q=q->next)
            if(!q->used&&q->size>=n){b=q;break;}
    if(!b){
        size_t pages=(sizeof(struct arena)+sizeof(struct block)+n+PAGE-1)/PAGE;
        struct arena *a=(void *)alloc_pages(pages);
        if(!a)return NULL;
        a->pages=pages;a->next=arenas;arenas=a;
        b=(void *)(a+1);a->first=b;
        b->size=pages*PAGE-sizeof *a-sizeof *b;
    }
    if(b->size>=n+sizeof *b+ALIGN){
        struct block *r=(void *)((char *)(b+1)+n);
        *r=(struct block){.size=b->size-n-sizeof *r,.next=b->next,.prev=b};
        if(r->next)r->next->prev=r;
        b->next=r;b->size=n;
    }
    b->used=1;
    return zero(b+1,b->size);
}
static void merge(struct block *b){
    struct block *r=b->next;
    if(!r||r->used)return;
    b->size+=sizeof *r+r->size;b->next=r->next;
    if(b->next)b->next->prev=b;
}
void kfree(void *p){
    if(!p)return;
    for(struct arena **link=&arenas;*link;link=&(*link)->next){
        struct arena *a=*link;
        for(struct block *b=a->first;b;b=b->next){
            if((void *)(b+1)!=p)continue;
            if(!b->used)heap_fail();
            zero(p,b->size);b->used=0;merge(b);
            if(b->prev&&!b->prev->used){b=b->prev;merge(b);}
            if(b==a->first&&!b->next){
                size_t pages=a->pages;
                *link=a->next;
                free_pages((uintptr_t)a,pages);
            }
            return;
        }
    }
    heap_fail();
}
void heap_selftest(void){
    size_t before=free_count();
    unsigned char *a=kalloc(17),*b=kalloc(129);
    if(!a||!b||((uintptr_t)a%16)||((uintptr_t)b%16))heap_fail();
    a[16]=7;b[128]=9;
    if(a[16]!=7||b[128]!=9)heap_fail();
    kfree(b);unsigned char *reuse=kalloc(64);
    if(reuse!=b||reuse[0]||reuse[63])heap_fail();
    unsigned char *large=kalloc(9000);
    if(!large||((uintptr_t)large%16))heap_fail();
    large[8999]=11;if(large[8999]!=11)heap_fail();
    kfree(a);kfree(reuse);kfree(large);
    if(free_count()!=before||arenas||kalloc(0)||kalloc(MAX_ALLOC+1))heap_fail();
    print("heap: aligned allocation, split/coalesce, multipage and reclaim PASS\n");
}
