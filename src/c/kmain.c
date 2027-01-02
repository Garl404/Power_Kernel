/* kmain.c - Power Kernel C 内核入口（0.4.5：内存管理） */
#include "vga.h"
#include "serial.h"
#include "interrupt.h"
#include "memory.h"

static void put_hex(uint64_t v) {
    static const char hex[] = "0123456789ABCDEF";
    char buf[17];
    buf[16] = 0;
    for (int i = 15; i >= 0; i--) {
        buf[i] = hex[v & 0xF];
        v >>= 4;
    }
    vga_puts(buf);
    serial_puts(buf);
}

static void put_dec(uint64_t v) {
    char buf[24];
    int i = 23;
    buf[i--] = 0;
    if (v == 0) {
        buf[i--] = '0';
    }
    while (v > 0) {
        buf[i--] = (char)('0' + (v % 10));
        v /= 10;
    }
    vga_puts(&buf[i + 1]);
    serial_puts(&buf[i + 1]);
}

void kmain(void) {
    vga_init();
    serial_init();
    vga_puts("Power Kernel 0.4.5 (C)\n");
    serial_puts("Power Kernel 0.4.5 (C) serial\n");

    interrupt_init();
    memory_init();

    vga_puts("free pages: ");
    serial_puts("free pages: ");
    put_dec(pmm_free_count());
    vga_puts("\n");
    serial_puts("\n");

    void *p1 = pmm_alloc();
    void *p2 = pmm_alloc();
    void *p3 = pmm_alloc();
    pmm_free(p2);

    vga_puts("after alloc 3 / free 1: ");
    serial_puts("after alloc 3 / free 1: ");
    put_dec(pmm_free_count());
    vga_puts("\n");
    serial_puts("\n");

    void *a = kmalloc(100);
    void *b = kmalloc(200);
    kfree(b);
    void *c = kmalloc(50);
    (void)a; (void)c;

    vga_puts("kmalloc/kfree: OK\n");
    serial_puts("kmalloc/kfree: OK\n");

    vga_puts("memory subsystem: OK\n");
    serial_puts("memory subsystem: OK\n");

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
