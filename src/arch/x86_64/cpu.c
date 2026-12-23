#include "osmosis/native/kernel.h"
static inline void out(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t in(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void io_wait(void){out(0x80,0);}
void serial_start(void){out(0x3f9,0);out(0x3fb,0x80);out(0x3f8,1);out(0x3f9,0);out(0x3fb,3);out(0x3fa,0xc7);out(0x3fc,3);}
static void put(char c){while(!(in(0x3fd)&0x20)){} out(0x3f8,c);}
void serial_write(const char *s,size_t n){while(n--){if(*s=='\n')put('\r');put(*s++);}}
int serial_get(void){return (in(0x3fd)&1)?in(0x3f8):-1;}
void print(const char *s){while(*s)serial_write(s++,1);}
void number(uint64_t n){char s[21];unsigned i=0;do{s[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)put(s[--i]);}
void hex(uint64_t n){print("0x");for(int i=60;i>=0;i-=4)put("0123456789abcdef"[(n>>i)&15]);}
_Noreturn void stop(int ok){print(ok?"OSMOSIS64 PASS\n":"OSMOSIS64 FAIL\n");uint32_t v=ok?0x10:0x11;__asm__ volatile("outl %0,%1"::"a"(v),"Nd"((uint16_t)0xf4));for(;;)__asm__ volatile("cli; hlt");}
void *zero(void *dst,size_t n){unsigned char *d=dst;while(n--)*d++=0;return dst;}
void copy(void *dst,const void *src,size_t n){unsigned char *d=dst;const unsigned char *s=src;while(n--)*d++=*s++;}
struct idt_gate{uint16_t lo,sel;uint8_t ist,type;uint16_t mid;uint32_t hi,zero;}__attribute__((packed));
static struct idt_gate idt[256];
struct tss64{uint32_t reserved;uint64_t rsp[3],rsv2,ist[7],rsv3;uint16_t rsv4,iomap;}__attribute__((packed));
static struct tss64 tss;
static unsigned char irq_stack[32768] __attribute__((aligned(16)));
extern uintptr_t exception_stubs[];
extern void irq32(void),irq128(void);
extern uint64_t gdt64[];
static void gate(unsigned n,uintptr_t a,unsigned type){idt[n]=(struct idt_gate){a,8,0,type,a>>16,a>>32,0};}
void cpu_init(void){
    tss.rsp[0]=(uintptr_t)(irq_stack+sizeof irq_stack);
    tss.iomap=sizeof tss; uintptr_t a=(uintptr_t)&tss;
    gdt64[5]=(sizeof tss-1)|((a&0xffffff)<<16)|(0x89ULL<<40)|((a&0xff000000)<<32);
    gdt64[6]=a>>32;
    uint16_t sel=40;__asm__ volatile("ltr %0"::"r"(sel));
    for(unsigned i=0;i<32;i++)gate(i,exception_stubs[i],0x8e);
    gate(32,(uintptr_t)irq32,0x8e);gate(128,(uintptr_t)irq128,0xee);
    struct {uint16_t size;uintptr_t base;}__attribute__((packed)) desc={sizeof idt-1,(uintptr_t)idt};
    __asm__ volatile("lidt %0"::"m"(desc));
    out(0x20,0x11);io_wait();out(0xa0,0x11);io_wait();
    out(0x21,0x20);io_wait();out(0xa1,0x28);io_wait();
    out(0x21,4);io_wait();out(0xa1,2);io_wait();
    out(0x21,1);io_wait();out(0xa1,1);io_wait();
    out(0x21,0xfe);out(0xa1,0xff);
    out(0x43,0x36);out(0x40,11932&255);out(0x40,11932>>8);
    uintptr_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); cr0|=8; __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
}
void timer_ack(void){out(0x20,0x20);}
void switch_root(uintptr_t addr){__asm__ volatile("mov %0,%%cr3"::"r"(addr):"memory");}
