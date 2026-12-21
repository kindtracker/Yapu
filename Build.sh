#!/bin/sh
set -e

lua Build.lua
cd Linuxium
lua Build.lua
cd ..

./yapu -FilePath Linuxium/linuxium.elf
gcc -IRuntime a.out.c -fsanitize=address,undefined Runtime/Runtime.c -o Linuxium.elf -g -O2
