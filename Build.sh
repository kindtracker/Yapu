#!/bin/sh
set -e

lua Build.lua
cd Linuxium
lua Build.lua
cd ..

./yapu -FilePath Linuxium/linuxium.elf
gcc -IRuntime -fsanitize=address,undefined a.out.c Runtime/Runtime.c -o Linuxium.elf -g
