@echo off
setlocal

set NASM=nasm
set QEMU=qemu-system-x86_64
set CFLAGS=--target=x86_64-elf -ffreestanding -nostdlib -fno-stack-protector -fno-pic -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -Isrc\c

if not exist build mkdir build
%NASM% -f elf64 -o build\boot.o src\c\boot.asm
if errorlevel 1 exit /b 1
%NASM% -f elf64 -o build\int.o src\c\int.asm
if errorlevel 1 exit /b 1
%NASM% -f elf64 -o build\switch.o src\c\switch.asm
if errorlevel 1 exit /b 1
%NASM% -f elf64 -o build\syscall_stub.o src\c\syscall.asm
if errorlevel 1 exit /b 1
%NASM% -f elf64 -o build\user.o src\c\user.asm
if errorlevel 1 exit /b 1
%NASM% -f elf64 -o build\elf_bin.o src\c\elf.asm
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\kmain.c -o build\kmain.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\vga.c -o build\vga.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\serial.c -o build\serial.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\interrupt.c -o build\interrupt.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\memory.c -o build\memory.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\buddy.c -o build\buddy.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\slab.c -o build\slab.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\scheduler.c -o build\scheduler.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\vmm.c -o build\vmm.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\syscall.c -o build\syscall.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\shell.c -o build\shell.o
if errorlevel 1 exit /b 1
clang %CFLAGS% -c src\c\elf.c -o build\elf.o
if errorlevel 1 exit /b 1
ld.lld -T src\c\linker.ld -o build\kernel_c.elf build\boot.o build\int.o build\switch.o build\syscall_stub.o build\user.o build\elf_bin.o build\kmain.o build\vga.o build\serial.o build\interrupt.o build\memory.o build\buddy.o build\slab.o build\scheduler.o build\vmm.o build\syscall.o build\shell.o build\elf.o
if errorlevel 1 exit /b 1
llvm-objcopy -O binary build\kernel_c.elf build\kernel_c.bin
if errorlevel 1 exit /b 1
echo Built build\kernel_c.bin (C kernel, high-half)

if "%1"=="run" %QEMU% -kernel build\kernel_c.bin
