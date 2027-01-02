/* shell.c - 交互式 shell（0.5.2）：从键盘收命令、执行 */
#include "scheduler.h"
#include "vga.h"
#include "serial.h"

static int strcmp(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static void shell_puts(const char *s) {
    vga_puts(s);
    serial_puts(s);
}

static void spin_task(void) {
    for (;;) {   /* 纯忙等，CPU 密集，会被 MLFQ 降级 */
    }
}

void shell_task(void) {
    char buf[64];
    for (;;) {
        shell_puts("\nPowerKernel> ");
        ipc_recv(buf);

        if (strcmp(buf, "help") == 0) {
            shell_puts("help    show this help\n");
            shell_puts("about   about this kernel\n");
            shell_puts("version print version\n");
            shell_puts("clear   clear the screen\n");
            shell_puts("echo    echo a line\n");
            shell_puts("tasks   list tasks\n");
            shell_puts("spin    spawn busy task (MLFQ demote demo)\n");
        } else if (strcmp(buf, "about") == 0 || strcmp(buf, "version") == 0) {
            shell_puts("Power Kernel 0.5.2 (C)\n");
        } else if (strcmp(buf, "clear") == 0) {
            vga_clear();
        } else if (strcmp(buf, "echo") == 0) {
            shell_puts("echo\n");
        } else if (strcmp(buf, "tasks") == 0) {
            task_dump();
        } else if (strcmp(buf, "spin") == 0) {
            task_create(spin_task, "spin");
            shell_puts("spin task spawned\n");
        } else if (buf[0] != 0) {
            shell_puts("unknown: ");
            shell_puts(buf);
            shell_puts("\n");
        }
    }
}
