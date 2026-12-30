"""Join three FIRST_BLOW results to 1.104's ordinary journey observations.

Run at repository root with the matching compiled ledger. After make
build/sights and trace, set XDG_DATA_HOME to a new temporary directory.
For mode 0, 1 and 2 run the following (shown for Adventure).

FIRST_BLOW=1 build/sights --hidden --width 480 --bench "$dir/bench1.csv" \
  --trace build/hunt.txt --frames 5 > "$dir/m1" 2>&1
python3 benchmarks/desktop/1.104-reach.py "$dir" "$dir/check.csv.gz"

This reads raw results rather than invoking the game. Use OUT to an empty
directory for one mode if you also want 640 by 480 BMPs. Never use a
traveler directory. Check decoded CSV bytes across Python versions.
"""
import argparse
from collections import defaultdict
import csv
import gzip
import io
import json
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("source", type=Path)
parser.add_argument("report", type=Path)
parser.add_argument("--ledger", type=Path, default=Path("build/ledger.json.gz"))
args = parser.parse_args()
with gzip.open(args.ledger, "rt") as f:
    ledger = json.load(f)
spots = {int(r["id"]): r for r in ledger["tables"]["encounters"]}
areas = {r["id"]: r["name"] for r in ledger["tables"]["areas"]}
labels = "wait ticks sound release direct loss first shots guarded cost ribbons held".split()
observed = defaultdict(set)
for journey, windows in ledger["pressure"].items():
    for spot, *_ in windows:
        if spot not in spots:
            raise ValueError((journey, spot))
        observed[spot].add(journey)

buf = io.StringIO()
writer = csv.writer(buf, lineterminator="\n")
writer.writerow(["mode", "id", "kind", "name", "area", "place", *labels, "observed_on"])
for mode, title in enumerate(("Story", "Adventure", "Legend")):
    found = set()
    for line in (args.source / f"m{mode}").read_text().splitlines():
        if not line.startswith("Foe "):
            continue
        _, key, kind, *tail = line.split(maxsplit=3 + 2 * len(labels))
        i = int(key)
        s = spots[i]
        if i in found or kind != s["kind"] or s["name"] != tail[-1] or tail[:-1:2] != labels:
            raise ValueError((mode, line))
        found.add(i)
        values = list(map(int, tail[1:-1:2]))
        writer.writerow([title, key, kind, s["name"], s["area"], areas[s["area"]],
                         *values, " ".join(sorted(observed.get(i, ())))])
    if found != set(spots):
        raise ValueError((mode, sorted(set(spots) - found)))
    print(title, len(found), "opening comparisons")
print(len(observed), "placements with warnings in the journey sample")
with args.report.open("xb") as f:
    f.write(gzip.compress(buf.getvalue().encode(), mtime=0))
