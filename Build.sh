#!/bin/sh
set -e

echo "[1/4] Compiling Yapu"
lua Build.lua
cd Linuxium
echo "[2/4] Compiling Linuxium"
lua Build.lua
cd ..

echo "[3/4] Translating ARM machine code into C..."
./yapu -FilePath Linuxium/linuxium.elf
echo "[4/4] Compiling generated C code"
gcc -IRuntime a.out.c -fsanitize=address,undefined Runtime/Runtime.c -o Linuxium.elf -g -O0
echo "Done"
