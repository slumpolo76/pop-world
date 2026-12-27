#!/bin/sh
# Requires clang, ld.lld, llvm-objcopy and python3.
# Converted graphics and audio are in data/ and src/splashdata.c: the original files (assets_in/) are not needed.
# To regenerate them (with the originals) delete the files in data/ (also needs numpy, scipy, Pillow, lz4, ffmpeg).
set -e
cd "$(dirname "$0")"; mkdir -p build; python3 tools/level.py; [ -f data/assets.s ] || python3 tools/art.py
T="--target=arm-none-eabi -mcpu=arm7tdmi -Wall -Wno-misleading-indentation -Wno-dangling-else -Wno-parentheses"; F="-ffreestanding -fno-builtin"
[ -f data/MUSICF.bin ] || python3 tools/music.py
[ -f data/FINALE.bin ] || python3 tools/finale.py
OC=$(command -v llvm-objcopy || command -v llvm-objcopy-18)
clang $T -c src/crt0.s -o build/crt0.o; clang $T -c data/assets.s -o build/assets.o
for f in main levels splashdata; do clang $T $F -mthumb -O2 -c src/$f.c -o build/$f.o; done
clang $T -marm -O2 -c src/runtime.c -o build/runtime.o
ld.lld -T src/gba.ld build/crt0.o build/main.o build/levels.o build/splashdata.o build/assets.o build/runtime.o -o build/gioco.elf
$OC -O binary build/gioco.elf pop_world.gba; python3 tools/fix.py pop_world.gba; ls -l pop_world.gba
