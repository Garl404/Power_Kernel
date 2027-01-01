/* kmain.c - Power Kernel C 内核入口（0.4.3：C 版 VGA + 串口驱动） */
#include "vga.h"
#include "serial.h"

void kmain(void) {
    vga_init();
    serial_init();

    vga_puts("Power Kernel 0.4.3 (C)\n");
    vga_puts("VGA driver in C: OK\n");

    serial_puts("Power Kernel 0.4.3 (C) serial\n");
    serial_puts("serial driver in C: OK\n");

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
