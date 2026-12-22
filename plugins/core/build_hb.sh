#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
TC=/home/claude/llvm-mingw/bin; CXX=$TC/x86_64-w64-mingw32-g++; CC=$TC/x86_64-w64-mingw32-gcc
OUT=build/x64; mkdir -p $OUT/obj_hb
python3 tools/gen_proxy_def.py src/sdl2_orig.def "$OUT/proxy.def"
$TC/llvm-dlltool -m i386:x86-64 -d src/sdl2_orig.def -l "$OUT/libSDL2_orig.a"
$CXX -std=c++17 -O2 -DNDEBUG -DUNICODE -D_UNICODE -DSDL_MAIN_HANDLED -Ithird_party -Ithird_party/SDL2 -c src/loader.cpp -o $OUT/obj_hb/loader.o
$CXX -shared -static -s -o $OUT/SDL2.dll $OUT/obj_hb/loader.o $OUT/proxy.def -luser32
OBJS=""
for s in third_party/minhook/src/hook.c third_party/minhook/src/buffer.c third_party/minhook/src/trampoline.c third_party/minhook/src/hde/hde64.c third_party/minhook/src/hde/hde32.c; do
  o=$OUT/obj_hb/mh_$(basename ${s%.c}).o; $CC -O2 -Ithird_party/minhook/include -c $s -o $o; OBJS="$OBJS $o"; done
$CXX -std=c++17 -O2 -DNDEBUG -DUNICODE -D_UNICODE -DSDL_MAIN_HANDLED -Ithird_party -Ithird_party/SDL2 -Ithird_party/minhook/include -Wall -Wno-unused-function -c src_hb/hazy.cpp -o $OUT/obj_hb/hazy.o
$CXX -shared -static -s -o $OUT/hazy_border.dll $OUT/obj_hb/hazy.o $OBJS -L$OUT -lSDL2_orig -lopengl32 -luser32
ls -la $OUT/SDL2.dll $OUT/hazy_border.dll
