#!/bin/sh
# Rebuilds docs/library.wasm after you change library.c or web.c. Needs clang and lld.
clang --target=wasm32 -O2 -std=c11 -Wall -Wextra -nostdlib -ffreestanding -fno-builtin -Isrc -Isrc/web \
  -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o docs/library.wasm src/library.c src/web/web.c
