#!/bin/bash
set -euo pipefail
verify=0
if (( $# )); then
    [[ $# == 1 && $1 == --verify ]] || { echo "Usage: trace.sh [--verify]" >&2; exit 2; }
    verify=1
fi
# Package and visibility checks can both request a trace set. Use
# same-filesystem renames so a reader cannot observe a partial route.
mkdir -p build
if command -v flock >/dev/null; then
    exec 8>build/.traces.lock
    flock 8
fi
d=$(mktemp -d build/traces.XXXXXX)
trap 'rm -rf "$d"' EXIT
source tools/replays.sh
# Several build targets ask independently for the very same recording
# set. Trust neither the names alone nor a timestamp. A complete set
# belongs to one exact generator, route list and camera recipe. Compute
# the file list ourselves, never follow paths read from a cache file.
stamp=build/.recordings.sha256
recipe=(build/adventure tests/routes.txt tools/{trace.sh,replays.sh,visor.py,views.py,tour.py})
files=(build/adventure.txt build/points.txt)
for name in "${routes[@]}" visor; do
    files+=("build/$name.txt" "build/$name-points.txt")
done
recipe_hash() { sha256sum "${recipe[@]}"; }
outputs() {
    local file
    for file in "${files[@]}"; do
        # Relinking an identical producer can change its date. Compare its
        # contents, the complete recipe and every output, regardless of date.
        [[ -f "$file" && -s "$file" && ! -L "$file" ]] || return 1
    done
    sha256sum "${files[@]}"
}
reuse=0
if command -v sha256sum >/dev/null; then
    reuse=1
    recipe_hash >"$d/recipe"
    if [[ ($verify == 1 || ${RECORD_AGAIN:-0} == 0) && -f "$stamp" && ! -L "$stamp" ]] &&
       outputs >"$d/outputs" && cat "$d/recipe" "$d/outputs" | cmp -s - "$stamp"; then
        echo "Verified all ${#files[@]} recordings and indices against their generator"
        exit 0
    fi
fi
if (( verify )); then
    echo "No complete recording set for this producer. Run make trace first." >&2
    exit 1
fi
runJourneyCase start "$d/start.record" build/adventure "$d" start route
runJourneyCase finish "$d/finish.record" build/adventure "$d" finish route
# Every route has its own folder, so four can be recorded at a time. One that
# fails stops the script before anything is moved into place.
record() {
    mkdir "$d/$1"
    runJourneyCase "$1" "$d/$1.record" build/adventure "$d/$1" "$1" route
}
export -f record runJourneyCase
export d
printf '%s\n' "${routes[@]}" | xargs -P "${JOBS:-4}" -I{} bash -euc 'record {}'
# A duplicate label in the long trip used to survive until the picture
# tests. Read each index with the consumer before publishing any pair.
python3 - "$d" "${routes[@]}" <<'CHECK'
from pathlib import Path
import sys
sys.path.insert(0, "tools")
from tour import markers
root = Path(sys.argv[1])
for entry in ["", *sys.argv[2:]]:
    markers(root / entry / "points.txt")
CHECK
mv "$d/route" build/adventure.txt
mv "$d/points.txt" build/points.txt
for name in "${routes[@]}"; do
    mv "$d/$name/route" "build/$name.txt"
    mv "$d/$name/points.txt" "build/$name-points.txt"
done
python3 tools/visor.py --trace
# An interrupted job may leave some complete pairs, but never bless a
# mixture. A concurrent generator change also invalidates the result.
if (( reuse )); then
    recipe_hash >"$d/after"
    cmp "$d/recipe" "$d/after"
    outputs >"$d/outputs"
    cat "$d/recipe" "$d/outputs" >"$d/stamp"
    mv -fT "$d/stamp" "$stamp"
fi
