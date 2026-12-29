#ifndef OSMOSIS_NATIVE_KERNEL_H
#define OSMOSIS_NATIVE_KERNEL_H
#include <stddef.h>
#include <stdint.h>
#define PAGE 4096ULL
#define USER_BASE 0x40000000ULL
#define USER_END  (USER_BASE + 0x200000ULL)
#define STACK_BOTTOM (USER_END - 4*PAGE)
#define STACK_GUARD (STACK_BOTTOM - PAGE)
#define P_PRESENT 1ULL
#define P_WRITE 2ULL
#define P_USER 4ULL
#define P_NX (1ULL<<63)
#define P_ADDR 0x000ffffffffff000ULL
struct frame {
    uint64_t r15,r14,r13,r12,r11,r10,r9,r8,rbp,rdi,rsi,rdx,rcx,rbx,rax;
    uint64_t vector,error,rip,cs,rflags,rsp,ss;
};
void serial_start(void);
void serial_write(const char *,size_t);
int serial_get(void);
void print(const char *);
void number(uint64_t);
void hex(uint64_t);
_Noreturn void stop(int);
void *zero(void *,size_t);
void copy(void *,const void *,size_t);
void cpu_init(void);
void timer_ack(void);
void start_user(struct frame *) __attribute__((noreturn));
void memory_init(uint32_t,uint32_t);
uintptr_t alloc_pages(size_t);
void free_pages(uintptr_t,size_t);
uintptr_t alloc_page(void);
void free_page(uintptr_t);
size_t free_count(void);
void switch_root(uintptr_t);
extern uint64_t boot_pml4[],boot_pd[];
struct space { uintptr_t root, pdpt, pd, pt, heap_base, heap_break; };
int space_init(struct space *);
void space_destroy(struct space *);
int space_clone(struct space *,const struct space *);
long space_sbrk(struct space *,long);
int space_map(struct space *,uintptr_t,uint64_t);
uintptr_t space_address(struct space *,uintptr_t);
int user_range(struct space *,uintptr_t,size_t,int);
int elf_load(struct space *,const unsigned char *,size_t,uintptr_t *);
int archive_init(void);
int archive_find(const char *,const unsigned char **,size_t *);
int archive_name(unsigned,const char **);
void *kalloc(size_t);
void kfree(void *);
void heap_selftest(void);
void dispatch(struct frame *);
void launch(void) __attribute__((noreturn));
#endif
