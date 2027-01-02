/* vmm.h - 虚拟内存管理（最小版，0.4.10） */
#ifndef POWER_VMM_H
#define POWER_VMM_H

#include <stdint.h>

uint64_t vmm_new_space(void);            /* 新建地址空间，返回 PML4 物理地址 */
void     vmm_switch(uint64_t cr3);       /* 切换 CR3 */
uint64_t vmm_current(void);              /* 读当前 CR3 */

#endif /* POWER_VMM_H */
