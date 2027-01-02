/* kmain.c - Power Kernel C 内核入口（0.4.4：中断 IDT/PIC/PIT） */
#include "vga.h"
#include "serial.h"
#include "interrupt.h"

void kmain(void) {
    vga_init();
    serial_init();

    vga_puts("Power Kernel 0.4.4 (C)\n");
    vga_puts("interrupts: enabled\n");
    vga_puts("type keys or wait for ticks...\n");

    serial_puts("Power Kernel 0.4.4 (C) serial\n");
    serial_puts("interrupts: enabled\n");

    interrupt_init();

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
