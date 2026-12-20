#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
build/adventure "$d" start route
build/adventure "$d" finish route
mv "$d/route" build/adventure.txt
mv "$d/points.txt" build/points.txt
for name in village lamp hunt score roads ride wild river snow spar inscribe parade foundry kite trail quilt weave forest glide kestrel longroad ridge crossing livingday secondchance unmarked mill school postmark homestead detour naturalist odyssey visitors lark wedding; do
    mkdir "$d/$name"
    build/adventure "$d/$name" "$name" route
    mv "$d/$name/route" "build/$name.txt"
    mv "$d/$name/points.txt" "build/$name-points.txt"
done
python3 tools/visor.py --trace
