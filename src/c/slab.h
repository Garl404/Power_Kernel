/* slab.h - slab 内核堆分配器（性能优化，0.5.1） */
#ifndef POWER_SLAB_H
#define POWER_SLAB_H

#include <stddef.h>

void  slab_init(void);
void *slab_alloc(size_t size);          /* 小对象 O(1) 分配 */
void  slab_free(void *ptr);

#endif /* POWER_SLAB_H */
