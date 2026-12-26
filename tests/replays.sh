#!/bin/bash
# One fresh application per trace. The benchmark path allocates disposable
# data. The executable verifies game state against a new read of the slot.
set -euo pipefail
source tools/replays.sh
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
tmp=$(mktemp -d build/replay.XXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
if [[ ${1:-} == --visibility ]]; then
    [[ ${WIDTH:-480} == 480 ]] || { echo "Visibility needs 480-wide gameplay" >&2; exit 2; }
    python3 tests/visibility.py --plan "$tmp" adventure "${routes[@]}" visor
elif (( $# )); then
    echo "Usage: tests/replays.sh [--visibility]" >&2
    exit 2
fi
for ROUTE in adventure "${routes[@]}" visor; do
    selectReplay
    n=$(wc -l < "$input")
    if (( n == 0 || n % 2 )); then
        echo "Incomplete trace $input" >&2
        exit 1
    fi
    shots=()
    if [[ -f "$tmp/$route.views" ]]; then
        mapfile -t shots < "$tmp/$route.views"
        (( ${#shots[@]} > 0 ))
    fi
    if ! build/crown --hidden --bench "$tmp/route.csv" --width "${WIDTH:-480}" \
            --frames "$((n / 2))" --trace "$input" "$verify" "${shots[@]}" >"$tmp/route.log" 2>&1; then
        cat "$tmp/route.log" >&2
        echo "Replay failed on $route" >&2
        exit 1
    fi
    test "$(wc -l < "$tmp/route.csv")" -eq "$((n / 2 + 1))"
    rm "$tmp/route.csv"
    if (( ${#shots[@]} )); then
        python3 tests/visibility.py --captured "$tmp" "$route"
        rm -- "$tmp/$route.views" "$tmp/$route-"*.bmp
    fi
    echo "PASS $route  $((n / 2)) frames"
done
if compgen -G "$tmp/*.views" >/dev/null; then
    echo "Unvisited visibility checks" >&2
    exit 1
fi
