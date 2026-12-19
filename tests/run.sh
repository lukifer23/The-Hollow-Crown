#!/bin/bash
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$@" "$dir" start
"$@" "$dir" finish
for route in village lamp market hunt; do
    mkdir "$dir/$route"
    "$@" "$dir/$route" "$route"
done
"$@" "$dir" unit
python3 tests/migration.py "$@"
