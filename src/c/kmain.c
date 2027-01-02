/* kmain.c - Power Kernel C 内核入口（0.4.7：IPC + 系统调用） */
#include "vga.h"
#include "serial.h"
#include "interrupt.h"
#include "memory.h"
#include "scheduler.h"
#include "syscall.h"

#define SERVER_PID 2
#define CLIENT_PID 3

static void server_task(void) {
    char buf[64];
    for (;;) {
        int from = (int)syscall1(SYS_RECV, (uint64_t)buf);
        syscall2(SYS_WRITE, (uint64_t)"[server recv: ", 14);
        syscall2(SYS_WRITE, (uint64_t)buf, 8);
        syscall2(SYS_WRITE, (uint64_t)"]\n", 2);
        syscall2(SYS_SEND, (uint64_t)from, (uint64_t)"ack");
    }
}

static void client_task(void) {
    char buf[64];
    for (;;) {
        syscall2(SYS_SEND, SERVER_PID, (uint64_t)"ping");
        syscall1(SYS_RECV, (uint64_t)buf);
        syscall2(SYS_WRITE, (uint64_t)"[client got: ", 13);
        syscall2(SYS_WRITE, (uint64_t)buf, 4);
        syscall2(SYS_WRITE, (uint64_t)"]\n", 2);
        syscall1(SYS_SLEEP, 30);   /* 睡 30 tick 再发下一条 */
    }
}

extern void user_entry(void);   /* 来自 user.asm，ring 3 用户态入口 */
extern void shell_task(void);   /* 来自 shell.c */

void kmain(void) {
    vga_init();
    serial_init();
    vga_puts("Power Kernel 0.4.11 (C)\n");
    serial_puts("Power Kernel 0.4.11 (C) serial\n");
    serial_puts("shell + IPC + user mode + fork/exec/ELF\n");

    interrupt_init();
    memory_init();
    syscall_init();
    usermode_init();
    scheduler_init();
    scheduler_start();

    task_create(shell_task, "shell");      /* pid 1 */
    task_create(server_task, "server");    /* pid 2 */
    task_create(client_task, "client");    /* pid 3 */
    task_create_user(user_entry, "user");  /* pid 4 */

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
