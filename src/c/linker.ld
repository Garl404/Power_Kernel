/* linker.ld - Power Kernel C 内核链接脚本（最小恒等映射版，输出扁平二进制） */
OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    . = 0x100000;

    .multiboot : { *(.multiboot) }
    .text      : { *(.text*) }
    .rodata    : { *(.rodata*) }
    .data      : { *(.data*) }
    _edata = .;
    .bss       : { *(COMMON) *(.bss*) }
    _end = .;
}
