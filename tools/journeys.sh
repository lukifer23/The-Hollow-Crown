#!/bin/bash
# Run inside the build lock, after recording. Checking the actual tar stream
# covers names, order, metadata, lengths and bytes, even with a stale list.
set -euo pipefail
dest=build/hollow-crown-preview
packed=$dest/journeys.tar.xz
stamp=build/.journeys.sha256
source tools/replays.sh
traces=(adventure "${routes[@]}" visor)
tmp=$(mktemp -d build/packing.XXXXXXXX)
trap 'rm -rf "$tmp"' EXIT

# Every recorded journey, including the title screen and the visor route.
for name in "${traces[@]}"; do
    data=build/$name.txt
    [[ -f "$data" && ! -L "$data" ]]
    lines=$(wc -l < "$data")
    test "$lines" -gt 0 && test "$((lines % 2))" -eq 0 || exit 2
    sum=$(sha256sum "$data")
    echo "$name $lines $(wc -c < "$data") ${sum%% *}"
done > "$tmp/journeys.list"

# Odyssey is both the longest trip and normally the one that grows.
# Keep the list in player order but place this member after the stable
# routes, so adding to the ending need not change the entire xz stream.
ordered=()
for name in "${traces[@]}"; do
    if [[ $name != odyssey ]]; then ordered+=("$name"); fi
done
if [[ -n ${present[odyssey]:-} ]]; then ordered+=(odyssey); fi
contents() {
    tar -C build --format=ustar --owner=0 --group=0 --numeric-owner --mtime=@0 --mode=644 -cf - "${ordered[@]/%/.txt}"
}
matches() {
    local actual
    actual=$(xz -dc "$1" | sha256sum) || return 1
    [[ "$actual" == "$expected" ]]
}
receipt() {
    sha256sum tools/journeys.sh "$packed"
}

expected=$(contents | sha256sum)
if [[ -f "$packed" && ! -L "$packed" && -f "$stamp" && ! -L "$stamp" ]] &&
   receipt | cmp -s - "$stamp" && matches "$packed"; then
    echo "Verified the full archive of ${#traces[@]} journeys"
else
    # Compress together. The roads have long stretches in common.
    contents | xz -T1 --lzma2=preset=6e,dict=32MiB -c >"$tmp/journeys.tar.xz"
    matches "$tmp/journeys.tar.xz"
    mv -T "$tmp/journeys.tar.xz" "$packed"
    receipt > "$tmp/stamp"
    mv -T "$tmp/stamp" "$stamp"
fi
mv -T "$tmp/journeys.list" "$dest/journeys.list"
