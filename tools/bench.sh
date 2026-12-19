#!/bin/bash
set -eu
export SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-offscreen}
export SDL_AUDIODRIVER=${SDL_AUDIODRIVER:-dummy}
if [[ -n "${CPU_LIST:-}" ]]; then taskset -pc "$CPU_LIST" $$; fi
if [[ -n "${VM_KIB:-}" ]]; then ulimit -v "$VM_KIB"; fi
out=$(mktemp -d build/run.XXXXXX)
for w in ${WIDTHS:-320 400 480 640}; do
build/crown --hidden --bench "$out/$w.csv" --width "$w" --frames $(($(wc -l <build/adventure.txt)/2)) --verify-story --trace build/adventure.txt ${PACE:-}
done
python3 tools/report.py "$out"/*.csv
