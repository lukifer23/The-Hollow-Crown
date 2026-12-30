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
files=(build/adventure.txt build/points.txt build/visits.tsv build/spoken.tsv)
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
        echo "Verified all ${#files[@]} inputs, indices, visits and dialogue files against their generator"
        exit 0
    fi
fi
if (( verify )); then
    echo "No complete recording set for this producer. Run make trace first." >&2
    exit 1
fi
# As in tests/run.sh, give the synthetic banks a short-lived directory
# under TMPDIR. Keep real save calls and reloads. Bring back inputs,
# markers and a compact account of actual travel, never the save files.
export CROWN_VISITS=1
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch" "$d"' EXIT
runJourneyCase start "$scratch/start.record" build/adventure "$scratch" start route
runJourneyCase finish "$scratch/finish.record" build/adventure "$scratch" finish route
# Every route has its own folder, so four can be recorded at a time. One that
# fails stops the script before anything is moved into place.
record() {
    mkdir "$scratch/$1"
    runJourneyCase "$1" "$scratch/$1.record" build/adventure "$scratch/$1" "$1" route
    if [[ $1 == odyssey ]]; then
        earnedReturns "$scratch/$1" build/adventure
    fi
}
export -f record runJourneyCase earnedReturns
export scratch
printf '%s\n' "${routes[@]}" | xargs -P "${JOBS:-4}" -I{} bash -euc 'record {}'
# A duplicate label in the long trip used to survive until the picture
# tests. Read each index with the consumer before publishing any pair.
python3 - "$scratch" "$d" "${routes[@]}" <<'CHECK'
from pathlib import Path
import sys
sys.path.insert(0, "tools")
from tour import markers
source, stage = map(Path, sys.argv[1:3])
visits = []
spoken = [b"route\ttick\tarea\tsite\tmode\theading\tline\n"]
for entry in ["", *sys.argv[3:]]:
    folder = stage / entry
    if entry:
        folder.mkdir()
    for name in ("route", "points.txt"):
        data = (source / entry / name).read_bytes()
        if name == "route":
            data_ticks = data.count(b"\n")
        dest = folder / name
        with dest.open("xb") as out:
            out.write(data)
        if not data or dest.read_bytes() != data:
            raise ValueError(f"Incomplete recording {entry}/{name}")
    markers(folder / "points.txt")
    label = entry or "adventure"
    rows = (source / entry / "visits.tsv").read_bytes().splitlines()
    last = 0
    for row in rows:
        fields = row.split(b"\t")
        end, span = map(int, fields[:2])
        if len(fields) != 20 or span <= 0 or end != last + span:
            raise ValueError(f"Invalid visits for {label} at {last}")
        visits.append(label.encode("ascii") + b"\t" + row + b"\n")
        last = end
    if not last or last != data_ticks:
        raise ValueError(f"Incomplete visits for {label}")
    last = 0
    for row in (source / entry / "spoken.tsv").read_bytes().splitlines():
        fields = row.split(b"\t")
        if len(fields) != 6 or not all(fields) or not all(f.isdigit() for f in fields[:4]):
            raise ValueError(f"Invalid dialogue for {label} at {last}")
        tick = int(fields[0])
        if not last < tick <= data_ticks:
            raise ValueError(f"Dialogue out of order for {label} at {tick}")
        spoken.append(label.encode("ascii") + b"\t" + row + b"\n")
        last = tick
(stage / "spoken.tsv").write_bytes(b"".join(spoken))
(stage / "visits.tsv").write_bytes(b"".join(visits))
CHECK
mv "$d/route" build/adventure.txt
mv "$d/points.txt" build/points.txt
mv "$d/visits.tsv" build/visits.tsv
mv "$d/spoken.tsv" build/spoken.tsv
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
