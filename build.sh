#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
[[ ! -f .env.local ]] || source .env.local
export ZIG=${ZIG:-../Barellwing/artifacts/tekko-tools/python/ziglang/zig}
export SDL_HEADERS=${SDL_HEADERS:-../LumenWild/src/build/SDL2-2.32.10/include}
export TEKKO_SDK=${TEKKO_SDK:-../LumenWild/src/build/sdlarm}
export SDL_ARM="$TEKKO_SDK/libSDL2.so"
[[ -f "$SDL_ARM" ]] || export SDL_ARM="$TEKKO_SDK/libSDL2-2.0.so"
target=${1:-tekko}
case "$target" in
 tekko|package|emulate|check-release)
 [[ -x "$ZIG" || -x "$(command -v "$ZIG" || true)" ]] && [[ -f "$SDL_HEADERS/SDL.h" && -f "$SDL_ARM" ]] || { echo 'Set ZIG (0.14.1), SDL_HEADERS and TEKKO_SDK to ARM SDL2 library directory';exit 2; };;
 desktop|debug|benchmark|test|capture|tour|endurance|check-presentation|check-visibility|check-menus|check-routes) pkg-config --exists sdl2 || { echo 'Need pkg-config and SDL2 development headers'; exit 2; };;
esac
# A second terminal can request a build while tests are running. Share
# only complete assets, object files and replays between invocations.
if command -v flock >/dev/null; then
    exec 9>build/.lock
    flock -n 9 || { echo "Waiting for the current Crown build" >&2; flock 9; }
fi
if [[ "$target" == check-release || "$target" == package ]]; then
    bash tools/package.sh --check-inputs
fi
if [[ "$target" == check-release ]]; then
    pkg-config --exists sdl2 || { echo 'Need pkg-config and SDL2 development headers'; exit 2; }
    exec python3 tests/release.py
fi
exec make -j4 "$target"
