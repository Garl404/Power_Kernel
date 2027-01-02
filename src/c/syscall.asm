; syscall.asm - 系统调用桩（int 0x80，0.4.7）
BITS 64

extern c_syscall_handler

global syscall_entry

section .text
syscall_entry:
    push 0              ; error code
    push 0x80           ; 向量号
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
    mov rdi, rsp        ; 帧指针传给 C 处理器
    call c_syscall_handler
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
    add rsp, 16         ; 跳过 error code + 向量号
    iretq
