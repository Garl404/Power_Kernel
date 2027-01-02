/* syscall.c - 系统调用处理器（int 0x80，0.4.7） */
#include <stdint.h>
#include "syscall.h"
#include "scheduler.h"
#include "vga.h"
#include "serial.h"
#include "elf.h"

extern void syscall_entry(void);
extern void idt_install(uint8_t num, uint64_t base, uint8_t flags);

static void write_str(const char *buf, uint64_t len) {
    for (uint64_t i = 0; i < len; i++) {
        vga_putc(buf[i]);
        serial_putc(buf[i]);
    }
}

void c_syscall_handler(struct regs *r) {
    switch (r->rax) {
    case SYS_EXIT:
        task_exit(r->rdi);
        break;
    case SYS_WRITE:
        write_str((const char *)r->rdi, r->rsi);
        r->rax = 0;
        break;
    case SYS_SEND:
        r->rax = (uint64_t)ipc_send((int)r->rdi, (const char *)r->rsi);
        break;
    case SYS_RECV:
        r->rax = (uint64_t)ipc_recv((char *)r->rdi);
        break;
    case SYS_GETPID:
        r->rax = (uint64_t)current_pid();
        break;
    case SYS_SLEEP:
        task_sleep(r->rdi);
        r->rax = 0;
        break;
    case SYS_YIELD:
        schedule();
        r->rax = 0;
        break;
    case SYS_FORK:
        r->rax = (uint64_t)fork_user((void (*)(void))r->rdi, "child");
        break;
    case SYS_CLONE:
        r->rax = (uint64_t)clone_user((void (*)(void))r->rdi, "thread", r->rsi);
        break;
    case SYS_EXEC:
        r->rax = (uint64_t)elf_exec((uint8_t *)r->rdi);
        break;
    default:
        r->rax = (uint64_t)-1;
        break;
    }
}

void syscall_init(void) {
    idt_install(0x80, (uint64_t)syscall_entry, 0xEE);   /* DPL3 中断门 */
}
