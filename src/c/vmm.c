/* vmm.c - 虚拟内存管理（最小版，0.4.10）
 * 页表都在恒等映射 [0,16MiB) 内，可直接用物理地址访问。
 */
#include "vmm.h"
#include "memory.h"

uint64_t vmm_current(void) {
    uint64_t cr3;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

void vmm_switch(uint64_t cr3) {
    __asm__ volatile ("mov %0, %%cr3" : : "r"(cr3) : "memory");
}

uint64_t vmm_new_space(void) {
    void *page = pmm_alloc();
    if (!page) {
        return 0;
    }
    uint64_t new_pml4 = (uint64_t)page;
    uint64_t *np = (uint64_t *)new_pml4;
    for (int i = 0; i < 512; i++) {
        np[i] = 0;
    }
    /* 复制内核映射：PML4[0] 恒等 + PML4[511] 高半区 */
    uint64_t *cp = (uint64_t *)vmm_current();
    np[0]   = cp[0];
    np[511] = cp[511];
    return new_pml4;
}
