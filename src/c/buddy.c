/* buddy.c - buddy 物理页分配器（0.5.0）：O(1)/O(log n)，替换位图线性扫描。
 * 区域 [BUDDY_BASE, BUDDY_BASE + BUDDY_SIZE)，在恒等映射 [0,16MiB) 内。
 * 空闲链表用「页号」串联，next 指针存在空闲块的首个页里。
 */
#include "buddy.h"

#define BUDDY_BASE      0x400000    /* 4 MiB */
#define BUDDY_SIZE      0x800000    /* 8 MiB = 2048 页 */
#define BUDDY_PAGE      4096
#define BUDDY_MAX_ORDER 11          /* 2^11 = 2048 页 */
#define BUDDY_PAGES     (BUDDY_SIZE / BUDDY_PAGE)
#define BUDDY_NONE      0xFFFFFFFFu

static uint32_t buddy_heads[BUDDY_MAX_ORDER + 1];
static uint64_t free_pages;

static void *page_addr(uint32_t idx) {
    return (void *)(uint64_t)(BUDDY_BASE + (uint64_t)idx * BUDDY_PAGE);
}
static uint32_t page_next(uint32_t idx) {
    return *(uint32_t *)page_addr(idx);
}
static void page_set_next(uint32_t idx, uint32_t nxt) {
    *(uint32_t *)page_addr(idx) = nxt;
}

void buddy_init(void) {
    for (int i = 0; i <= BUDDY_MAX_ORDER; i++) {
        buddy_heads[i] = BUDDY_NONE;
    }
    buddy_heads[BUDDY_MAX_ORDER] = 0;   /* 整个区域一块 */
    free_pages = BUDDY_PAGES;
}

void *buddy_alloc(uint32_t order) {
    if (order > BUDDY_MAX_ORDER) {
        return 0;
    }
    /* 找最小可满足的空闲阶 */
    uint32_t o = order;
    while (o <= BUDDY_MAX_ORDER && buddy_heads[o] == BUDDY_NONE) {
        o++;
    }
    if (o > BUDDY_MAX_ORDER) {
        return 0;
    }
    uint32_t idx = buddy_heads[o];
    buddy_heads[o] = page_next(idx);
    /* 逐级分裂到目标阶 */
    while (o > order) {
        o--;
        uint32_t buddy = idx + (1u << o);
        page_set_next(buddy, buddy_heads[o]);
        buddy_heads[o] = buddy;
    }
    free_pages -= (1u << order);
    return page_addr(idx);
}

void buddy_free(void *page, uint32_t order) {
    if (order > BUDDY_MAX_ORDER) {
        return;
    }
    uint32_t orig = order;
    uint32_t idx = (uint32_t)(((uint64_t)page - BUDDY_BASE) / BUDDY_PAGE);
    /* 合并空闲伙伴 */
    while (order < BUDDY_MAX_ORDER) {
        uint32_t buddy = idx ^ (1u << order);
        uint32_t prev = BUDDY_NONE;
        uint32_t cur = buddy_heads[order];
        int found = 0;
        while (cur != BUDDY_NONE) {
            if (cur == buddy) {
                if (prev == BUDDY_NONE) {
                    buddy_heads[order] = page_next(cur);
                } else {
                    page_set_next(prev, page_next(cur));
                }
                found = 1;
                break;
            }
            prev = cur;
            cur = page_next(cur);
        }
        if (!found) {
            break;
        }
        if (buddy < idx) {
            idx = buddy;
        }
        order++;
    }
    page_set_next(idx, buddy_heads[order]);
    buddy_heads[order] = idx;
    free_pages += (1u << orig);
}

size_t buddy_free_count(void) {
    return (size_t)free_pages;
}
