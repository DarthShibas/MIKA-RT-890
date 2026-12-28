#!/bin/bash
# Builds MIKA_v3.11_RT-890.bin. Needs clang, lld, llvm and make (made with clang 18), and Python 3.
set -e
cd "$(dirname "$0")"
T=$PWD/toolchain; chmod +x "$T/cc"
make clean >/dev/null 2>&1 || true
clang --target=thumbv7em-none-eabi -mfloat-abi=soft -isystem "$T/include" -ffreestanding -Oz -fomit-frame-pointer -ffunction-sections -c "$T/mini.c" -o "$T/mini.o"
make CC="$T/cc" LD="$T/cc" AS="$T/cc -mcpu=cortex-m4 -mthumb -c -x assembler-with-cpp" ASFLAGS= OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump SIZE=llvm-size "$@"
cp firmware.bin MIKA_v3.11_RT-890.bin
