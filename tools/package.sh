#!/bin/bash
set -eu
arm=build/arm/crown
test -x "$arm"
readelf -WhldVs "$arm" >build/arm-inspection.txt
grep -q 'Machine:.*ARM' build/arm-inspection.txt
grep -q 'hard-float ABI' build/arm-inspection.txt
grep -q 'interpreter: /lib/ld-linux-armhf.so.3' build/arm-inspection.txt
! grep 'UND.*__aeabi' build/arm-inspection.txt || exit 2
deps=$(awk '/NEEDED/{print $NF}' build/arm-inspection.txt|sort|xargs)
test "$deps" = '[libSDL2-2.0.so.0] [libc.so.6] [libm.so.6]'
version=$(grep -oE 'GLIBC_[0-9.]+' build/arm-inspection.txt|sort -Vu|tail -1)
test "$(printf '%s\n' "$version" GLIBC_2.36|sort -V|tail -1)" = GLIBC_2.36
echo "Highest GLIBC requirement $version"
dest=build/hollow-crown-preview
mkdir -p "$dest"
cp "$arm" packaging/{FONT-LICENSE,launch.sh} THIRD_PARTY.md build/{adventure,roads,river,snow,spar,inscribe,parade,foundry,kite,trail,quilt,weave,forest,glide,kestrel,longroad,ridge,crossing,livingday,secondchance,unmarked,mill,school,postmark,homestead,detour,naturalist,odyssey,visitors,lark,wedding,visor}.txt "$dest/"
(
cd "$dest"
sha256sum crown launch.sh FONT-LICENSE THIRD_PARTY.md adventure.txt roads.txt river.txt snow.txt spar.txt inscribe.txt parade.txt foundry.txt kite.txt trail.txt quilt.txt weave.txt forest.txt glide.txt kestrel.txt longroad.txt ridge.txt crossing.txt livingday.txt secondchance.txt unmarked.txt mill.txt school.txt postmark.txt homestead.txt detour.txt naturalist.txt odyssey.txt visitors.txt lark.txt wedding.txt visor.txt >SHA256SUMS
sha256sum -c SHA256SUMS
)
tar -C build -czf build/First-Light.tar.gz hollow-crown-preview/{SHA256SUMS,crown,launch.sh,FONT-LICENSE,THIRD_PARTY.md,adventure.txt,roads.txt,river.txt,snow.txt,spar.txt,inscribe.txt,parade.txt,foundry.txt,kite.txt,trail.txt,quilt.txt,weave.txt,forest.txt,glide.txt,kestrel.txt,longroad.txt,ridge.txt,crossing.txt,livingday.txt,secondchance.txt,unmarked.txt,mill.txt,school.txt,postmark.txt,homestead.txt,detour.txt,naturalist.txt,odyssey.txt,visitors.txt,lark.txt,wedding.txt,visor.txt}
sha256sum build/First-Light.tar.gz
