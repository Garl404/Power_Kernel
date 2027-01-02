; int.asm - 中断桩（C 内核的中断入口，0.4.4）
; 每个 IRQ 桩压入向量号，跳到公共处理；公共处理保存寄存器、调 C、恢复、iretq。

BITS 64

extern c_isr_handler

section .text

%macro IRQ_STUB 1
global irq%{1}_stub
irq%{1}_stub:
    push 0
    push (32 + %1)          ; 向量号 = IRQ 号 + 32
    jmp isr_common
%endmacro

%assign i 0
%rep 16
    IRQ_STUB i
%assign i i+1
%endrep

isr_common:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, [rsp + 120]    ; 向量号
    call c_isr_handler

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16             ; 跳过 error code + 向量号
    iretq

section .rodata
global irq_stubs
irq_stubs:
    dq irq0_stub,  irq1_stub,  irq2_stub,  irq3_stub
    dq irq4_stub,  irq5_stub,  irq6_stub,  irq7_stub
    dq irq8_stub,  irq9_stub,  irq10_stub, irq11_stub
    dq irq12_stub, irq13_stub, irq14_stub, irq15_stub
