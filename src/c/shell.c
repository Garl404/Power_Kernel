/* shell.c - 交互式 shell（0.4.9）：从键盘收命令、执行 */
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
        } else if (strcmp(buf, "about") == 0 || strcmp(buf, "version") == 0) {
            shell_puts("Power Kernel 0.4.9 (C)\n");
        } else if (strcmp(buf, "clear") == 0) {
            vga_clear();
        } else if (strcmp(buf, "echo") == 0) {
            shell_puts("echo\n");
        } else if (strcmp(buf, "tasks") == 0) {
            task_dump();
        } else if (buf[0] != 0) {
            shell_puts("unknown: ");
            shell_puts(buf);
            shell_puts("\n");
        }
    }
}
