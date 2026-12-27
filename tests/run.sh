#!/bin/bash
# Every route and every check. Each has a folder to itself, because they save
# things, and four go at a time. JOBS=1 does them one by one.
set -euo pipefail
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$@" "$dir" start
"$@" "$dir" finish
source tools/replays.sh
jobs=()
# Run the short numbered fixtures early. A broken group query cannot
# turn into a successful run of zero assertions.
checks=$("$@" "$dir" groups | sed -n 1p)
[[ $checks =~ ^[1-9][0-9]*$ ]] || { echo "Invalid check count" >&2; exit 1; }
for ((i = 0; i < checks; i++)); do
    jobs+=("check$i")
done
jobs+=("${routes[@]}" twoRivers flagarch)
one() {
    mkdir "$dir/$1" || return 1
    if ! "${@:2}" "$dir/$1" "$1" > "$dir/$1.log" 2>&1; then
        tail -n 12 "$dir/$1.log"
        echo "FAIL $1"
        return 1
    fi
    grep -a ^PASS "$dir/$1.log" || true
}
export -f one
export dir
# Migrations use their own banks. A broken gameplay fixture must stay red
# without discarding this independent part of a long run.
status=0
printf '%s\n' "${jobs[@]}" | xargs -P "${JOBS:-4}" -I{} bash -c 'one "$@"' _ {} "$@" || status=$?
if (( status == 0 )); then
    echo "PASS ${#jobs[@]} routes and checks"
fi
python3 tests/migration.py "$@"
exit "$status"
