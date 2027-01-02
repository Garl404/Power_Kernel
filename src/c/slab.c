/* slab.c - slab 内核堆（0.5.1）：8 个对象缓存，小对象 O(1)。
 * 对象布局：[0..7] = 缓存索引（kfree 用），[8..] = 用户数据（空闲时存 next）。
 */
#include "slab.h"
#include "memory.h"

#define SLAB_CACHE_COUNT 8

static const size_t slab_sizes[SLAB_CACHE_COUNT] =
    { 16, 32, 64, 128, 256, 512, 1024, 2048 };

struct slab_cache {
    size_t obj_size;
    void  *free_list;
};

static struct slab_cache caches[SLAB_CACHE_COUNT];

static void slab_grow(struct slab_cache *c) {
    void *page = pmm_alloc();
    if (!page) {
        return;
    }
    size_t total = c->obj_size + 8;
    int count = 4096 / (int)total;
    for (int i = 0; i < count; i++) {
        uint8_t *obj = (uint8_t *)page + (size_t)i * total;
        *(uint64_t *)obj = (uint64_t)(c - caches);   /* 缓存索引 */
        *(void **)(obj + 8) = c->free_list;          /* next */
        c->free_list = obj;
    }
}

void slab_init(void) {
    for (int i = 0; i < SLAB_CACHE_COUNT; i++) {
        caches[i].obj_size = slab_sizes[i];
        caches[i].free_list = 0;
    }
}

void *slab_alloc(size_t size) {
    for (int i = 0; i < SLAB_CACHE_COUNT; i++) {
        if (caches[i].obj_size >= size) {
            struct slab_cache *c = &caches[i];
            if (!c->free_list) {
                slab_grow(c);
            }
            if (!c->free_list) {
                return 0;
            }
            void *obj = c->free_list;
            c->free_list = *(void **)((uint8_t *)obj + 8);
            return (uint8_t *)obj + 8;   /* 跳过索引头 */
        }
    }
    return 0;   /* 超过最大缓存，不支持（当前内核用不到） */
}

void slab_free(void *ptr) {
    if (!ptr) {
        return;
    }
    uint8_t *obj = (uint8_t *)ptr - 8;
    uint64_t ci = *(uint64_t *)obj;
    if (ci >= SLAB_CACHE_COUNT) {
        return;
    }
    struct slab_cache *c = &caches[ci];
    *(void **)(obj + 8) = c->free_list;
    c->free_list = obj;
}
