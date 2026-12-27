#!/bin/bash
# Every route and every check. Each has a folder to itself, because they save
# things, and four go at a time. JOBS=1 does them one by one.
set -euo pipefail
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
source tools/replays.sh
status=0
recorded=0
if [[ $1 == --recorded ]]; then
    shift
    # The trace prerequisite already ran start/finish and the route
    # roster with these same assertions, plus recording and reload checks.
    # Never share that result with the sanitizers or the ARM interpreter.
    [[ $# == 1 && $1 == build/adventure ]] || { echo "Wrong recording program" >&2; exit 2; }
    # Check at the point of reuse, too. A partial stamp, a missing marker
    # or an input changed after trace must never excuse a native journey.
    bash tools/trace.sh --verify
    recorded=$((${#routes[@]} + 1))
    echo "PASS $recorded native journeys covered by verified recordings (including the reboot)"
else
    runJourneyCase start "$dir/start.log" "$@" "$dir" start || status=1
    if (( !status )); then
        runJourneyCase finish "$dir/finish.log" "$@" "$dir" finish || status=1
    fi
fi
jobs=()
# Run the short numbered fixtures early. A broken group query cannot
# turn into a successful run of zero assertions.
runJourneyCase groups "$dir/list" "$@" "$dir" groups
read -r checks <"$dir/list"
[[ $checks =~ ^[1-9][0-9]*$ ]] || { echo "Invalid check count" >&2; exit 1; }
declare -A early=()
while read -r label n; do
    [[ $label == first ]] || continue
    [[ $n =~ ^(0|[1-9][0-9]*)$ && $n -lt $checks && ! -v early[$n] ]] ||
        { echo "Invalid fixture priority" >&2; exit 1; }
    early[$n]=1
    jobs+=("check$n")
done <"$dir/list"
for ((i = 0; i < checks; i++)); do
    [[ -v early[$i] ]] || jobs+=("check$i")
done
(( ${#jobs[@]} == checks ))
if (( !recorded )); then
    jobs+=("${routes[@]}")
fi
jobs+=(twoRivers flagarch)
one() {
    mkdir "$dir/$1" || return 1
    runJourneyCase "$1" "$dir/$1.log" "${@:2}" "$dir/$1" "$1"
}
export -f one runJourneyCase
export dir
# Migrations use their own banks. A broken gameplay fixture must stay red
# without discarding this independent part of a long run.
printf '%s\n' "${jobs[@]}" | xargs -P "${JOBS:-4}" -I{} bash -c 'one "$@"' _ {} "$@" || status=$?
if (( status == 0 )); then
    echo "PASS ${#jobs[@]} routes and checks"
fi
migration_start=$SECONDS
python3 tests/migration.py "$@"
echo "Migration finished in $((SECONDS - migration_start)) seconds"
exit "$status"
