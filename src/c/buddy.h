/* buddy.h - buddy 物理页分配器（性能优化，0.5.0） */
#ifndef POWER_BUDDY_H
#define POWER_BUDDY_H

#include <stdint.h>
#include <stddef.h>

void   buddy_init(void);
void  *buddy_alloc(uint32_t order);          /* 分配 2^order 页 */
void   buddy_free(void *page, uint32_t order);
size_t buddy_free_count(void);

#endif /* POWER_BUDDY_H */
