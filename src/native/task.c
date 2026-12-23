#include "osmosis/native/kernel.h"
#include "osmosis/native/abi.h"
#include <sys/libkern.h>
#define NTASK 3
struct task {struct space vm;struct frame regs;int alive, pid, fd;size_t offset, file_size;const unsigned char *file_data;};
static struct task tasks[NTASK];
static unsigned current, completed, faults, preemptions;
static size_t initial_free;
static void fail(const char *s){print(s);print("\n");stop(0);}
static void make_task(unsigned i,const char *name){
    struct task *t=&tasks[i];uintptr_t ip;
    const unsigned char *start;size_t size;
    if(!archive_find(name,&start,&size))fail("task file missing");
    if(!space_init(&t->vm))fail("space allocation failed");
    if(!elf_load(&t->vm,start,size,&ip)){space_destroy(&t->vm);fail("ELF64 load failed");}
    t->pid=i+1;t->alive=1;t->regs=(struct frame){.rip=ip,.cs=0x23,.ss=0x1b,.rflags=0x202,.rsp=USER_END-8};
}
static void schedule(struct frame *f,int dead,int preempt){
    unsigned old=current;struct task *t=&tasks[old];
    if(!dead)t->regs=*f;
    for(unsigned step=1;step<=NTASK;step++){
        unsigned n=(old+step)%NTASK;
        if(tasks[n].alive){
            current=n;switch_root(tasks[n].vm.root);
            if(dead)space_destroy(&t->vm);
            if(preempt&&n!=old)preemptions++;
            *f=tasks[n].regs;return;
        }
    }
    switch_root((uintptr_t)boot_pml4);if(dead)space_destroy(&t->vm);
    print("tasks complete=");number(completed);print(" expected faults=");number(faults);print(" timer switches=");number(preemptions);print("\n");
    print("free pages after reap=");number(free_count());print("\n");
    stop(completed==2&&faults==1&&preemptions>0&&free_count()==initial_free);
}
static uint64_t syscall(struct task *t,struct frame *f){
    uintptr_t p=f->rsi;size_t n=f->rdx;
    switch(f->rax){
    case OS_GETPID:return t->pid;
    case OS_WRITE:
        if(f->rdi!=1)return -9;
        if(n>4096||!user_range(&t->vm,p,n,0))return -14;
        for(size_t i=0;i<n;i++){char s[2]={((char *)p)[i],0};print(s);}
        return n;
    case OS_OPEN:{
        uintptr_t path=f->rdi;char name[32];
        for(size_t i=0;i<sizeof name;i++){
            if(path>UINTPTR_MAX-i||!user_range(&t->vm,path+i,1,0))return -14;
            name[i]=*(const char *)(path+i);
            if(!name[i]){
                if(t->fd)return -24;
                if(name[0]!='/'||!archive_find(name+1,&t->file_data,&t->file_size))return -2;
                t->fd=1;t->offset=0;return 3;
            }
        }return -22;}
    case OS_READ:
        if(f->rdi!=3||!t->fd)return -9;
        if(n>t->file_size-t->offset)n=t->file_size-t->offset;
        if(!user_range(&t->vm,p,n,1))return -14;
        copy((void *)p,t->file_data+t->offset,n);t->offset+=n;return n;
    case OS_CLOSE:if(f->rdi!=3||!t->fd)return -9;t->fd=0;return 0;
    default:return -38;
    }
}
void dispatch(struct frame *f){
    if((f->cs&3)!=3){print("kernel trap ");number(f->vector);print(" rip=");hex(f->rip);print("\n");stop(0);}
    struct task *t=&tasks[current];
    if(f->vector==32){timer_ack();schedule(f,0,1);return;}
    if(f->vector==128){
        if(f->rax==OS_YIELD){f->rax=0;schedule(f,0,0);return;}
        if(f->rax==OS_EXIT){
            print("exit PID ");number(t->pid);print(" status ");number(f->rdi);print("\n");
            if(t->pid==3||f->rdi)fail("unexpected exit");
            completed++;t->alive=0;schedule(f,1,0);return;
        }
        f->rax=syscall(t,f);return;
    }
    if(f->vector==14&&t->pid==3){
        uintptr_t cr2;__asm__ volatile("mov %%cr2,%0":"=r"(cr2));
        print("user page fault PID 3 at ");hex(cr2);print(" error ");hex(f->error);print("\n");
        if(cr2!=0x100000||(f->error&7)!=5)fail("unexpected fault");
        faults++;t->alive=0;schedule(f,1,0);return;
    }
    print("unexpected user trap ");number(f->vector);print(" rip=");hex(f->rip);print("\n");stop(0);
}
void launch(void){
    initial_free=free_count();
    if(!archive_init())fail("native archive invalid");
    const unsigned char *sample;size_t size;uintptr_t entry;struct space test;
    if(!archive_find("bin/task1",&sample,&size)||!space_init(&test))fail("loader test setup");
    if(elf_load(&test,sample,16,&entry))fail("truncated ELF accepted");
    space_destroy(&test);
    if(free_count()!=initial_free)fail("loader test leaked");
    print("truncated ELF rejected; loader test pages reclaimed\n");
    make_task(0,"bin/task1");make_task(1,"bin/task2");make_task(2,"bin/task3");
    if(space_address(&tasks[0].vm,USER_BASE)==space_address(&tasks[1].vm,USER_BASE))fail("shared user page");
    print("three ELF64 tasks, distinct page tables, guard pages and NX\n");
    switch_root(tasks[0].vm.root);start_user(&tasks[0].regs);
}
void kernel64_main(uint32_t magic,uint32_t info){
    serial_start();print("OS/mosis native x86-64 long mode\n");
    cpu_init();memory_init(magic,info);launch();
}
