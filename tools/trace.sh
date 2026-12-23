#!/bin/bash
set -eu
# Package and visibility checks can both request a trace set. Use
# same-filesystem renames so a reader cannot observe a partial route.
mkdir -p build
if command -v flock >/dev/null; then
    exec 8>build/.traces.lock
    flock 8
fi
d=$(mktemp -d build/traces.XXXXXX)
trap 'rm -rf "$d"' EXIT
build/adventure "$d" start route
build/adventure "$d" finish route
mv "$d/route" build/adventure.txt
mv "$d/points.txt" build/points.txt
source tools/replays.sh
# Every route has its own folder, so four can be recorded at a time. One that
# fails stops the script before anything is moved into place.
record() {
    mkdir "$d/$1"
    build/adventure "$d/$1" "$1" route
}
export -f record
export d
printf '%s\n' "${routes[@]}" | xargs -P "${JOBS:-4}" -I{} bash -euc 'record {}'
for name in "${routes[@]}"; do
    mv "$d/$name/route" "build/$name.txt"
    mv "$d/$name/points.txt" "build/$name-points.txt"
done
python3 tools/visor.py --trace
