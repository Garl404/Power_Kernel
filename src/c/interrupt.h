/* interrupt.h - 中断（IDT / PIC / PIT）驱动（C 化，0.4.4） */
#ifndef POWER_INTERRUPT_H
#define POWER_INTERRUPT_H

#include <stdint.h>

void interrupt_init(void);
uint64_t interrupt_ticks(void);

#endif /* POWER_INTERRUPT_H */
