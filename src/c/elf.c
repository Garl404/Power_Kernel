/* elf.c - ELF64 加载器（最小版，0.4.11）：解析头、加载 PT_LOAD 段、创建用户任务 */
#include "elf.h"
#include "scheduler.h"

struct elf_header {
    uint8_t  ident[16];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint32_t flags;
    uint16_t ehsize;
    uint16_t phentsize;
    uint16_t phnum;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;
} __attribute__((packed));

struct elf_phdr {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t vaddr;
    uint64_t paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t align;
} __attribute__((packed));

int elf_exec(uint8_t *elf) {
    struct elf_header *h = (struct elf_header *)elf;
    if (h->ident[0] != 0x7F || h->ident[1] != 'E' ||
        h->ident[2] != 'L'  || h->ident[3] != 'F') {
        return -1;
    }

    for (int i = 0; i < h->phnum; i++) {
        struct elf_phdr *p =
            (struct elf_phdr *)(elf + h->phoff + (uint64_t)i * h->phentsize);
        if (p->type != 1) {          /* 只要 PT_LOAD */
            continue;
        }
        uint8_t *dst = (uint8_t *)p->vaddr;
        uint8_t *src = elf + p->offset;
        for (uint64_t j = 0; j < p->filesz; j++) {
            dst[j] = src[j];
        }
        for (uint64_t j = p->filesz; j < p->memsz; j++) {
            dst[j] = 0;              /* bss 清零 */
        }
    }

    /* 在 ELF 入口创建用户任务 */
    return task_create_user((void (*)(void))(uintptr_t)h->entry, "elf");
}
