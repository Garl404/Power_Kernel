/* elf.h - ELF64 加载器（最小版，0.4.11） */
#ifndef POWER_ELF_H
#define POWER_ELF_H

#include <stdint.h>

int elf_exec(uint8_t *elf);   /* 加载 ELF，在入口创建用户任务，返回 pid（-1 失败） */

#endif /* POWER_ELF_H */
