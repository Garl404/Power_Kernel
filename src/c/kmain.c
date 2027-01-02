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
    vga_puts("Power Kernel 0.5.2 (C)\n");
    serial_puts("Power Kernel 0.5.2 (C) serial\n");
    serial_puts("buddy + slab + MLFQ scheduler\n");

    interrupt_init();
    memory_init();
    {
        /* buddy 自检：分配/释放后空闲页数应复原（验证分裂+合并） */
        size_t before = pmm_free_count();
        void *p1 = pmm_alloc();
        void *p2 = pmm_alloc();
        pmm_free(p2);
        void *p3 = pmm_alloc();
        pmm_free(p1);
        pmm_free(p3);
        serial_puts("[buddy test: ");
        serial_puts((pmm_free_count() == before) ? "PASS" : "FAIL");
        serial_puts("]\n");
    }
    {
        /* slab 自检：不同大小对象分配/释放/再分配 */
        void *a = kmalloc(8);
        void *b = kmalloc(100);
        void *c = kmalloc(1000);
        void *d = kmalloc(40);
        kfree(b);
        kfree(d);
        void *b2 = kmalloc(100);
        void *d2 = kmalloc(40);
        int ok = (a && b && c && d && b2 && d2) &&
                 (b2 == b) && (d2 == d);   /* 复用刚释放的对象 */
        kfree(a);
        kfree(c);
        kfree(b2);
        kfree(d2);
        serial_puts("[slab test: ");
        serial_puts(ok ? "PASS" : "FAIL");
        serial_puts("]\n");
    }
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
