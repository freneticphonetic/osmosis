#include "osmosis/native/kernel.h"
#include "osmosis/native/abi.h"
#include <sys/libkern.h>

#define NTASK 16
enum task_state { RUNNABLE, WAITING, ZOMBIE };
#define RAM_FILES 16
#define RAM_CAP 16384
struct ramfile {char path[OS_PATH_MAX];size_t size;unsigned refs;int removed;unsigned char data[RAM_CAP];};
static struct ramfile ram[RAM_FILES];
static struct ramfile *ram_find(const char *path){for(unsigned i=0;i<RAM_FILES;i++)if(ram[i].path[0]&&!strcmp(ram[i].path,path))return &ram[i];return NULL;}
#define PIPE_COUNT 8
#define PIPE_CAP 4096
struct pipe_state {unsigned char data[PIPE_CAP];unsigned read_at,write_at,count,readers,writers;};
static struct pipe_state pipe_states[PIPE_COUNT];
struct open_offset {size_t offset;unsigned refs;};
static struct open_offset open_offsets[NTASK*OS_FD_MAX];
struct file {const unsigned char *data;size_t size;struct open_offset *position;int used,flags;struct ramfile *node;struct pipe_state *pipe;int pipe_end;};
struct task {
    struct space vm;
    struct frame regs;
    enum task_state state;
    int pid,parent,waiting_for,status,wait_status,waiting_encoded;
    struct file files[OS_FD_MAX];
    char cwd[OS_PATH_MAX];
    unsigned pending_signals;uintptr_t signal_handlers[32],signal_restorers[32];
    int in_signal;struct frame signal_resume;
    int tty_modified;struct os_tty_state tty_before;
};
static struct task *tasks[NTASK];
static unsigned current;
static int next_pid=1,root_status=-1;
static size_t initial_free;
static unsigned normal_exits,faults,timer_switches;
static uint64_t ticks;
static struct os_tty_state tty={OS_TTY_ICANON,24,80};
static char tty_line[512];static unsigned tty_len,tty_at,tty_ready;

static void fail(const char *s){print(s);print("\n");stop(0);}
static int slot_for(int pid){
    for(unsigned i=0;i<NTASK;i++)if(tasks[i]&&tasks[i]->pid==pid)return (int)i;
    return -1;
}
static void file_close(struct file *f){
    if(f->used&&f->position&&--f->position->refs==0)f->position->offset=0;
    if(f->used&&f->pipe){
        if(f->pipe_end==1&&f->pipe->readers)f->pipe->readers--;
        if(f->pipe_end==2&&f->pipe->writers)f->pipe->writers--;
        if(!f->pipe->readers&&!f->pipe->writers)zero(f->pipe,sizeof *f->pipe);
    }
    if(f->used&&f->node){
        if(f->node->refs)f->node->refs--;
        if(!f->node->refs&&f->node->removed){f->node->size=0;f->node->removed=0;}
    }
    *f=(struct file){0};
}
static void file_hold(const struct file *f){
    if(!f->used)return;
    if(f->position)f->position->refs++;
    if(f->node)f->node->refs++;
    if(f->pipe){if(f->pipe_end==1)f->pipe->readers++;else if(f->pipe_end==2)f->pipe->writers++;}
}
static void close_all(struct task *t){
    for(unsigned i=0;i<OS_FD_MAX;i++)file_close(&t->files[i]);
}
static void reap(unsigned slot){kfree(tasks[slot]);tasks[slot]=NULL;}
static int make_task(int parent,const char *name,const char *arg){
    unsigned slot=0;
    while(slot<NTASK&&tasks[slot])slot++;
    if(slot==NTASK||next_pid==2147483647)return -11;
    const unsigned char *data;size_t size;uintptr_t ip;
    if(!archive_find(name,&data,&size))return -2;
    struct task *t=kalloc(sizeof *t);
    if(!t)return -12;
    if(!space_init(&t->vm)){kfree(t);return -12;}
    if(!elf_load(&t->vm,data,size,&ip)){space_destroy(&t->vm);kfree(t);return -8;}
    /* Argument string occupies the top of the mapped user stack, with room
       below it for the ABI-aligned C entry stack and a null return address. */
    uintptr_t arg_va=USER_END-OS_ARG_MAX;
    size_t len=strnlen(arg,OS_ARG_MAX);
    if(len==OS_ARG_MAX){space_destroy(&t->vm);kfree(t);return -22;}
    if(strlcpy((void *)space_address(&t->vm,arg_va),arg,OS_ARG_MAX)>=OS_ARG_MAX){space_destroy(&t->vm);kfree(t);return -22;}
    int ps=slot_for(parent);
    strlcpy(t->cwd,ps>=0?tasks[ps]->cwd:"/",sizeof t->cwd);
    t->pid=next_pid++;t->parent=parent;t->state=RUNNABLE;
    if(ps>=0)for(unsigned i=0;i<OS_FD_MAX;i++){t->files[i]=tasks[ps]->files[i];file_hold(&t->files[i]);}
    t->regs=(struct frame){.rip=ip,.cs=0x23,.ss=0x1b,.rflags=0x202,
                           .rsp=arg_va-8,.rdi=arg_va};
    tasks[slot]=t;
    return t->pid;
}
static int fork_task(struct task *parent,const struct frame *f){
    unsigned slot=0;while(slot<NTASK&&tasks[slot])slot++;
    if(slot==NTASK||next_pid==2147483647)return -11;
    struct task *child=kalloc(sizeof *child);if(!child)return -12;
    *child=*parent;
    if(!space_clone(&child->vm,&parent->vm)){kfree(child);return -12;}
    child->pid=next_pid++;child->parent=parent->pid;child->state=RUNNABLE;child->waiting_for=0;
    child->regs=*f;child->regs.rax=0;child->in_signal=0;child->pending_signals=0;
    child->tty_modified=0;
    for(unsigned i=0;i<OS_FD_MAX;i++)file_hold(&child->files[i]);
    tasks[slot]=child;return child->pid;
}
static void schedule(struct frame *f,int save,int timer){
    unsigned old=current;
    if(save)tasks[old]->regs=*f;
    for(unsigned step=1;step<=NTASK;step++){
        unsigned n=(old+step)%NTASK;
        if(tasks[n]&&tasks[n]->state==RUNNABLE){
            current=n;switch_root(tasks[n]->vm.root);
            if(timer&&old!=n)timer_switches++;
            *f=tasks[n]->regs;return;
        }
    }
    /* A blocked parent can only wait on its own child; with no runnable
       descendants, remaining tasks would indicate a scheduler invariant bug. */
    for(unsigned i=0;i<NTASK;i++)if(tasks[i])fail("scheduler deadlock");
    print("normal exits=");number(normal_exits);print(" user faults=");number(faults);
    print(" timer switches=");number(timer_switches);print("\n");
    print("free pages after reap=");number(free_count());print("\n");
    stop(root_status==0&&free_count()==initial_free);
}
static void finish(struct frame *f,int status,int fault,int signo){
    unsigned slot=current;struct task *t=tasks[slot];
    int pid=t->pid,parent=t->parent;
    print("exit PID ");number(pid);print(" status ");number(status);print("\n");
    if(fault)faults++;else normal_exits++;
    if(pid==1)root_status=status;
    switch_root((uintptr_t)boot_pml4);
    if(t->tty_modified)tty=t->tty_before;
    space_destroy(&t->vm);close_all(t);t->state=ZOMBIE;t->status=status;
    t->wait_status=signo?(signo&127):((status&255)<<8);
    /* Orphaned descendants are independent; auto-reap them on exit. */
    for(unsigned i=0;i<NTASK;i++)if(tasks[i]&&tasks[i]->parent==pid){
        tasks[i]->parent=0;
        if(tasks[i]->state==ZOMBIE)reap(i);
    }
    int p=slot_for(parent);
    if(p<0)reap(slot);
    else if(tasks[p]->state==WAITING&&tasks[p]->waiting_for==pid){
        tasks[p]->regs.rax=(uint64_t)(tasks[p]->waiting_encoded?t->wait_status:status);
        tasks[p]->state=RUNNABLE;
        tasks[p]->waiting_for=0;tasks[p]->waiting_encoded=0;
        reap(slot);
    }
    schedule(f,0,0);
}
static int user_string(struct task *t,uintptr_t addr,char *dst,size_t cap){
    for(size_t i=0;i<cap;i++){
        if(addr>UINTPTR_MAX-i||!user_range(&t->vm,addr+i,1,0))return -14;
        dst[i]=*(const char *)(addr+i);
        if(!dst[i])return 0;
    }
    return -36;
}
/* Directories are implicit archive prefixes; root always exists. */
static int directory(const char *path){
    if(!strcmp(path,"/")||!strcmp(path,"/tmp"))return 1;
    size_t len=strnlen(path,OS_PATH_MAX)-1;
    const char *name;
    for(unsigned i=0;archive_name(i,&name);i++)
        if(strnlen(name,OS_PATH_MAX)>len&&!memcmp(name,path+1,len)&&name[len]=='/')return 1;
    return 0;
}
static int resolve_mode(struct task *t,const char *input,char *out,int create){
    if(!*input)return -2;
    strlcpy(out,*input=='/'?"/":t->cwd,OS_PATH_MAX);
    const char *p=input;
    while(*p){
        while(*p=='/')p++;
        if(!*p)break;
        if(!directory(out))return -20;
        const char *start=p;while(*p&&*p!='/')p++;
        size_t n=(size_t)(p-start),len=strnlen(out,OS_PATH_MAX);
        if(n==1&&start[0]=='.')continue;
        if(n==2&&start[0]=='.'&&start[1]=='.'){
            while(len>1&&out[len-1]!='/')len--;
            out[len>1?len-1:1]=0;continue;
        }
        if(len+(len>1)+n>=OS_PATH_MAX)return -36;
        if(len>1)out[len++]='/';
        copy(out+len,start,n);out[len+n]=0;
        const unsigned char *data;size_t size;
        if(!directory(out)&&!ram_find(out)&&!archive_find(out+1,&data,&size)&&!(create&&!*p))return -2;
        if(*p&&!directory(out))return -20;
    }
    return 0;
}
static int resolve(struct task *t,const char *input,char *out){return resolve_mode(t,input,out,0);}
static int valid_exec_packet(const struct os_exec_packet *packet){
    if(packet->magic!=OS_EXEC_MAGIC||!packet->argc||packet->argc>OS_EXEC_ITEMS||
       packet->envc>OS_EXEC_ITEMS||!packet->used||packet->used>OS_EXEC_BYTES)return 0;
    for(unsigned kind=0;kind<2;kind++){
        unsigned count=kind?packet->envc:packet->argc;
        const unsigned *offsets=kind?packet->env_offsets:packet->argv_offsets;
        for(unsigned i=0;i<count;i++){
            unsigned at=offsets[i];
            if(at>=packet->used)return 0;
            while(at<packet->used&&packet->bytes[at])at++;
            if(at==packet->used)return 0;
        }
    }
    return 1;
}
static long replace_image(struct task *t,struct frame *f){
    char name[OS_PATH_MAX],argument[OS_ARG_MAX],path[OS_PATH_MAX];
    struct os_exec_packet packet;
    int structured=f->rax==OS_EXECV;
    int rc=user_string(t,f->rdi,name,sizeof name);if(rc)return rc;
    if(structured){
        if(!user_range(&t->vm,f->rsi,sizeof packet,0))return -14;
        copy(&packet,(const void *)f->rsi,sizeof packet);
        if(!valid_exec_packet(&packet))return -22;
    }else if(f->rsi){rc=user_string(t,f->rsi,argument,sizeof argument);if(rc)return rc;}
    else argument[0]=0;
    rc=resolve(t,name,path);if(rc)return rc;
    const unsigned char *bytes;size_t size;uintptr_t entry;
    if(!archive_find(path+1,&bytes,&size))return -2;
    struct space next;
    if(!space_init(&next))return -12;
    if(!elf_load(&next,bytes,size,&entry)){space_destroy(&next);return -8;}
    uintptr_t argaddr=USER_END-(structured?sizeof packet:OS_ARG_MAX);
    if(structured)copy((char *)space_address(&next,argaddr),&packet,sizeof packet);
    else if(strlcpy((char *)space_address(&next,argaddr),argument,OS_ARG_MAX)>=OS_ARG_MAX){space_destroy(&next);return -22;}
    switch_root((uintptr_t)boot_pml4);
    space_destroy(&t->vm);t->vm=next;
    t->in_signal=0;t->pending_signals=0;
    for(unsigned i=0;i<32;i++){t->signal_handlers[i]=0;t->signal_restorers[i]=0;}
    switch_root(t->vm.root);
    *f=(struct frame){.rip=entry,.cs=0x23,.ss=0x1b,.rflags=0x202,.rsp=argaddr-8,.rdi=argaddr};
    return 0;
}
static int tty_foreground(struct task *owner){
    while(owner->pid!=1){
        int ps=slot_for(owner->parent);
        if(ps<0||tasks[ps]->state!=WAITING||tasks[ps]->waiting_for!=owner->pid)return 0;
        owner=tasks[ps];
    }
    return 1;
}
static int64_t syscall(struct task *t,struct frame *f){
    uintptr_t p=f->rsi;size_t n=f->rdx;uint64_t fd=f->rdi;
    switch(f->rax){
    case OS_GETPID:return t->pid;
    case OS_GETPPID:return t->parent;
    case OS_SIGNAL:{
        if(fd==0||fd>=32||fd==9)return -22;
        if(p>1&&(!n||!user_range(&t->vm,p,1,0)||!user_range(&t->vm,n,1,0)))return -14;
        uintptr_t previous=t->signal_handlers[fd];
        t->signal_handlers[fd]=p;t->signal_restorers[fd]=n;
        return (int64_t)previous;
    }
    case OS_KILL:{
        if(fd>2147483647)return -3;
        int slot=slot_for((int)fd);if(slot<0||tasks[slot]->state==ZOMBIE)return -3;
        if(p>=32)return -22;
        if(!p)return 0;
        struct task *target=tasks[slot];target->pending_signals|=(1U<<p);
        if(target->state==WAITING){
            target->state=RUNNABLE;target->regs.rax=(uint64_t)-4;target->waiting_for=0;target->waiting_encoded=0;
        }
        return 0;
    }
    case OS_PIPE:{
        if(!user_range(&t->vm,fd,2*sizeof(int),1))return -14;
        unsigned a=3;while(a<OS_FD_MAX&&t->files[a].used)a++;
        unsigned b=a+1;while(b<OS_FD_MAX&&t->files[b].used)b++;
        if(b==OS_FD_MAX)return -24;
        struct pipe_state *state=NULL;
        for(unsigned i=0;i<PIPE_COUNT;i++)if(!pipe_states[i].readers&&!pipe_states[i].writers){state=&pipe_states[i];break;}
        if(!state)return -24;
        zero(state,sizeof *state);state->readers=1;state->writers=1;
        t->files[a]=(struct file){.used=1,.pipe=state,.pipe_end=1};
        t->files[b]=(struct file){.used=1,.pipe=state,.pipe_end=2};
        int *out=(int *)fd;out[0]=(int)a;out[1]=(int)b;return 0;
    }
    case OS_DUP:
    case OS_DUP2:{
        if(fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        unsigned newfd=(unsigned)-1;
        if(f->rax==OS_DUP){
            for(unsigned i=3;i<OS_FD_MAX;i++)if(!t->files[i].used){newfd=i;break;}
        }else if(p<OS_FD_MAX)newfd=(unsigned)p;
        if(newfd>=OS_FD_MAX)return -24;
        if(newfd==fd)return (int64_t)newfd;
        file_close(&t->files[newfd]);
        t->files[newfd]=t->files[fd];file_hold(&t->files[newfd]);return newfd;
    }
    case OS_CHDIR:{
        char input[OS_PATH_MAX],path[OS_PATH_MAX];
        int rc=user_string(t,fd,input,sizeof input);if(rc)return rc;
        rc=resolve(t,input,path);if(rc)return rc;
        if(!directory(path))return -20;
        strlcpy(t->cwd,path,sizeof t->cwd);return 0;
    }
    case OS_GETCWD:{
        size_t len=strnlen(t->cwd,OS_PATH_MAX)+1;
        if(p<len)return -34;
        if(!user_range(&t->vm,fd,len,1))return -14;
        copy((void *)fd,t->cwd,len);return (int64_t)len;
    }
    case OS_TICKS:return (int64_t)ticks;
    case OS_SBRK:return space_sbrk(&t->vm,(long)fd);
    case OS_TTY_GET:{
        if(fd>2||t->files[fd].used)return -25;
        if(!user_range(&t->vm,p,sizeof tty,1))return -14;
        copy((void *)p,&tty,sizeof tty);return 0;
    }
    case OS_TTY_SET:{
        if(fd>2||t->files[fd].used)return -25;
        if(!tty_foreground(t))return -9;
        if(!user_range(&t->vm,p,sizeof tty,0))return -14;
        struct os_tty_state setting;copy(&setting,(void *)p,sizeof setting);
        if((setting.flags&~(OS_TTY_ICANON|OS_TTY_ECHO))||!setting.rows||!setting.cols||setting.rows>200||setting.cols>300)return -22;
        if(!t->tty_modified){t->tty_modified=1;t->tty_before=tty;}
        tty=setting;return 0;
    }
    case OS_STAT:{
        char input[OS_PATH_MAX],path[OS_PATH_MAX];struct os_stat info={0};
        int rc=user_string(t,fd,input,sizeof input);if(rc)return rc;
        rc=resolve(t,input,path);if(rc)return rc;
        const unsigned char *data;size_t size;
        struct ramfile *node=ram_find(path);
        if(directory(path)){info.mode=0040755;info.nlink=2;}
        else if(node){info.mode=0100644;info.nlink=1;info.size=node->size;}
        else if(archive_find(path+1,&data,&size)){info.mode=0100444;info.nlink=1;info.size=size;}
        else return -2;
        if(!user_range(&t->vm,p,sizeof info,1))return -14;
        copy((void *)p,&info,sizeof info);return 0;
    }
    case OS_FSTAT:{
        struct os_stat info={0};
        if(fd<3){info.mode=0020666;info.nlink=1;}
        else if(fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        else{struct file *item=&t->files[fd];info.size=item->node?item->node->size:item->size;info.mode=item->node?0100644:0100444;info.nlink=1;}
        if(!user_range(&t->vm,p,sizeof info,1))return -14;
        copy((void *)p,&info,sizeof info);return 0;
    }
    case OS_FTRUNC:{
        if(fd<3||fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        struct file *item=&t->files[fd];
        if(!item->node)return -30;
        if(!(item->flags&3))return -9;
        if(p>RAM_CAP)return -27;
        while(item->node->size<p)item->node->data[item->node->size++]=0;
        item->node->size=(size_t)p;return 0;
    }
    case OS_UNLINK:{
        char input[OS_PATH_MAX],path[OS_PATH_MAX];
        int rc=user_string(t,fd,input,sizeof input);if(rc)return rc;
        rc=resolve(t,input,path);if(rc)return rc;
        if(directory(path))return -21;
        struct ramfile *node=ram_find(path);
        if(!node)return -30;
        node->path[0]=0;node->removed=1;
        if(!node->refs){node->size=0;node->removed=0;}
        return 0;
    }
    case OS_RENAME:{
        char input[OS_PATH_MAX],target[OS_PATH_MAX],old[OS_PATH_MAX],next[OS_PATH_MAX];
        int rc=user_string(t,fd,input,sizeof input);if(rc)return rc;
        rc=user_string(t,p,target,sizeof target);if(rc)return rc;
        rc=resolve(t,input,old);if(rc)return rc;
        struct ramfile *node=ram_find(old);if(!node)return -30;
        rc=resolve_mode(t,target,next,1);if(rc)return rc;
        if(directory(next)||memcmp(next,"/tmp/",5))return -30;
        struct ramfile *other=ram_find(next);
        if(other&&other!=node){
            other->path[0]=0;other->removed=1;
            if(!other->refs){other->size=0;other->removed=0;}
        }
        const unsigned char *data;size_t size;
        if(archive_find(next+1,&data,&size))return -30;
        strlcpy(node->path,next,OS_PATH_MAX);return 0;
    }
    case OS_SEEK:{
        if(fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        struct file *file=&t->files[fd];
        if(file->pipe)return -29;
        size_t limit=file->node?RAM_CAP:file->size;
        if(file->node)file->size=file->node->size;
        uint64_t base;
        if(n==0)base=0;else if(n==1)base=file->position->offset;else if(n==2)base=file->size;else return -22;
        int64_t delta=(int64_t)p;
        uint64_t target;
        if(delta<0){uint64_t magnitude=0-(uint64_t)delta;if(magnitude>base)return -22;target=base-magnitude;}
        else{if(base>limit||(uint64_t)delta>limit-base)return -22;target=base+(uint64_t)delta;}
        file->position->offset=(size_t)target;return (int64_t)target;
    }
    case OS_WRITE:
        if(n>4096||!user_range(&t->vm,p,n,0))return -14;
        if((fd==1||fd==2)&&!t->files[fd].used){serial_write((const char *)p,n);return n;}
        if(fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        struct file *w=&t->files[fd];
        if(w->pipe){
            if(w->pipe_end!=2)return -9;
            if(!w->pipe->readers)return -32;
            unsigned count=0;while(count<n&&w->pipe->count<PIPE_CAP){
                w->pipe->data[w->pipe->write_at++%PIPE_CAP]=((const unsigned char *)p)[count++];
                w->pipe->count++;
            }
            return count?(long)count:(n?-11:0);
        }
        if(!w->node||!(w->flags&3))return -9;
        if(w->flags&1024)w->position->offset=w->node->size;
        if(!n)return 0;
        if(n>RAM_CAP-w->position->offset)return -28;
        while(w->node->size<w->position->offset)w->node->data[w->node->size++]=0;
        copy(w->node->data+w->position->offset,(const void *)p,n);w->position->offset+=n;
        if(w->position->offset>w->node->size)w->node->size=w->position->offset;
        return n;
    case OS_OPEN:{
        char name[OS_PATH_MAX];int rc=user_string(t,fd,name,sizeof name);
        if(rc)return rc;
        const unsigned char *data;size_t size;
        int flags=(int)p;
        if(p>2047||(flags&~(3|64|128|512|1024))||(flags&3)==3||((flags&512)&&!(flags&3)))return -22;
        char path[OS_PATH_MAX];rc=resolve_mode(t,name,path,flags&64);if(rc)return rc;
        if(directory(path))return -21;
        unsigned i=3;while(i<OS_FD_MAX&&t->files[i].used)i++;
        if(i==OS_FD_MAX)return -24;
        struct open_offset *position=NULL;
        for(unsigned j=0;j<NTASK*OS_FD_MAX;j++)if(!open_offsets[j].refs){position=&open_offsets[j];break;}
        if(!position)return -23;
        struct ramfile *node=ram_find(path);
        int archived=archive_find(path+1,&data,&size);
        if((node||archived)&&(flags&64)&&(flags&128))return -17;
        if(!node&&archived){if(flags&3)return -30;}
        else if(!node){
            if(!(flags&64))return -2;
            if(memcmp(path,"/tmp/",5))return -30;
            for(unsigned j=0;j<RAM_FILES;j++)if(!ram[j].path[0]&&!ram[j].refs){node=&ram[j];break;}
            if(!node)return -28;
            strlcpy(node->path,path,sizeof node->path);node->size=0;node->removed=0;node->refs=0;
        }
        if(node){if(flags&512)node->size=0;data=node->data;size=node->size;}
        position->offset=0;position->refs=1;
        t->files[i]=(struct file){.data=data,.size=size,.position=position,.used=1,.flags=flags,.node=node};
        if(node)node->refs++;
        return i;
    }
    case OS_READ:
        if(n>4096)return -22;
        if(fd==0&&!t->files[0].used){
            /* Only the foreground wait chain owns serial input. */
            if(!tty_foreground(t))return -9;
            if(!user_range(&t->vm,p,n,1))return -14;
            size_t i=0;int c;
            if(!(tty.flags&OS_TTY_ICANON)){
                while(i<n&&(c=serial_get())>=0){
                    ((char *)p)[i++]=(char)c;
                    if(tty.flags&OS_TTY_ECHO)serial_write((char *)&c,1);
                }
            }else{
                if(!tty_ready){
                    while(tty_len<sizeof tty_line&&(c=serial_get())>=0){
                        tty_line[tty_len++]=(char)c;
                        if(tty.flags&OS_TTY_ECHO){char one=(char)c;serial_write(&one,1);}
                        if(c=='\n'||c=='\r'||tty_len==sizeof tty_line){tty_ready=tty_len;break;}
                    }
                }
                if(tty_ready){
                    while(i<n&&tty_at<tty_ready)((char *)p)[i++]=tty_line[tty_at++];
                    if(tty_at==tty_ready)tty_at=tty_ready=tty_len=0;
                }
            }
            return i||!n?(int64_t)i:-11;
        }
        if(fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        {
            struct file *file=&t->files[fd];
            if(file->pipe){
                if(file->pipe_end!=1)return -9;
                if(!user_range(&t->vm,p,n,1))return -14;
                unsigned count=0;while(count<n&&file->pipe->count){
                    ((unsigned char *)p)[count++]=file->pipe->data[file->pipe->read_at++%PIPE_CAP];
                    file->pipe->count--;
                }
                return count?(long)count:(file->pipe->writers?-11:0);
            }
            if((file->flags&3)==1)return -9;
            if(file->node)file->size=file->node->size;
            if(file->position->offset>=file->size)return 0;
            if(n>file->size-file->position->offset)n=file->size-file->position->offset;
            if(!user_range(&t->vm,p,n,1))return -14;
            copy((void *)p,file->data+file->position->offset,n);file->position->offset+=n;return n;
        }
    case OS_CLOSE:
        if(fd>=OS_FD_MAX||!t->files[fd].used)return -9;
        file_close(&t->files[fd]);return 0;
    case OS_SPAWN:{
        char path[OS_PATH_MAX],arg[OS_ARG_MAX];int rc=user_string(t,fd,path,sizeof path);
        if(rc)return rc;
        if(p){rc=user_string(t,p,arg,sizeof arg);if(rc)return rc;}else arg[0]=0;
        char resolved[OS_PATH_MAX];rc=resolve(t,path,resolved);if(rc)return rc;
        if(directory(resolved))return -21;
        return make_task(t->pid,resolved+1,arg);
    }
    case OS_READDIR:{
        const char *name;
        if(fd>UINT32_MAX)return 0;
        if(!archive_name((unsigned)fd,&name)){
            unsigned count=0;while(archive_name(count,&name))count++;
            uint64_t index=fd-count;name=NULL;
            for(unsigned j=0;j<RAM_FILES;j++)if(ram[j].path[0]){if(!index){name=ram[j].path+1;break;}index--;}
            if(!name)return 0;
        }
        size_t len=strnlen(name,OS_PATH_MAX);
        if(n<len+1)return -22;
        if(!user_range(&t->vm,p,len+1,1))return -14;
        copy((void *)p,name,len+1);return (int64_t)len;
    }
    default:return -38;
    }
}
static void deliver_signal(struct frame *f){
    struct task *t=tasks[current];
    if(t->pending_signals&(1U<<9)){t->pending_signals&=~(1U<<9);finish(f,137,0,9);return;}
    if(t->in_signal)return;
    for(unsigned sig=1;sig<32;sig++)if(t->pending_signals&(1U<<sig)){
        t->pending_signals&=~(1U<<sig);
        uintptr_t handler=t->signal_handlers[sig];
        if(sig==9||handler==0){finish(f,128+(int)sig,0,(int)sig);return;}
        if(handler==1)continue;
        if(!user_range(&t->vm,f->rsp-8,8,1)){finish(f,139,1,11);return;}
        t->signal_resume=*f;t->in_signal=1;
        *(uintptr_t *)(f->rsp-8)=t->signal_restorers[sig];
        f->rsp-=8;f->rip=handler;f->rdi=sig;
        return;
    }
}
void dispatch(struct frame *f){
    if(f->vector==32)ticks++;
    if((f->cs&3)!=3&&f->vector==32){timer_ack();return;}
    if((f->cs&3)!=3){print("kernel trap ");number(f->vector);print(" rip=");hex(f->rip);print("\n");stop(0);}
    struct task *t=tasks[current];
    if(f->vector==32){timer_ack();schedule(f,1,1);deliver_signal(f);return;}
    if(f->vector==128){
        if(f->rax==OS_YIELD){
            f->rax=0;
            int other=0;
            for(unsigned i=0;i<NTASK;i++)if(i!=current&&tasks[i]&&tasks[i]->state==RUNNABLE){other=1;break;}
            /* For a lone polling shell, sleep until the next PIT tick instead
               of spinning continuously. Nested timer IRQ only acknowledges. */
            if(!other)__asm__ volatile("sti; hlt; cli":::"memory");
            schedule(f,1,0);deliver_signal(f);return;
        }
        if(f->rax==OS_EXIT){finish(f,(int)(f->rdi&255),0,0);return;}
        if(f->rax==OS_FORK){f->rax=(uint64_t)fork_task(t,f);deliver_signal(f);return;}
        if(f->rax==OS_EXEC||f->rax==OS_EXECV){long result=replace_image(t,f);if(result<0)f->rax=(uint64_t)result;deliver_signal(f);return;}
        if(f->rax==OS_SIGRETURN){
            if(!t->in_signal){f->rax=(uint64_t)-22;return;}
            *f=t->signal_resume;t->in_signal=0;deliver_signal(f);return;
        }
        if(f->rax==OS_WAIT||f->rax==OS_WAIT_STATUS){
            int encoded=f->rax==OS_WAIT_STATUS;
            int child=f->rdi<=2147483647?slot_for((int)f->rdi):-1;
            if(child<0||tasks[child]->parent!=t->pid){f->rax=(uint64_t)-10;deliver_signal(f);return;}
            if(tasks[child]->state==ZOMBIE){
                f->rax=(uint64_t)(encoded?tasks[child]->wait_status:tasks[child]->status);
                reap((unsigned)child);deliver_signal(f);return;
            }
            t->waiting_for=tasks[child]->pid;t->waiting_encoded=encoded;t->state=WAITING;schedule(f,1,0);return;
        }
        f->rax=(uint64_t)syscall(t,f);deliver_signal(f);return;
    }
    /* Any ring-3 CPU exception terminates that process instead of the kernel. */
    if(f->vector<32&&f->vector!=2&&f->vector!=8&&f->vector!=18){
        print("user trap PID ");number(t->pid);print(" vector ");number(f->vector);
        if(f->vector==14){uintptr_t addr;__asm__ volatile("mov %%cr2,%0":"=r"(addr));print(" at ");hex(addr);print(" error ");hex(f->error);}
        print("\n");finish(f,128+(int)f->vector,1,f->vector==6?4:f->vector==0?8:11);return;
    }
    fail("unexpected interrupt");
}
void launch(void){
    initial_free=free_count();
    if(!archive_init())fail("native archive invalid");
    heap_selftest();
    const unsigned char *sample;size_t size;uintptr_t entry;struct space test;
    if(!archive_find("bin/shell",&sample,&size)||!space_init(&test))fail("loader test setup");
    if(elf_load(&test,sample,16,&entry))fail("truncated ELF accepted");
    space_destroy(&test);
    if(free_count()!=initial_free)fail("loader test leaked");
    print("truncated ELF rejected; loader test pages reclaimed\n");
    if(make_task(0,"bin/shell","")!=1)fail("shell launch failed");
    switch_root(tasks[0]->vm.root);start_user(&tasks[0]->regs);
}
void kernel64_main(uint32_t magic,uint32_t info){
    serial_start();print("OS/mosis native x86-64 long mode\n");
    cpu_init();memory_init(magic,info);launch();
}
