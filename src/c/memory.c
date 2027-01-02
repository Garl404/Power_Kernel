/* memory.c - 内存管理实现（0.4.5）
 * PMM：位图，覆盖 Multiboot 内存映射里最大的可用区域。
 * 内核堆：固定区域上的首次适配自由链表。
 */
#include "memory.h"
#include "vga.h"
#include "serial.h"

#define PAGE_SIZE        4096
#define HEAP_BASE        0x300000    /* 内核堆基址（物理，恒等映射） */
#define HEAP_SIZE        0x100000    /* 1 MiB 内核堆 */
#define PMM_MAX_PAGES    262144      /* 最多 1 GiB（256K 页） */

/* Multiboot 信息结构（只用到需要的字段） */
struct mb_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;   /* 偏移 44 */
    uint32_t mmap_addr;     /* 偏移 48 */
} __attribute__((packed));

struct mb_mmap_entry {
    uint32_t size;
    uint64_t addr;
    uint64_t len;
    uint32_t type;
} __attribute__((packed));

extern uint32_t mb_magic;
extern uint64_t mb_info;

/* ---- PMM（位图） ---- */
static uint8_t  pmm_bitmap[PMM_MAX_PAGES / 8];
static uint64_t pmm_base;           /* 管理的物理基址 */
static uint64_t pmm_total_pages;    /* 管理的总页数 */
static uint64_t pmm_free_pages;

static inline void bitmap_set(uint64_t bit) {
    pmm_bitmap[bit / 8] |= (uint8_t)(1u << (bit % 8));
}
static inline void bitmap_clear(uint64_t bit) {
    pmm_bitmap[bit / 8] &= (uint8_t)~(1u << (bit % 8));
}
static inline int bitmap_test(uint64_t bit) {
    return (pmm_bitmap[bit / 8] >> (bit % 8)) & 1;
}

void *pmm_alloc(void) {
    for (uint64_t i = 0; i < pmm_total_pages; i++) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            pmm_free_pages--;
            return (void *)(pmm_base + i * PAGE_SIZE);
        }
    }
    return 0;   /* 无可用页 */
}

void pmm_free(void *page) {
    uint64_t addr = (uint64_t)page;
    if (addr < pmm_base || addr >= pmm_base + pmm_total_pages * PAGE_SIZE) {
        return;
    }
    uint64_t idx = (addr - pmm_base) / PAGE_SIZE;
    if (bitmap_test(idx)) {
        bitmap_clear(idx);
        pmm_free_pages++;
    }
}

size_t pmm_free_count(void) {
    return (size_t)pmm_free_pages;
}

/* ---- 内核堆（首次适配自由链表） ---- */
struct block_header {
    size_t size;                    /* 载荷大小 */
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
            /* 切分块 */
            if (cur->size >= size + sizeof(struct block_header) + 8) {
                struct block_header *split =
                    (struct block_header *)((uint8_t *)cur +
                                           sizeof(struct block_header) + size);
                split->size = cur->size - size - sizeof(struct block_header);
                split->next = cur->next;
                cur->size = size;
                cur->next = split;
            }
            /* 从链表移除 cur */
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
    /* 插入链表头（简单，不做合并） */
    hdr->next = heap_free;
    heap_free = hdr;
}

/* ---- 初始化 ---- */
void memory_init(void) {
    struct mb_info *mbi = (struct mb_info *)(uint64_t)mb_info;
    uint64_t best_addr = 0, best_len = 0;

    /* 解析 Multiboot 内存映射，找最大的可用区域 */
    if (mbi->flags & 0x40) {   /* mmap 有效 */
        uint32_t mmap_addr = mbi->mmap_addr;
        uint32_t mmap_len  = mbi->mmap_length;

        uint8_t *p = (uint8_t *)(uint64_t)mmap_addr;
        uint8_t *end = p + mmap_len;
        while (p < end) {
            struct mb_mmap_entry *e = (struct mb_mmap_entry *)p;
            if (e->type == 1 && e->len > best_len) {   /* 类型 1 = 可用 */
                best_addr = e->addr;
                best_len  = e->len;
            }
            p += e->size + 4;   /* size 字段本身是 4 字节，不计入 */
        }
    }

    if (best_len == 0) {
        /* 退化：用固定区域 [0x400000, 0x1000000) */
        best_addr = 0x400000;
        best_len  = 0xC00000;
    }

    /* 钳到内核之上，避免把内核本身分配出去 */
    if (best_addr < 0x400000) {
        uint64_t delta = 0x400000 - best_addr;
        best_addr = 0x400000;
        best_len  = (best_len > delta) ? (best_len - delta) : 0;
    }

    pmm_base = best_addr;
    pmm_total_pages = best_len / PAGE_SIZE;
    if (pmm_total_pages > PMM_MAX_PAGES) {
        pmm_total_pages = PMM_MAX_PAGES;
    }
    pmm_free_pages = pmm_total_pages;

    for (size_t i = 0; i < sizeof(pmm_bitmap); i++) {
        pmm_bitmap[i] = 0;
    }

    heap_init();
}
