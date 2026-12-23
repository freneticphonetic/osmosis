.text
.code64
.extern dispatch
.global irq0
irq0:
    pushq $0
    pushq $0
    jmp common
.global irq1
irq1:
    pushq $0
    pushq $1
    jmp common
.global irq2
irq2:
    pushq $0
    pushq $2
    jmp common
.global irq3
irq3:
    pushq $0
    pushq $3
    jmp common
.global irq4
irq4:
    pushq $0
    pushq $4
    jmp common
.global irq5
irq5:
    pushq $0
    pushq $5
    jmp common
.global irq6
irq6:
    pushq $0
    pushq $6
    jmp common
.global irq7
irq7:
    pushq $0
    pushq $7
    jmp common
.global irq8
irq8:
    pushq $8
    jmp common
.global irq9
irq9:
    pushq $0
    pushq $9
    jmp common
.global irq10
irq10:
    pushq $10
    jmp common
.global irq11
irq11:
    pushq $11
    jmp common
.global irq12
irq12:
    pushq $12
    jmp common
.global irq13
irq13:
    pushq $13
    jmp common
.global irq14
irq14:
    pushq $14
    jmp common
.global irq15
irq15:
    pushq $0
    pushq $15
    jmp common
.global irq16
irq16:
    pushq $0
    pushq $16
    jmp common
.global irq17
irq17:
    pushq $17
    jmp common
.global irq18
irq18:
    pushq $0
    pushq $18
    jmp common
.global irq19
irq19:
    pushq $0
    pushq $19
    jmp common
.global irq20
irq20:
    pushq $0
    pushq $20
    jmp common
.global irq21
irq21:
    pushq $21
    jmp common
.global irq22
irq22:
    pushq $0
    pushq $22
    jmp common
.global irq23
irq23:
    pushq $0
    pushq $23
    jmp common
.global irq24
irq24:
    pushq $0
    pushq $24
    jmp common
.global irq25
irq25:
    pushq $0
    pushq $25
    jmp common
.global irq26
irq26:
    pushq $0
    pushq $26
    jmp common
.global irq27
irq27:
    pushq $0
    pushq $27
    jmp common
.global irq28
irq28:
    pushq $0
    pushq $28
    jmp common
.global irq29
irq29:
    pushq $29
    jmp common
.global irq30
irq30:
    pushq $30
    jmp common
.global irq31
irq31:
    pushq $0
    pushq $31
    jmp common
.global irq32
irq32:
    pushq $0
    pushq $32
    jmp common
.global irq128
irq128:
    pushq $0
    pushq $128
    jmp common
common:
    cld
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %rbp
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp,%rdi
    mov %rsp,%rbx
    and $-16,%rsp
    call dispatch
    mov %rbx,%rsp
    jmp restore
.global start_user
start_user:
    mov %rdi,%rsp
restore:
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rbp
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    add $16,%rsp
    iretq
.section .rodata
.global exception_stubs
exception_stubs:
    .quad irq0
    .quad irq1
    .quad irq2
    .quad irq3
    .quad irq4
    .quad irq5
    .quad irq6
    .quad irq7
    .quad irq8
    .quad irq9
    .quad irq10
    .quad irq11
    .quad irq12
    .quad irq13
    .quad irq14
    .quad irq15
    .quad irq16
    .quad irq17
    .quad irq18
    .quad irq19
    .quad irq20
    .quad irq21
    .quad irq22
    .quad irq23
    .quad irq24
    .quad irq25
    .quad irq26
    .quad irq27
    .quad irq28
    .quad irq29
    .quad irq30
    .quad irq31
.section .note.GNU-stack,"",@progbits
