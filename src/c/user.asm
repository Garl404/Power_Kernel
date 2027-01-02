; user.asm - 用户态代码（ring 3），链接到低地址（用户可访问）
BITS 64

section .user

global user_entry
global child_entry

user_entry:
    ; fork(child_entry)
    mov rax, 8              ; SYS_FORK
    mov rdi, child_entry
    int 0x80
    ; 父进程：写 "parent"
    mov rax, 1              ; SYS_WRITE
    mov rdi, msg_parent
    mov rsi, 7
    int 0x80
    ; 退出
    mov rax, 0
    mov rdi, 0
    int 0x80
.hang:
    jmp .hang

child_entry:
    ; 子进程：写 "child"
    mov rax, 1              ; SYS_WRITE
    mov rdi, msg_child
    mov rsi, 6
    int 0x80
    ; 退出
    mov rax, 0
    mov rdi, 0
    int 0x80
.hang2:
    jmp .hang2

msg_parent: db "parent", 0
msg_child:  db "child", 0
