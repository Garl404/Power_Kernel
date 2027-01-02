/* memory.c - 内存管理（0.5.1）：buddy 物理页 + slab 内核堆 */
#include "memory.h"
#include "buddy.h"
#include "slab.h"

/* ---- 物理页：委托给 buddy 分配器 ---- */
void *pmm_alloc(void) {
    return buddy_alloc(0);
}
void pmm_free(void *page) {
    buddy_free(page, 0);
}
size_t pmm_free_count(void) {
    return buddy_free_count();
}

/* ---- 内核堆：委托给 slab 分配器 ---- */
void *kmalloc(size_t size) {
    return slab_alloc(size);
}
void kfree(void *ptr) {
    slab_free(ptr);
}

/* ---- 初始化 ---- */
void memory_init(void) {
    buddy_init();
    slab_init();
}
