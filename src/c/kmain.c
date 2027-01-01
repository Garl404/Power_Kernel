/* kmain.c - Power Kernel C 内核入口（0.4.2 高半区） */

void kmain(void) {
    volatile unsigned short *vga = (volatile unsigned short *)0xB8000;
    const char *msg = "Power Kernel 0.4.2 (C, high-half)";

    for (int i = 0; msg[i] != '\0'; i++) {
        vga[i] = (unsigned short)(0x0F00 | (unsigned char)msg[i]);
    }

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
