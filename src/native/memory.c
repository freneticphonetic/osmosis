#include "osmosis/native/kernel.h"
#include "osmosis/arch/i386/multiboot.h"
#define LIMIT (1ULL<<30)
#define FRAMES (LIMIT/PAGE)
static uint8_t states[FRAMES]; /* 0 reserved, 1 free, 2 allocated */
static size_t available;
extern char _kernel64_end[];
static uint64_t endpoint(uint64_t a,uint64_t b){return b>UINT64_MAX-a?UINT64_MAX:a+b;}
static void region(uint64_t base,uint64_t length,int usable){
    uint64_t end=endpoint(base,length);
    if(!length||base>=LIMIT)return;
    if(end>LIMIT)end=LIMIT;
    uint64_t first=usable?(base+PAGE-1)/PAGE:base/PAGE;
    uint64_t last=usable?end/PAGE:(end+PAGE-1)/PAGE;
    for(uint64_t i=first;i<last;i++)states[i]=usable?1:0;
}
void memory_init(uint32_t magic,uint32_t addr){
    print("boot magic ");hex(magic);print(" info ");hex(addr);print("\n");
    if(magic!=MULTIBOOT_BOOTLOADER_MAGIC||addr>LIMIT-sizeof(struct multiboot_info))stop(0);
    const struct multiboot_info *m=(void *)(uintptr_t)addr;
    print("map flags ");hex(m->flags);print(" map ");hex(m->mmap_addr);print(" length ");number(m->mmap_length);print("\n");
    if(!(m->flags&MULTIBOOT_INFO_MEM_MAP)||m->mmap_addr>=LIMIT||m->mmap_length>LIMIT-m->mmap_addr)stop(0);
    for(int pass=0;pass<2;pass++){
        uint32_t off=0;
        while(off<m->mmap_length){
            if(m->mmap_length-off<sizeof(struct multiboot_mmap_entry))stop(0);
            const struct multiboot_mmap_entry *e=(void *)(uintptr_t)(m->mmap_addr+off);
            if(e->size<20||e->size>m->mmap_length-off-4)stop(0);
            if((e->type==1)==(pass==0))region(e->addr,e->len,pass==0);
            off+=e->size+4;
        }
    }
    region(0,(uintptr_t)_kernel64_end,0);
    region(addr,sizeof *m,0);region(m->mmap_addr,m->mmap_length,0);
    if((m->flags&8)&&m->mods_count)stop(0); /* modules not supported by this boot path */
    for(size_t i=0;i<FRAMES;i++)if(states[i]==1)available++;
    print("PMM64 free pages: ");number(available);print("\n");
}
uintptr_t alloc_pages(size_t n){
    if(!n||n>available)return 0;
    size_t run=0;
    for(size_t i=0;i<FRAMES;i++){
        if(states[i]!=1){run=0;continue;}
        if(++run==n){
            size_t first=i+1-n;
            for(size_t j=first;j<=i;j++)states[j]=2;
            available-=n;
            zero((void *)(first*PAGE),n*PAGE);
            return first*PAGE;
        }
    }
    return 0;
}
void free_pages(uintptr_t p,size_t n){
    if(!n||p%PAGE||p>=LIMIT||n>(LIMIT-p)/PAGE){print("invalid page release\n");stop(0);}
    for(size_t i=0;i<n;i++)if(states[p/PAGE+i]!=2){print("invalid page release\n");stop(0);}
    zero((void *)p,n*PAGE);
    for(size_t i=0;i<n;i++)states[p/PAGE+i]=1;
    available+=n;
}
uintptr_t alloc_page(void){return alloc_pages(1);}
void free_page(uintptr_t p){free_pages(p,1);}
size_t free_count(void){return available;}
int space_init(struct space *s){
    zero(s,sizeof *s);
    if(!(s->root=alloc_page())||!(s->pdpt=alloc_page())||!(s->pd=alloc_page())||!(s->pt=alloc_page())){space_destroy(s);return 0;}
    ((uint64_t *)s->root)[0]=s->pdpt|7;
    ((uint64_t *)s->pdpt)[0]=(uintptr_t)boot_pd|3;
    ((uint64_t *)s->pdpt)[1]=s->pd|7;
    ((uint64_t *)s->pd)[0]=s->pt|7;
    return 1;
}
void space_destroy(struct space *s){
    if(s->pt){uint64_t *pt=(void *)s->pt;for(unsigned i=0;i<512;i++)if(pt[i]&1)free_page(pt[i]&P_ADDR);free_page(s->pt);}
    if(s->pd)free_page(s->pd);
    if(s->pdpt)free_page(s->pdpt);
    if(s->root)free_page(s->root);
    zero(s,sizeof *s);
}
int space_map(struct space *s,uintptr_t va,uint64_t flags){
    if(va<USER_BASE||va>=USER_END||va%PAGE)return 0;
    uint64_t *entry=&((uint64_t *)s->pt)[(va-USER_BASE)/PAGE];
    if(*entry&1)return 0;
    uintptr_t p=alloc_page();if(!p)return 0;
    *entry=p|P_PRESENT|P_USER|flags;return 1;
}
uintptr_t space_address(struct space *s,uintptr_t v){
    if(v<USER_BASE||v>=USER_END)return 0;
    uint64_t p=((uint64_t *)s->pt)[(v-USER_BASE)/PAGE];
    return (p&1)?(p&P_ADDR)+(v%PAGE):0;
}
int user_range(struct space *s,uintptr_t p,size_t n,int write){
    if(!n)return 1;
    if(p<USER_BASE||p>=USER_END||n>USER_END-p)return 0;
    uintptr_t end=p+n-1;
    for(uintptr_t v=p&~(PAGE-1);v<=end;v+=PAGE){
        uint64_t e=((uint64_t *)s->pt)[(v-USER_BASE)/PAGE];
        if((e&5)!=5||(write&&!(e&2)))return 0;
    }return 1;
}

/* Clone only present user pages. Source and destination frames are accessible
 * through the supervisor's physical identity map. The child never aliases a
 * writable parent frame. */
int space_clone(struct space *dst,const struct space *src){
    if(!space_init(dst))return 0;
    uint64_t *pt=(uint64_t *)src->pt;
    for(unsigned i=0;i<512;i++){
        uint64_t e=pt[i];
        if(!(e&P_PRESENT))continue;
        uintptr_t va=USER_BASE+(uintptr_t)i*PAGE;
        if(!space_map(dst,va,e&(P_WRITE|P_NX))){space_destroy(dst);return 0;}
        copy((void *)space_address(dst,va),(const void *)(e&P_ADDR),PAGE);
    }
    dst->heap_base=src->heap_base;dst->heap_break=src->heap_break;
    return 1;
}
long space_sbrk(struct space *s,long increment){
    uintptr_t old=s->heap_break,base=s->heap_base;
    if(old<base||old>STACK_GUARD)return -22;
    if(increment<0){uint64_t v=0-(uint64_t)increment;if(v>old-base)return -22;}
    else if((uint64_t)increment>STACK_GUARD-old)return -12;
    uintptr_t next=old+(uintptr_t)increment;
    uintptr_t first=(old+PAGE-1)&~(PAGE-1);
    uintptr_t last=(next+PAGE-1)&~(PAGE-1);
    if(last>first){
        uintptr_t v=first;
        for(;v<last;v+=PAGE){
            if(!space_map(s,v,P_WRITE|P_NX)){
                uint64_t *pt=(uint64_t *)s->pt;
                for(uintptr_t undo=first;undo<v;undo+=PAGE){
                    uint64_t *e=&pt[(undo-USER_BASE)/PAGE];
                    free_page(*e&P_ADDR);*e=0;
                }
                return -12;
            }
        }
    }else if(last<first){
        uint64_t *pt=(uint64_t *)s->pt;
        for(uintptr_t v=last;v<first;v+=PAGE){
            uint64_t *e=&pt[(v-USER_BASE)/PAGE];
            if(*e&P_PRESENT){free_page(*e&P_ADDR);*e=0;}
        }
        /* Invalidate stale TLB entries in the address space currently running. */
        for(uintptr_t v=last;v<first;v+=PAGE)__asm__ volatile("invlpg (%0)"::"r"(v):"memory");
    }
    s->heap_break=next;return (long)old;
}
