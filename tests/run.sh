#!/bin/bash
# Every route and every check. Each has a folder to itself, because they save
# things, and four go at a time. JOBS=1 does them one by one.
set -euo pipefail
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
source tools/replays.sh
workers=${JOBS:-4}
[[ $workers =~ ^[1-9][0-9]*$ ]] || { echo "Invalid worker count" >&2; exit 2; }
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
# Only the host adventure writes the optional grid. The same fixture
# supplies the samples for the Ledger and checks the walkable ground.
unset CROWN_WALK_TABLE
if [[ ${CROWN_LEDGER:-0} == 1 && $# == 1 && $1 == build/adventure ]]; then
    export CROWN_WALK_TABLE=1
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
    if [[ $name == @migration ]]; then
        shift
        # A direct diagnostic run includes fresh processes for damaged
        # banks too. Don't let exit 255 cancel another xargs work item.
        if (( !shared )); then
            set -- --separate "$@"
        fi
        local started=$SECONDS
        python3 tests/migration.py "$@" >"$dir/banks.log" 2>&1 || return 1
        echo "Migration finished in $((SECONDS - started)) seconds" >"$dir/migrated"
        return
    fi
    if [[ $name == *:* ]]; then
        name=branch-${name%%:*}
    fi
    mkdir "$dir/$name" || return 1
    runJourneyCase "$1" "$dir/$name.log" "${@:2}" "$dir/$name" "$name" || return 1
    if [[ $name == odyssey ]]; then
        earnedReturns "$dir/$name" "${@:2}"
    fi
}
export -f one runJourneyCase earnedReturns
export dir shared
# Independent banks share the worker limit. Avoid a long, single-core
# tail on ARM and sanitizers. Single-worker diagnostics retain their
# established order. Count only routes and numbered checks below.
expected=${#jobs[@]}
if (( workers > 1 )); then
    jobs=(@migration "${jobs[@]}")
else
    jobs+=(@migration)
fi
printf '%s\n' "${jobs[@]}" | xargs -P "$workers" -I{} bash -c 'one "$@"' _ {} "$@" || status=$?
if [[ -s "$dir/banks.log" ]]; then
    cat "$dir/banks.log"
fi
if [[ ! -s "$dir/migrated" ]]; then
    echo "FAIL migration missing or incomplete"
    exit 1
fi
cat "$dir/migrated"
if (( status == 0 )); then
    if [[ -n ${CROWN_WALK_TABLE:-} ]]; then
        python3 tests/ledgercheck.py "$dir"/check*/reach.tsv "$dir"/check*/shore.tsv
    fi
    echo "PASS $total routes and checks in $expected jobs"
fi
exit "$status"
