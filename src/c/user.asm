; user.asm - 用户态代码（ring 3），链接到低地址（用户可访问）
BITS 64

section .user

global user_entry
user_entry:
    ; SYS_WRITE(buf, len)
    mov rax, 1
    mov rdi, user_msg
    mov rsi, 16
    int 0x80
    ; SYS_EXIT(0)
    mov rax, 0
    mov rdi, 0
    int 0x80
.hang:
    jmp .hang

user_msg: db "hello from ring3", 0
