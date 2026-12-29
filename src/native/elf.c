#include "osmosis/native/kernel.h"
#include <sys/libkern.h>
struct eh { unsigned char ident[16];uint16_t type,machine;uint32_t version;uint64_t entry,phoff,shoff;uint32_t flags;uint16_t ehsize,phsize,phnum,shsize,shnum,shstr; };
struct ph {uint32_t type,flags;uint64_t off,va,pa,filesz,memsz,align;};
_Static_assert(sizeof(struct eh)==64,"ELF64 header");
_Static_assert(sizeof(struct ph)==56,"ELF64 program header");
int elf_load(struct space *s,const unsigned char *bytes,size_t size,uintptr_t *entry){
    struct eh e;
    if(size<sizeof e)return 0;
    copy(&e,bytes,sizeof e);
    if(memcmp(e.ident,"\177ELF\2\1\1",7)||e.type!=2||e.machine!=62||e.version!=1||e.ehsize!=sizeof e||e.phsize!=sizeof(struct ph)||!e.phnum||e.phnum>32||e.phoff>size||e.phnum>(size-e.phoff)/sizeof(struct ph))return 0;
    int validentry=0;uintptr_t high=USER_BASE;
    for(unsigned i=0;i<e.phnum;i++){
        struct ph p;copy(&p,bytes+e.phoff+i*sizeof p,sizeof p);
        if(p.type!=1||!p.memsz)continue;
        if(p.filesz>p.memsz||p.off>size||p.filesz>size-p.off||p.va<USER_BASE||p.va>=STACK_GUARD||p.memsz>STACK_GUARD-p.va||(p.flags&3)==3||p.va%PAGE||p.off%PAGE)return 0;
        if(p.va+p.memsz>high)high=p.va+p.memsz;
        uint64_t flags=(p.flags&2?P_WRITE:0)|(p.flags&1?0:P_NX);
        for(uintptr_t v=p.va;v<p.va+p.memsz;v+=PAGE)if(!space_map(s,v,flags))return 0;
        for(uint64_t off=0;off<p.filesz;){size_t n=PAGE-(off%PAGE);if(n>p.filesz-off)n=p.filesz-off;copy((void *)space_address(s,p.va+off),bytes+p.off+off,n);off+=n;}
        if((p.flags&1)&&e.entry>=p.va&&e.entry<p.va+p.memsz)validentry=1;
    }
    if(!validentry)return 0;
    s->heap_base=(high+PAGE-1)&~(PAGE-1);
    s->heap_break=s->heap_base;
    if(s->heap_base>=STACK_GUARD)return 0;
    for(uintptr_t v=STACK_BOTTOM;v<USER_END;v+=PAGE)if(!space_map(s,v,P_NX|P_WRITE))return 0;
    *entry=e.entry;return 1;
}
