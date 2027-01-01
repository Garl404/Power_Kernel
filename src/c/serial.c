/* serial.c - 串口（COM1 @ 0x3F8）驱动实现 */
#include "serial.h"

#define COM1 0x3F8

static inline void outb(unsigned short port, unsigned char val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline unsigned char inb(unsigned short port) {
    unsigned char ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

void serial_init(void) {
    outb(COM1 + 1, 0x00);   /* 关闭中断 */
    outb(COM1 + 3, 0x80);   /* 使能 DLAB */
    outb(COM1 + 0, 0x03);   /* 分频低字节（38400 波特） */
    outb(COM1 + 1, 0x00);   /* 分频高字节 */
    outb(COM1 + 3, 0x03);   /* 8 数据位、无校验、1 停止位 */
    outb(COM1 + 2, 0xC7);   /* 使能并清空 FIFO */
    outb(COM1 + 4, 0x0B);   /* IRQ 使能、RTS/DSR 置位 */
}

void serial_putc(char c) {
    while ((inb(COM1 + 5) & 0x20) == 0) {
        /* 等待发送缓冲区空 */
    }
    outb(COM1, (unsigned char)c);
}

void serial_puts(const char *s) {
    while (*s) {
        serial_putc(*s++);
    }
}
