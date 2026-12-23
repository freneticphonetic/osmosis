.section .multiboot,"a"
.align 4
.long 0x1badb002, 3, -(0x1badb002+3)
.section .text.boot,"ax"
.code32
.global _start
_start:
    cli
    cld
    mov %eax, boot_magic
    mov %ebx, boot_info
    mov $boot_stack_top,%esp
    # The supported CPU must implement long mode and NX.
    mov $0x80000000,%eax
    cpuid
    cmp $0x80000001,%eax
    jb unsupported
    mov $0x80000001,%eax
    cpuid
    and $0x20100000,%edx
    cmp $0x20100000,%edx
    jne unsupported
    lgdt gdt_ptr
    mov $boot_pdpt,%eax
    or $3,%eax
    mov %eax,boot_pml4
    mov $boot_pd,%eax
    or $3,%eax
    mov %eax,boot_pdpt
    xor %ecx,%ecx
1:  mov %ecx,%eax
    shl $21,%eax
    or $0x83,%eax
    mov %eax,boot_pd(,%ecx,8)
    inc %ecx
    cmp $512,%ecx
    jne 1b
    mov %cr4,%eax
    or $0x20,%eax
    mov %eax,%cr4
    mov $boot_pml4,%eax
    mov %eax,%cr3
    mov $0xc0000080,%ecx
    rdmsr
    or $0x900,%eax
    wrmsr
    mov %cr0,%eax
    or $0x80010000,%eax
    mov %eax,%cr0
    ljmp $8,$long_entry
unsupported:
    hlt
    jmp unsupported
.code64
long_entry:
    mov $16,%ax
    mov %ax,%ss
    mov %ax,%ds
    mov %ax,%es
    xor %eax,%eax
    mov %ax,%fs
    mov %ax,%gs
    lea boot_stack_top(%rip),%rsp
    xor %rbp,%rbp
    mov boot_magic(%rip),%edi
    mov boot_info(%rip),%esi
    call kernel64_main
2:  cli
    hlt
    jmp 2b
.section .data
.align 8
.global gdt64
gdt64:
    .quad 0,0x00af9a000000ffff,0x00cf92000000ffff
    .quad 0x00cff2000000ffff,0x00affa000000ffff
    .quad 0,0
gdt_end:
gdt_ptr:
    .word gdt_end-gdt64-1
    .long gdt64
.section .bss
.align 4096
.global boot_pml4,boot_pd
boot_pml4: .skip 4096
boot_pdpt: .skip 4096
boot_pd: .skip 4096
boot_magic: .skip 4
boot_info: .skip 4
.align 16
boot_stack: .skip 32768
boot_stack_top:
.section .note.GNU-stack,"",@progbits
