#!/usr/bin/env bash
# Optional, local-only. Requires the owner's existing compatible home build.
set -euo pipefail
cd "$(dirname "$0")/../.."
[[ ! -f .env.local ]] || source .env.local
base=$(realpath "${HOME3:-../LumenWild/src/build/home3}")
src="$PWD/packaging/launcher"
z=$(command -v "${ZIG:-../Barellwing/artifacts/tekko-tools/python/ziglang/zig}")
z=$(realpath "$z")
[[ -f build/api.so ]] || { echo 'Run ./build.sh tekko first'; exit 2; }
mkdir -p build/menu
cd build/menu
cp "$src/card.h" .
python3 "$src/adapt.py" "$base"
cc -DPROOF -O2 -std=c11 -Wall -Wextra -Werror -I/usr/include/SDL2 featured.c -lSDL2 -lz -o host
export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software
unset WITH_PREVIEW
./host --verify
WITH_PREVIEW=1 ./host --verify

# Link only this symbol from system zlib. Do not copy any library to the device.
arm=("$z" cc -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7)
echo 'extern void uncompress(void); void uncompress(void){}' >link-only.c
echo '{ global: uncompress; local: *; };' >link-only.map
"${arm[@]}" -Os -nostdlib -shared -Wl,--version-script=link-only.map -Wl,-soname,libz.so.1 link-only.c -o link-only.so
compile() {
    "${arm[@]}" -O2 -std=c11 -I/usr/include/SDL2 "$1" ../api.so ./link-only.so -s -o "$2"
}
compile home.c baseline
cmp "$base/home" baseline
compile featured.c home
readelf -Whlds home >inspection.txt
grep -q 'hard-float ABI' inspection.txt
grep -q '/lib/ld-linux-armhf.so.3' inspection.txt
if grep 'UND.*__aeabi' inspection.txt; then exit 1; fi
diff <(readelf -Wd baseline | awk '/NEEDED/{print $NF}') <(awk '/NEEDED/{print $NF}' inspection.txt)
diff <(readelf -Ws baseline | awk '/UND/{print $8}' | sort) <(awk '/UND/{print $8}' inspection.txt | sort)
python3 "$src/adapt.py" "$base" --inspect
sh -n launcher.sh
python3 "$src/check.py"
sha256sum baseline home launcher.sh
