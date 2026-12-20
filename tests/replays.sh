#!/bin/bash
# One fresh application per trace. The benchmark path allocates disposable
# data. The executable verifies game state against a new read of the slot.
set -euo pipefail
source tools/replays.sh
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
tmp=$(mktemp -d build/replay.XXXXXX)
trap 'rm -f "$tmp/route.csv" "$tmp/route.log"; rmdir "$tmp"' EXIT
for ROUTE in adventure "${routes[@]}" visor; do
    selectReplay
    n=$(wc -l < "$input")
    if (( n == 0 || n % 2 )); then
        echo "Incomplete trace $input" >&2
        exit 1
    fi
    if ! build/crown --hidden --bench "$tmp/route.csv" --width "${WIDTH:-480}" \
            --frames "$((n / 2))" --trace "$input" "$verify" >"$tmp/route.log" 2>&1; then
        cat "$tmp/route.log" >&2
        echo "Replay failed on $route" >&2
        exit 1
    fi
    test "$(wc -l < "$tmp/route.csv")" -eq "$((n / 2 + 1))"
    rm "$tmp/route.csv"
    echo "PASS $route  $((n / 2)) frames"
done
