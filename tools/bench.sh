#!/bin/bash
set -eu
export SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-offscreen}
export SDL_AUDIODRIVER=${SDL_AUDIODRIVER:-dummy}
if [[ -n "${CPU_LIST:-}" ]]; then taskset -pc "$CPU_LIST" $$; fi
if [[ -n "${VM_KIB:-}" ]]; then ulimit -v "$VM_KIB"; fi
out=$(mktemp -d build/run.XXXXXX)
case ${ROUTE:-adventure} in
adventure) input=build/adventure.txt; verify=--verify-story;;
visor) input=build/visor.txt; verify=--verify-inscribe;;
roads|river|snow|spar|inscribe|parade|foundry|kite|trail|quilt|weave|forest|glide|kestrel|longroad|ridge|crossing|livingday|secondchance|unmarked|mill|school|postmark|homestead|detour|naturalist|odyssey|visitors|lark|wedding) input=build/$ROUTE.txt; verify=--verify-$ROUTE;;
*) echo 'Set ROUTE to adventure, roads, river, snow, spar, inscribe, parade, foundry, kite, trail, quilt, weave, forest, glide, kestrel, longroad, ridge, crossing, livingday, secondchance, unmarked, mill, school, postmark, homestead, detour, naturalist, odyssey, visitors, lark, wedding or visor' >&2; exit 2;;
esac
sync=()
if [[ ${SYNC_GPU:-0} = 1 ]]; then sync=(--sync-gpu); fi
for w in ${WIDTHS:-320 400 480 640}; do
build/crown --hidden --bench "$out/$w.csv" --width "$w" --frames $(($(wc -l <"$input")/2)) "$verify" "${sync[@]}" --trace "$input" ${PACE:-}
done
python3 tools/report.py "$out"/*.csv
