; elf.asm - 内嵌的最小 ELF64 可执行文件（供 exec 演示，0.4.11）
; vaddr = 0xD00000（在恒等映射 [0,16MiB) 内，避开 buddy 区域）

BITS 64

section .elf
align 8

global elf_start
elf_start:
    ; ---- ELF 头（64 字节） ----
    db 0x7F, 'E', 'L', 'F'          ; magic
    db 2                            ; ELFCLASS64
    db 1                            ; 小端
    db 1                            ; 版本
    db 0, 0, 0, 0, 0, 0, 0, 0, 0    ; OSABI + ABI 版本 + padding（共 9 字节）
    dw 2                            ; ET_EXEC
    dw 0x3E                         ; EM_X86_64
    dd 1                            ; e_version
    dq 0xD00000                     ; e_entry
    dq elf_phdr - elf_start         ; e_phoff
    dq 0                            ; e_shoff
    dd 0                            ; e_flags
    dw 64                           ; e_ehsize
    dw 56                           ; e_phentsize
    dw 1                            ; e_phnum
    dw 0                            ; e_shentsize
    dw 0                            ; e_shnum
    dw 0                            ; e_shstrndx

elf_phdr:
    ; ---- 程序头（56 字节）：一个 PT_LOAD 段 ----
    dd 1                            ; p_type = PT_LOAD
    dd 5                            ; p_flags = R+X
    dq elf_code - elf_start         ; p_offset
    dq 0xD00000                     ; p_vaddr
    dq 0xD00000                     ; p_paddr
    dq elf_code_end - elf_code      ; p_filesz
    dq elf_code_end - elf_code      ; p_memsz
    dq 0x1000                       ; p_align

elf_code:
    ; ---- 代码：写 "elf" 然后退出（位置无关，用 RIP 相对） ----
    mov rax, 1                      ; SYS_WRITE
    lea rdi, [rel elf_msg]
    mov rsi, 4
    int 0x80
    mov rax, 0                      ; SYS_EXIT
    mov rdi, 0
    int 0x80
    jmp $
elf_msg:
    db "elf", 0
elf_code_end:
