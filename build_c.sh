#!/bin/sh
set -e

CFLAGS="--target=x86_64-elf -ffreestanding -nostdlib -fno-stack-protector -fno-pic -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -Isrc/c"

mkdir -p build
nasm -f elf64 -o build/boot.o src/c/boot.asm
nasm -f elf64 -o build/int.o src/c/int.asm
nasm -f elf64 -o build/switch.o src/c/switch.asm
nasm -f elf64 -o build/syscall_stub.o src/c/syscall.asm
nasm -f elf64 -o build/user.o src/c/user.asm
nasm -f elf64 -o build/elf_bin.o src/c/elf.asm
for f in src/c/*.c; do
    obj="build/$(basename "$f" .c).o"
    clang $CFLAGS -c "$f" -o "$obj"
done
ld.lld -T src/c/linker.ld -o build/kernel_c.elf build/*.o
llvm-objcopy -O binary build/kernel_c.elf build/kernel_c.bin
echo "Built build/kernel_c.bin (C kernel, high-half)"

if [ "$1" = "run" ]; then
    qemu-system-x86_64 -kernel build/kernel_c.bin
fi
