#!/usr/bin/env bash
# Only expose the SDK's SDL API to the linker. Some development builds
# incidentally re-export compiler runtime and C library symbols.
set -eu
readelf -h "$SDL_ARM" | grep -q 'hard-float ABI'
readelf -d "$SDL_ARM" | grep -q 'SONAME.*libSDL2-2.0.so.0'
readelf -Ws "$SDL_ARM" | awk '$4=="FUNC" && $5=="GLOBAL" && $7!="UND" && $8~/^SDL_[A-Za-z0-9_]+$/ {print "extern void "$8"(void); void "$8"(void) {}"}' | LC_ALL=C sort -u >build/api.c
grep -q ' SDL_GL_CreateContext(' build/api.c
echo "{ global: SDL_*; local: *; };" >build/exports.map
"$ZIG" cc -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 -Os -nostdlib -shared -Wl,--version-script=build/exports.map -Wl,-soname,libSDL2-2.0.so.0 build/api.c -o build/api.so
