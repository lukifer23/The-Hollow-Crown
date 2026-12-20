#!/bin/bash
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$@" "$dir" start
"$@" "$dir" finish
for route in village lamp market hunt score roads ride wild river snow spar inscribe parade foundry kite trail quilt weave forest glide kestrel longroad ridge crossing livingday secondchance unmarked mill school postmark homestead detour naturalist odyssey visitors lark wedding; do
    mkdir "$dir/$route"
    "$@" "$dir/$route" "$route"
done
"$@" "$dir" unit
python3 tests/migration.py "$@"
