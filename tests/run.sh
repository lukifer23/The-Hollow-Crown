#!/bin/bash
# Every route and every check. Each has a folder to itself, because they save
# things, and four go at a time. JOBS=1 does them one by one.
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$@" "$dir" start
"$@" "$dir" finish
source tools/replays.sh
jobs=("${routes[@]}" twoRivers flagarch)
checks=$("$@" "$dir" groups | sed -n 1p)
for ((i = 0; i < checks; i++)); do
    jobs+=("check$i")
done
one() {
    mkdir "$dir/$1"
    if ! "${@:2}" "$dir/$1" "$1" > "$dir/$1.log" 2>&1; then
        tail -n 12 "$dir/$1.log"
        echo "FAIL $1"
        return 1
    fi
    grep -a ^PASS "$dir/$1.log" || true
}
export -f one
export dir
printf '%s\n' "${jobs[@]}" | xargs -P "${JOBS:-4}" -I{} bash -c 'one "$@"' _ {} "$@"
echo "PASS ${#jobs[@]} routes and checks"
python3 tests/migration.py "$@"
