#!/bin/sh
# Builds AppRecipes.AnimGuard.asi and its test. The 32-bit clang of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -shared -static -s -o AppRecipes.AnimGuard.asi anim_guard.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -Wl,--image-base=0x400000,--no-dynamicbase -o test_anim_guard.exe test_anim_guard.c
