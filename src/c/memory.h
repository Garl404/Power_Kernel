/* memory.h - 内存管理（PMM + 内核堆，C 化，0.4.5） */
#ifndef POWER_MEMORY_H
#define POWER_MEMORY_H

#include <stdint.h>
#include <stddef.h>

void   memory_init(void);
void  *pmm_alloc(void);              /* 分配一个物理页（4 KiB） */
void   pmm_free(void *page);
size_t pmm_free_count(void);

void  *kmalloc(size_t size);         /* 内核堆分配 */
void   kfree(void *ptr);

#endif /* POWER_MEMORY_H */
