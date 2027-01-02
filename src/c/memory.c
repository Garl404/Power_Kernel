/* memory.c - 内存管理（0.5.0）：buddy 物理页 + 内核堆（自由链表） */
#include "memory.h"
#include "buddy.h"

#define PAGE_SIZE  4096
#define HEAP_BASE  0x300000    /* 内核堆基址（恒等映射内） */
#define HEAP_SIZE  0x100000    /* 1 MiB */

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

/* ---- 内核堆（首次适配自由链表，下一版换 slab） ---- */
struct block_header {
    size_t size;
    struct block_header *next;
};

static struct block_header *heap_free = 0;

static void heap_init(void) {
    heap_free = (struct block_header *)HEAP_BASE;
    heap_free->size = HEAP_SIZE - sizeof(struct block_header);
    heap_free->next = 0;
}

void *kmalloc(size_t size) {
    if (size == 0) {
        size = 1;
    }
    size = (size + 7) & ~(size_t)7;   /* 8 字节对齐 */

    struct block_header *prev = 0;
    struct block_header *cur = heap_free;
    while (cur) {
        if (cur->size >= size) {
            if (cur->size >= size + sizeof(struct block_header) + 8) {
                struct block_header *split =
                    (struct block_header *)((uint8_t *)cur +
                                           sizeof(struct block_header) + size);
                split->size = cur->size - size - sizeof(struct block_header);
                split->next = cur->next;
                cur->size = size;
                cur->next = split;
            }
            if (prev) {
                prev->next = cur->next;
            } else {
                heap_free = cur->next;
            }
            return (void *)((uint8_t *)cur + sizeof(struct block_header));
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;   /* 堆耗尽 */
}

void kfree(void *ptr) {
    if (!ptr) {
        return;
    }
    struct block_header *hdr =
        (struct block_header *)((uint8_t *)ptr - sizeof(struct block_header));
    hdr->next = heap_free;
    heap_free = hdr;
}

/* ---- 初始化 ---- */
void memory_init(void) {
    buddy_init();
    heap_init();
}
