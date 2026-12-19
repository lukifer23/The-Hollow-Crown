#!/bin/bash
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$@" "$dir" start
"$@" "$dir" finish
mkdir "$dir/village"
"$@" "$dir/village" village
mkdir "$dir/lamp"
"$@" "$dir/lamp" lamp
mkdir "$dir/market"
"$@" "$dir/market" market
"$@" "$dir" unit
python3 tests/migration.py "$@"
