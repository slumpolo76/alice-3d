#!/bin/sh
# Requires clang, ld.lld, llvm-objcopy and python3 with numpy and scipy.
# Converted graphics and audio are in data/ and src/splashdata.c: the original sheets and MP3 (assets_in/) are not needed.
# To regenerate them (with the originals) delete the matching .s file in data/ (also needs gcc, Pillow, ffmpeg).
set -e
cd "$(dirname "$0")"; mkdir -p build data; python3 tools/gen.py; python3 tools/level.py; [ -f data/assets.s ] || python3 tools/art.py; [ -f data/intro.s ] || python3 tools/intro.py; [ -f data/music.s ] || python3 tools/music.py; [ -f src/splashdata.c ] || python3 tools/splash.py
T="--target=arm-none-eabi -mcpu=arm7tdmi -Wall -Wno-misleading-indentation -Wno-dangling-else -Wno-unused-function"; F="-ffreestanding -fno-builtin"
OC=$(command -v llvm-objcopy || command -v llvm-objcopy-18)
for f in crt0 texloop; do clang $T -c src/$f.s -o build/$f.o; done
clang $T -c data/assets.s -o build/assets.o; clang $T -c data/intro.s -o build/intro.o; clang $T -c data/music.s -o build/music.o
for f in tables level main game splashdata; do clang $T $F -mthumb -O2 -c src/$f.c -o build/$f.o; done
clang $T -marm -O2 -c src/runtime.c -o build/runtime_rom.o
$OC --rename-section .text=.iwram.rt build/runtime_rom.o build/runtime.o
clang $T $F -marm -O2 -fno-inline-functions -c src/render.c -o build/render_rom.o
$OC --rename-section .text=.iwram.render build/render_rom.o build/render.o
ld.lld -T src/gba.ld build/crt0.o build/main.o build/game.o build/render.o build/tables.o build/level.o build/assets.o build/intro.o build/music.o build/splashdata.o build/runtime.o build/texloop.o -o build/alice.elf
$OC -O binary build/alice.elf alice3d.gba; python3 tools/fix.py alice3d.gba; ls -l alice3d.gba
