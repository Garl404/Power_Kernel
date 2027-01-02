/* linker.ld - Power Kernel C 内核链接脚本（高半区版，0.4.2）
 * 链接成 ELF（VMA 高半区 + LMA 物理），再用 objcopy 转扁平二进制。
 */
ENTRY(_start)

SECTIONS {
    . = 0x100000;

    .multiboot : { *(.multiboot) }
    .boot      : { *(.boot) }
    .user      : { *(.user) }
    .elf       : { *(.elf) }

    . = 0xFFFFFFFF80000000;

    .text   : AT(0x200000) { *(.text*) }
    .rodata : { *(.rodata*) }
    .data   : { *(.data*) }
    _edata = .;
    .bss    : { *(COMMON) *(.bss*) }
    _end = .;

    /* a.out kludge 需要的物理结束地址 */
    _edata_phys = _edata - 0xFFFFFFFF80000000 + 0x200000;
    _end_phys   = _end   - 0xFFFFFFFF80000000 + 0x200000;
}
