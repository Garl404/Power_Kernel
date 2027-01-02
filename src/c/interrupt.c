/* interrupt.c - 中断（IDT / PIC / PIT）驱动实现（0.4.4）
 * IDT 256 项、PIC 重映射到 32-47、PIT 100Hz；定时器 + 键盘中断处理。
 */
#include "interrupt.h"
#include "vga.h"
#include "serial.h"
#include "scheduler.h"

#define PIC1_CMD   0x20
#define PIC1_DATA  0x21
#define PIC2_CMD   0xA0
#define PIC2_DATA  0xA1
#define PIC_EOI    0x20
#define PIT_CMD    0x43
#define PIT_CH0    0x40
#define KB_DATA    0x60

#define KERNEL_CODE_SEL 0x08
#define IDT_GATE        0x8E   /* present + ring 0 + 32-bit interrupt gate */

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
extern uint64_t irq_stubs[16];

static volatile uint64_t tick_count = 0;

static void idt_set_gate(uint8_t num, uint64_t base, uint16_t sel, uint8_t flags) {
    idt[num].offset_low  = (uint16_t)(base & 0xFFFF);
    idt[num].selector    = sel;
    idt[num].ist         = 0;
    idt[num].type_attr   = flags;
    idt[num].offset_mid  = (uint16_t)((base >> 16) & 0xFFFF);
    idt[num].offset_high = (uint32_t)((base >> 32) & 0xFFFFFFFF);
    idt[num].zero        = 0;
}

void idt_install(uint8_t num, uint64_t base, uint8_t flags) {
    idt_set_gate(num, base, KERNEL_CODE_SEL, flags);
}

static void idt_load(void) {
    struct idt_ptr ptr;
    ptr.limit = (uint16_t)(sizeof(idt) - 1);
    ptr.base  = (uint64_t)&idt;
    __asm__ volatile ("lidt (%0)" : : "r"(&ptr) : "memory");
}

static void pic_init(void) {
    outb(PIC1_CMD, 0x11);    /* ICW1：初始化 + 需要 ICW4 */
    outb(PIC2_CMD, 0x11);
    outb(PIC1_DATA, 0x20);   /* ICW2：主片重映射到 32 */
    outb(PIC2_DATA, 0x28);   /* ICW2：从片重映射到 40 */
    outb(PIC1_DATA, 0x04);   /* ICW3：主片接从片（IRQ2） */
    outb(PIC2_DATA, 0x02);   /* ICW3：从片接主片 IRQ2 */
    outb(PIC1_DATA, 0x01);   /* ICW4：8086 模式 */
    outb(PIC2_DATA, 0x01);
    outb(PIC1_DATA, 0x00);   /* 取消所有屏蔽 */
    outb(PIC2_DATA, 0x00);
}

static void pit_init(void) {
    uint32_t divisor = 1193182 / 100;   /* 100 Hz */
    outb(PIT_CMD, 0x36);                /* 通道 0，模式 2（方波发生器） */
    outb(PIT_CH0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CH0, (uint8_t)((divisor >> 8) & 0xFF));
}

static void pic_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_CMD, PIC_EOI);
    }
    outb(PIC1_CMD, PIC_EOI);
}

static void timer_handler(void) {
    tick_count++;
    scheduler_tick();
}

/* 键盘 scancode（set 1）→ ASCII，简化的可打印映射 */
static char scancode_to_ascii(uint8_t sc) {
    static const char map[128] = {
        0,   0,   '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
        '-', '=', '\b', 0,   'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',
        'o', 'p', '[', ']', '\n', 0,  'a', 's', 'd', 'f', 'g', 'h',
        'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
        'b', 'n', 'm', ',', '.', '/', 0,   0,   0,   ' ', 0,   0,
        0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
        0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
        0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
        0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
        0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
        0,   0,   0,   0,   0,   0,   0,   0
    };
    if (sc < 128) {
        return map[sc];
    }
    return 0;
}

static char kbd_buf[64];
static int  kbd_len = 0;

#define SHELL_PID 1

static void keyboard_handler(void) {
    uint8_t sc = inb(KB_DATA);
    if (sc & 0x80) {
        return;                    /* 按键释放 */
    }
    char ch = scancode_to_ascii(sc);
    if (ch == '\n') {
        kbd_buf[kbd_len] = 0;
        vga_putc('\n');
        serial_putc('\n');
        ipc_send(SHELL_PID, kbd_buf);   /* 整行发给 shell */
        kbd_len = 0;
    } else if (ch == '\b') {
        if (kbd_len > 0) {
            kbd_len--;
            vga_putc('\b');
            serial_putc('\b');
        }
    } else if (ch) {
        if (kbd_len < 63) {
            kbd_buf[kbd_len++] = ch;
            vga_putc(ch);
            serial_putc(ch);
        }
    }
}

void c_isr_handler(uint64_t vector) {
    if (vector == 32) {
        pic_eoi(0);
        timer_handler();
    } else if (vector == 33) {
        pic_eoi(1);
        keyboard_handler();
    }
}

uint64_t interrupt_ticks(void) {
    return tick_count;
}

void interrupt_init(void) {
    for (int i = 0; i < 16; i++) {
        idt_set_gate((uint8_t)(32 + i), irq_stubs[i], KERNEL_CODE_SEL, IDT_GATE);
    }
    pic_init();
    pit_init();
    idt_load();
    __asm__ volatile ("sti");
}
