# Shared by the headless tests, capture, bench and handheld package.
# adventure spans a reboot, visor derives its camera from inscribe.
mapfile -t routes < tests/routes.txt
declare -A present=()
for route in "${routes[@]}"; do
    if [[ ! $route =~ ^[a-z][a-z0-9]*$ || $route == adventure || $route == visor || -n ${present[$route]:-} ]]; then
        echo "Invalid or duplicate test route '$route'" >&2
        exit 2
    fi
    present[$route]=1
done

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
