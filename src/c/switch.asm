; switch.asm - 上下文切换（0.4.6）
; void switch_to(uint64_t *old_rsp, uint64_t new_rsp)
; 保存 rbx/rbp/r12-r15 到旧任务栈，加载新任务栈。

BITS 64

global switch_to
switch_to:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    mov [rdi], rsp       ; 保存旧 rsp
    mov rsp, rsi         ; 加载新 rsp
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    sti                  ; 新任务（尤其纯忙等首次进入）需要开中断，否则定时器无法抢占
    ret

global enter_user
enter_user:
    iretq                ; 切换到 ring 3（栈上是 RIP/CS/RFLAGS/RSP/SS）
