#!/bin/sh
set -e

mkdir -p build
nasm -f elf64 -o build/boot.o src/c/boot.asm
clang --target=x86_64-elf -ffreestanding -nostdlib -fno-stack-protector -fno-pic -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -c src/c/kmain.c -o build/kmain.o
ld.lld -T src/c/linker.ld -o build/kernel_c.elf build/boot.o build/kmain.o
llvm-objcopy -O binary build/kernel_c.elf build/kernel_c.bin
echo "Built build/kernel_c.bin (C kernel, 0.4.2 high-half)"

if [ "$1" = "run" ]; then
    qemu-system-x86_64 -kernel build/kernel_c.bin
fi
