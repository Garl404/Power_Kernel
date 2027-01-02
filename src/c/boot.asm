; boot.asm - Power Kernel C 化引导（高半区版，0.4.2）
; 复用现有 kernel.asm 的架构：boot 在 0x100000（低），C 内核在
; KERNEL_PMA（物理 0x200000）/ KERNEL_VMA（虚拟高半区）。

BITS 32

KERNEL_VMA equ 0xFFFFFFFF80000000
KERNEL_PMA equ 0x200000

MB_MAGIC    equ 0x1BADB002
MB_FLAGS    equ 0x10003                  ; page-align + memory-info + a.out kludge
MB_CHECKSUM equ -(MB_MAGIC + MB_FLAGS)

extern kmain
extern _edata_phys
extern _end_phys
extern stack_top

section .multiboot
align 4
mb_header:
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM
    dd mb_header                        ; header_addr
    dd mb_header                        ; load_addr
    dd _edata_phys                      ; load_end_addr（物理）
    dd _end_phys                        ; bss_end_addr（物理）
    dd _start                           ; entry_addr

section .boot
global _start
_start:
    cli
    cld
    mov esp, boot_stack_top
    mov [mb_magic], eax          ; 保存 Multiboot magic
    mov [mb_info], ebx           ; 保存 Multiboot info 指针

    ; 检查长模式支持
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long
    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz .no_long

    ; 清零页表（5 张表：pml4 + 4 张下级表 = 20 KiB = 5120 dwords）
    mov edi, pml4
    mov ecx, 5120
    xor eax, eax
    rep stosd

    ; PML4[0] -> 恒等映射，PML4[511] -> 高半区
    mov eax, pml4
    mov dword [eax], pdpt_low + 7        ; 恒等（present|writable|user）
    mov dword [eax + 511 * 8], pdpt_high + 3  ; 高半区（present|writable）

    ; pdpt_low[0] -> pd_low（加用户位，让恒等映射 [0,16MiB) 对 ring3 可访问）
    mov eax, pdpt_low
    mov dword [eax], pd_low + 7

    ; pd_low：恒等映射 [0, 16 MiB)（8 × 2 MiB 大页，用户可访问）
    xor eax, eax
    mov edi, pd_low
    mov ecx, 8
.fill_low:
    mov edx, eax
    shl edx, 21
    or edx, 0x87
    mov [edi], edx
    mov dword [edi + 4], 0
    add edi, 8
    inc eax
    loop .fill_low

    ; pdpt_high[510] -> pd_high
    mov eax, pdpt_high
    mov dword [eax + 510 * 8], pd_high + 3

    ; pd_high[0] -> KERNEL_PMA（2 MiB 大页）
    mov eax, pd_high
    mov dword [eax], KERNEL_PMA | 0x83
    mov dword [eax + 4], 0

    mov eax, pml4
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
    jmp 0x08:in_long_mode

.no_long:
    mov byte [0xB8000], 'X'
    cli
    hlt
    jmp .no_long

BITS 64
in_long_mode:
    mov rax, long_mode_entry
    jmp rax

; ---- 低内存数据：GDT、页表、引导栈 ----
global gdt64
global tss_desc
gdt64:
    dq 0                              ; 0x00 null
    dq 0x00AF9A000000FFFF             ; 0x08 内核代码段
    dq 0x00AF92000000FFFF             ; 0x10 内核数据段
    dq 0x00AFF2000000FFFF             ; 0x18 用户数据段（DPL3）
    dq 0x00AFFA000000FFFF             ; 0x20 用户代码段（DPL3）
tss_desc:
    dw 0x67                           ; TSS 描述符（0x28），limit
    dw 0                              ; base[15:0]（运行时填充）
    db 0                              ; base[23:16]
    db 0x89                           ; access：present + DPL0 + 64-bit TSS
    db 0x00                           ; flags
    db 0                              ; base[31:24]
    dd 0                              ; base[63:32]
    dd 0                              ; 保留
gdt64_end:
gdt64_desc:
    dw gdt64_end - gdt64 - 1
    dd gdt64

align 4096
pml4:      resb 4096
pdpt_low:  resb 4096
pd_low:    resb 4096
pdpt_high: resb 4096
pd_high:   resb 4096
boot_stack: resb 4096
boot_stack_top:

global mb_magic
global mb_info
mb_magic: resd 1
mb_info:  resq 1

; ---- 高半区内核入口 ----
section .text
global long_mode_entry
long_mode_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    mov rsp, stack_top
    cld
    call kmain
.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16
stack:
    resb 16384
stack_top:
