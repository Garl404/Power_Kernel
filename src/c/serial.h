/* serial.h - 串口（COM1）驱动（C 化） */
#ifndef POWER_SERIAL_H
#define POWER_SERIAL_H

void serial_init(void);
void serial_putc(char c);
void serial_puts(const char *s);

#endif /* POWER_SERIAL_H */
