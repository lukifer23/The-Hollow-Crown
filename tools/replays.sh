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
