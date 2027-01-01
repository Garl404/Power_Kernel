/* kmain.c - Power Kernel C 内核入口（0.4.1 C 化管线验证） */

void kmain(void) {
    volatile unsigned short *vga = (volatile unsigned short *)0xB8000;
    const char *msg = "Power Kernel 0.4.1 (C)";

    for (int i = 0; msg[i] != '\0'; i++) {
        vga[i] = (unsigned short)(0x0F00 | (unsigned char)msg[i]);
    }

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
