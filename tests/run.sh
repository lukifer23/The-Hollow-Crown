#!/bin/bash
# Every route and every check. Each has a folder to itself, because they save
# things, and four go at a time. JOBS=1 does them one by one.
set -euo pipefail
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
source tools/replays.sh
status=0
recorded=0
shared=1
if [[ $1 == --separate ]]; then
    shared=0
    shift
fi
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
declare -A early=() parent=() members=()
while read -r label n child extra; do
    if [[ $label == branch ]]; then
        [[ $n =~ ^[a-z][a-z0-9]*$ && $child =~ ^[a-z][a-z0-9]*$ && ! $extra &&
           -v present[$n] && -v present[$child] && ! -v parent[$child] ]] ||
            { echo "Invalid branch $n $child" >&2; exit 1; }
        parent[$child]=$n
        if [[ $n == "$child" ]]; then
            members[$n]=$n
        else
            [[ -v members[$n] ]] || { echo "Unknown parent $n" >&2; exit 1; }
            members[$n]+=":$child"
        fi
        continue
    fi
    [[ $label == first ]] || continue
    [[ $n =~ ^(0|[1-9][0-9]*)$ && ! $child && $n -lt $checks && ! -v early[$n] ]] ||
        { echo "Invalid fixture priority" >&2; exit 1; }
    early[$n]=1
    jobs+=("check$n")
done <"$dir/list"
for ((i = 0; i < checks; i++)); do
    [[ -v early[$i] ]] || jobs+=("check$i")
done
(( ${#jobs[@]} == checks ))
total=$((checks + 2))
if (( !recorded )); then
    total=$((total + ${#routes[@]}))
    for route in "${routes[@]}"; do
        if (( !shared )) || [[ ! -v parent[$route] ]]; then
            jobs+=("$route")
        elif [[ -v members[$route] ]]; then
            jobs+=("${members[$route]}")
        fi
    done
fi
jobs+=(twoRivers flagarch)
one() {
    local name=$1
    if [[ $name == *:* ]]; then
        name=branch-${name%%:*}
    fi
    mkdir "$dir/$name" || return 1
    runJourneyCase "$1" "$dir/$name.log" "${@:2}" "$dir/$name" "$name"
}
export -f one runJourneyCase
export dir
# Migrations use their own banks. A broken gameplay fixture must stay red
# without discarding this independent part of a long run.
printf '%s\n' "${jobs[@]}" | xargs -P "${JOBS:-4}" -I{} bash -c 'one "$@"' _ {} "$@" || status=$?
if (( status == 0 )); then
    echo "PASS $total routes and checks in ${#jobs[@]} jobs"
fi
migration_start=$SECONDS
# A direct diagnostic run includes fresh launches for damaged banks too.
if (( !shared )); then
    set -- --separate "$@"
fi
python3 tests/migration.py "$@"
echo "Migration finished in $((SECONDS - migration_start)) seconds"
exit "$status"
