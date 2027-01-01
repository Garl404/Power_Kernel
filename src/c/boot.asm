; boot.asm - Power Kernel C 化引导（最小恒等映射版）
; 用 a.out kludge（和现有 kernel.asm 一致），QEMU 按扁平二进制加载。

BITS 32

MB_MAGIC    equ 0x1BADB002
MB_FLAGS    equ 0x10003                  ; page-align + memory-info + a.out kludge
MB_CHECKSUM equ -(MB_MAGIC + MB_FLAGS)

extern kmain
extern _edata
extern _end

section .multiboot
align 4
mb_header:
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM
    dd mb_header                        ; header_addr
    dd mb_header                        ; load_addr
    dd _edata                           ; load_end_addr
    dd _end                             ; bss_end_addr
    dd _start                           ; entry_addr

section .text
global _start
_start:
    cli
    mov esp, stack_top

    ; 检查长模式支持
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long
    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz .no_long

    ; 4 级页表，恒等映射前 16 MiB（2 MiB 大页）
    ; pml4 @ 0x9000, pdpt @ 0xA000, pd @ 0xB000
    mov edi, 0x9000
    mov ecx, 4096
    xor eax, eax
    rep stosd

    mov dword [0x9000], 0xA003          ; PML4[0] -> PDPT (present|writable)
    mov dword [0xA000], 0xB003          ; PDPT[0] -> PD   (present|writable)
    mov edi, 0xB000
    mov ecx, 8
    xor eax, eax
.fill_pd:
    mov edx, eax
    shl edx, 21
    or edx, 0x83                        ; present|writable|huge
    mov [edi], edx
    mov dword [edi + 4], 0
    add edi, 8
    inc eax
    loop .fill_pd

    mov eax, 0x9000
    mov cr3, eax

    mov eax, cr4
    or eax, 0x20                        ; PAE
    mov cr4, eax

    mov ecx, 0xC0000080
    rdmsr
    or eax, 0x100                       ; EFER.LME
    wrmsr

    mov eax, cr0
    or eax, 0x80010001                  ; PG | PE
    mov cr0, eax

    lgdt [gdt64_desc]
    jmp 0x08:.long_mode

.no_long:
    mov byte [0xB8000], 'X'
    cli
    hlt
    jmp .no_long

BITS 64
.long_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    mov rsp, stack_top

    call kmain

.hang:
    cli
    hlt
    jmp .hang

section .rodata
gdt64:
    dq 0
    dq 0x00AF9A000000FFFF               ; 内核代码段 0x08
    dq 0x00AF92000000FFFF               ; 内核数据段 0x10
gdt64_end:
gdt64_desc:
    dw gdt64_end - gdt64 - 1
    dd gdt64

section .bss
align 16
stack:
    resb 16384
stack_top:
