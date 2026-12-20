#!/bin/bash
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$@" "$dir" start
"$@" "$dir" finish
source tools/replays.sh
for route in "${routes[@]}"; do
    mkdir "$dir/$route"
    "$@" "$dir/$route" "$route"
done
"$@" "$dir" unit
mkdir "$dir/memory"
"$@" "$dir/memory" twoRivers
mkdir "$dir/flagarch"
"$@" "$dir/flagarch" flagarch
python3 tests/migration.py "$@"
