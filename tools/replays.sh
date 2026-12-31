# Shared by the headless tests, capture, bench and handheld package.
# adventure spans a reboot, visor derives its camera from inscribe.
mapfile -t routes < tests/routes.txt
declare -A present=()
for route in "${routes[@]}"; do
    if [[ ! $route =~ ^[a-z][a-z0-9]*$ || $route == adventure || $route == visor ||
          $route == check* || $route == flagarch || $route == start || $route == finish || $route == groups ||
          -n ${present[$route]:-} ]]; then
        echo "Invalid or duplicate test route '$route'" >&2
        exit 2
    fi
    present[$route]=1
done

# The test program prints this line once, after its final assertions and
# any recording reload. An early zero exit or another case's output cannot
# stand in for it. Read the existing log once, without a grep per case.
runJourneyCase() {
    local name=$1 log=$2 started=$SECONDS row reports=0 trip
    local -A expected=()
    local -a names
    # A shared opening still owes an independent terminal assertion
    # for each journey. Extra, duplicate and missing lines are failures.
    IFS=: read -ra names <<<"$name"
    for trip in "${names[@]}"; do
        [[ $trip =~ ^[[:alnum:]]+$ && ! -v expected[$trip] ]] || return 1
        expected[$trip]=1
    done
    shift 2
    if ! "$@" >"$log" 2>&1; then
        tail -n 12 "$log"
        echo "FAIL $name"
        return 1
    fi
    while IFS= read -r row; do
        if [[ $row == "FAIL "* ]]; then
            echo "FAIL $name ($row)"
            return 1
        fi
        if [[ $row =~ ^PASS\ ([[:alnum:]]+)\ flags=[0-9a-f]+\ coins=[0-9]+\ XP=[0-9]+$ ]]; then
            trip=${BASH_REMATCH[1]}
            if [[ ! -v expected[$trip] ]]; then
                echo "FAIL $name (unexpected result $row)"
                return 1
            fi
            unset 'expected[$trip]'
            reports=$((reports + 1))
        fi
        [[ $row == PASS* || $log == *.record ]] && printf '%s\n' "$row"
    done < "$log"
    if (( reports == 0 || reports != ${#names[@]} )); then
        echo "FAIL $name ($reports completion lines)"
        return 1
    fi
    if (( SECONDS - started >= 3 )); then
        echo "Long case $name $((SECONDS - started)) seconds"
    fi
}

# Fork only the two ordinary synthetic banks that just finished Odyssey.
# Each separate process enters Continue. No save, settings file or private
# journey is contributed to the shipped roster. Reuse no other outcome.
earnedReturns() {
    local source=$1 mode kit child name
    shift
    local -a banks=("$source/dawn-0-0.save" "$source/dawn-0-1.save")
    [[ -s ${banks[0]} && -s ${banks[1]} ]] || { echo "FAIL Odyssey banks missing"; return 1; }
    for mode in 0 1 2; do
        for kit in 0 1 2 3 4 5 6; do
            name=earned$mode$kit
            child=$source/$name
            mkdir "$child" && cp "${banks[@]}" "$child/" || return 1
            runJourneyCase "$name" "$child/log" "$@" "$child" "$name" || return 1
        done
    done
    for name in partners moonlight handles fence stoveHome basketHome pondHome jarRound; do
        child=$source/$name
        mkdir "$child" && cp "${banks[@]}" "$child/" || return 1
        runJourneyCase "$name" "$child/log" "$@" "$child" "$name" || return 1
    done
    echo 'PASS four styles, mixed and unmarked, and three turns away from the sparks'
}

selectReplay() {
    route=${ROUTE:-adventure}
    file=$route
    case "$route" in
        adventure) verify=--verify-story; file=First-Light;;
        visor) verify=--verify-inscribe;;
        *)
            if [[ ! $route =~ ^[a-z][a-z0-9]*$ || ! ${present[$route]:-} ]]; then
                echo "Set ROUTE to adventure, visor or one of ${routes[*]}" >&2
                exit 2
            fi
            verify=--verify-$route;;
    esac
    input=build/$route.txt
}
