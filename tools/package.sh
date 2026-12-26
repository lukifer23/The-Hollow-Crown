#!/bin/bash
set -euo pipefail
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
files=(crown launch.sh replay.sh FONT-LICENSE THIRD_PARTY.md journeys.list journeys.tar.xz)
traces=(adventure "${routes[@]}" visor)
cp "$arm" packaging/{FONT-LICENSE,launch.sh,replay.sh} THIRD_PARTY.md "$dest/"
# Every recorded journey, for trying the finished build on a real Tekko. They have
# a great deal in common, so together they come to a fifth of what they were apart.
for name in "${traces[@]}"; do
    data=build/$name.txt
    lines=$(wc -l < "$data")
    test "$lines" -gt 0 && test "$((lines % 2))" -eq 0 || exit 2
    sum=$(sha256sum "$data")
    echo "$name $lines $(wc -c < "$data") ${sum%% *}"
done > "$dest/journeys.list"
tar -C build --format=ustar --owner=0 --group=0 --numeric-owner --mtime=@0 --mode=644 -cf - "${traces[@]/%/.txt}" |
    xz -T1 --lzma2=preset=6e,dict=32MiB -c >"$dest/journeys.tar.xz"
xz -dc "$dest/journeys.tar.xz" | tar xOf - | cmp - <(cd build && cat "${traces[@]/%/.txt}")
test "$(xz -dc "$dest/journeys.tar.xz" | tar tf - | wc -l)" = "${#traces[@]}"
(
    cd "$dest"
    sha256sum "${files[@]}" >SHA256SUMS
    sha256sum -c SHA256SUMS
    # Permissions in the release must not depend on the checkout or umask.
    chmod 644 SHA256SUMS "${files[@]}"
    chmod 755 crown launch.sh
)
# The same files always make the same package. No clock and no names on it.
tar -C build --format=ustar --owner=0 --group=0 --numeric-owner --mtime=@0 -cf - \
    hollow-crown-preview/SHA256SUMS "${files[@]/#/hollow-crown-preview/}" | gzip -n >build/First-Light.tar.gz
sha256sum build/First-Light.tar.gz
