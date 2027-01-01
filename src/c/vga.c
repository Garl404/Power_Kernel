/* vga.c - VGA 文本模式驱动实现（0x03 彩色文本模式） */
#include "vga.h"

#define VGA_MEMORY ((volatile unsigned short *)0xB8000)

static int row = 0;
static int col = 0;
static unsigned char color = (VGA_COLOR_WHITE << 4) | VGA_COLOR_BLACK;

static void vga_scroll_up(void) {
    for (int y = 0; y < VGA_HEIGHT - 1; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_MEMORY[y * VGA_WIDTH + x] = VGA_MEMORY[(y + 1) * VGA_WIDTH + x];
        }
    }
    for (int x = 0; x < VGA_WIDTH; x++) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + x] =
            (unsigned short)((color << 8) | ' ');
    }
}

static void vga_newline(void) {
    col = 0;
    if (++row >= VGA_HEIGHT) {
        row = VGA_HEIGHT - 1;
        vga_scroll_up();
    }
}

void vga_init(void) {
    row = 0;
    col = 0;
    color = (VGA_COLOR_WHITE << 4) | VGA_COLOR_BLACK;
    vga_clear();
}

void vga_clear(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_MEMORY[i] = (unsigned short)((color << 8) | ' ');
    }
    row = 0;
    col = 0;
}

void vga_set_color(unsigned char fg, unsigned char bg) {
    color = (unsigned char)((bg << 4) | (fg & 0x0F));
}

void vga_putc(char c) {
    if (c == '\n') {
        vga_newline();
        return;
    }
    if (c == '\r') {
        col = 0;
        return;
    }
    if (c == '\b') {
        if (col > 0) {
            col--;
            VGA_MEMORY[row * VGA_WIDTH + col] =
                (unsigned short)((color << 8) | ' ');
        }
        return;
    }
    if (col >= VGA_WIDTH) {
        vga_newline();
    }
    VGA_MEMORY[row * VGA_WIDTH + col] =
        (unsigned short)((color << 8) | (unsigned char)c);
    col++;
}

void vga_puts(const char *s) {
    while (*s) {
        vga_putc(*s++);
    }
}
