/* kmain.c - Power Kernel C 内核入口（0.4.6：调度器） */
#include "vga.h"
#include "serial.h"
#include "interrupt.h"
#include "memory.h"
#include "scheduler.h"

static void spin_delay(void) {
    for (volatile int i = 0; i < 200000; i++) {
    }
}

static void task_a(void) {
    for (;;) {
        serial_putc('A');
        vga_putc('A');
        spin_delay();
    }
}

static void task_b(void) {
    for (;;) {
        serial_putc('B');
        vga_putc('B');
        spin_delay();
    }
}

static void task_c(void) {
    for (;;) {
        serial_putc('C');
        vga_putc('C');
        spin_delay();
    }
}

void kmain(void) {
    vga_init();
    serial_init();
    vga_puts("Power Kernel 0.4.6 (C)\n");
    serial_puts("Power Kernel 0.4.6 (C) serial\n");
    serial_puts("scheduler: 3 tasks round-robin\n");

    interrupt_init();
    memory_init();
    scheduler_init();

    scheduler_start();      /* 先把当前 kmain 上下文注册为任务 0（空闲） */

    task_create(task_a, "A");
    task_create(task_b, "B");
    task_create(task_c, "C");

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
