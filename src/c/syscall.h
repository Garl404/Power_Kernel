/* syscall.h - 系统调用接口（0.4.7） */
#ifndef POWER_SYSCALL_H
#define POWER_SYSCALL_H

#include <stdint.h>

#define SYS_EXIT    0
#define SYS_WRITE   1
#define SYS_SEND    2
#define SYS_RECV    3
#define SYS_GETPID  5
#define SYS_SLEEP   6
#define SYS_YIELD   7
#define SYS_FORK    8
#define SYS_EXEC    10
#define SYS_CLONE   11

/* 中断帧寄存器布局（与 isr_common / syscall_entry 压栈顺序一致） */
struct regs {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
};

void syscall_init(void);

/* 内联系统调用辅助：rax=号, rdi/rsi/rdx=参数，返回 rax */
static inline uint64_t syscall3(uint64_t n, uint64_t a1, uint64_t a2, uint64_t a3) {
    uint64_t r;
    __asm__ volatile ("int $0x80" : "=a"(r) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "memory");
    return r;
}
static inline uint64_t syscall2(uint64_t n, uint64_t a1, uint64_t a2) {
    return syscall3(n, a1, a2, 0);
}
static inline uint64_t syscall1(uint64_t n, uint64_t a1) {
    return syscall3(n, a1, 0, 0);
}
static inline uint64_t syscall0(uint64_t n) {
    return syscall3(n, 0, 0, 0);
}

#endif /* POWER_SYSCALL_H */
