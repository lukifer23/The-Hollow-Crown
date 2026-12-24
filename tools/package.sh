#!/bin/bash
set -eu
arm=build/arm/crown
test -x "$arm"
readelf -WhldVs "$arm" >build/arm-inspection.txt
grep -q 'Machine:.*ARM' build/arm-inspection.txt
grep -q 'hard-float ABI' build/arm-inspection.txt
grep -q 'interpreter: /lib/ld-linux-armhf.so.3' build/arm-inspection.txt
! grep 'UND.*__aeabi' build/arm-inspection.txt || exit 2
deps=$(awk '/NEEDED/{print $NF}' build/arm-inspection.txt|LC_ALL=C sort|xargs)
test "$deps" = '[libSDL2-2.0.so.0] [libc.so.6] [libm.so.6]'
version=$(grep -oE 'GLIBC_[0-9.]+' build/arm-inspection.txt|sort -Vu|tail -1)
test "$(printf '%s\n' "$version" GLIBC_2.36|sort -V|tail -1)" = GLIBC_2.36
echo "Highest GLIBC requirement $version"
dest=build/hollow-crown-preview
mkdir -p "$dest"
source tools/replays.sh
files=(crown launch.sh FONT-LICENSE THIRD_PARTY.md)
traces=(adventure "${routes[@]}" visor)
cp "$arm" packaging/{FONT-LICENSE,launch.sh} THIRD_PARTY.md "$dest/"
for name in "${traces[@]}"; do
    cp "build/$name.txt" "$dest/"
    files+=("$name.txt")
done
(
    cd "$dest"
    sha256sum "${files[@]}" >SHA256SUMS
    sha256sum -c SHA256SUMS
)
# The same files always make the same package. No clock and no names on it.
tar -C build --format=ustar --owner=0 --group=0 --numeric-owner --mtime=@0 -cf - \
    hollow-crown-preview/SHA256SUMS "${files[@]/#/hollow-crown-preview/}" | gzip -n >build/First-Light.tar.gz
sha256sum build/First-Light.tar.gz
