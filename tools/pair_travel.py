"""Compare two matched travel segments without combining devices or routes.

Use tools/segment.py --keep-frames on each build. Supply the two output
directories, each next to its own .csv or .csv.gz. Use the same machine and
audio settings. A pair proves matching inputs and submissions, not screen
identity or the time a player took to decide.
"""
import argparse
from collections import Counter
import hashlib
from itertools import zip_longest
import json
import math
from pathlib import Path

from save_report import rows


def inputs(folder):
    receipt = json.loads((folder / "segment.json").read_text())
    root = folder.resolve()
    files = receipt["files"]
    if receipt["route"] + ".txt" not in files or not any(k.endswith(".save") for k in files):
        raise ValueError("Expected a seeded controller journey")
    for name, digest in files.items():
        path = root / name
        if path.name != name or path.is_symlink() or not path.is_file():
            raise ValueError("Invalid segment member")
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Changed segment member {name}")
    if {p.name for p in root.iterdir()} != set(files) | {"segment.json"}:
        raise ValueError("Unexpected file in the starting profile")
    trace = [p for suffix in (".csv", ".csv.gz") if (p := Path(str(folder) + suffix)).is_file()]
    if len(trace) != 1 or receipt["frames"] <= 0 or receipt["start"] + receipt["frames"] != receipt["whole"]:
        raise ValueError("Expected one frame log for the complete segment")
    program = receipt.pop("arm")
    return program, receipt, rows(trace[0])


# Compare what the renderer got to draw, irrespective of when the data was
# prepared. An improvement may turn a cold arrival into a warm one.
SAME = ("source_area", "area", "source_page", "page", "phase", "width", "render_area",
        "actors", "cells", "tris", "calls", "static_tris", "actor_tris", "index_bytes")
TIMES = ("ms", "command_to_swap_ms", "save_ms", "stream_ms", "map_cpu_ms", "upload_ms")


def match(left, right, expected):
    totals = [Counter(), Counter()]
    arrivals = []
    count = 0
    previous = None
    for i, pair in enumerate(zip_longest(left, right)):
        a, b = pair
        for n, r in enumerate(pair):
            if r is None or None in r or None in r.values() or int(r["frame"]) != i:
                raise ValueError(f"Incomplete frame {i}")
            if previous is not None and r["source_area"] != previous:
                raise ValueError(f"Broken area sequence at frame {i}")
            for name in TIMES:
                value = float(r[name])
                if not math.isfinite(value) or value < 0:
                    raise ValueError(f"Bad {name} at frame {i}")
                totals[n][name] += value
            if float(r["command_to_swap_ms"]) > float(r["ms"]) + .1:
                raise ValueError(f"Bad command interval at frame {i}")
            totals[n]["over100"] += float(r["ms"]) > 100
            upload, memory = int(r["upload_bytes"]), int(r["rss_kib"])
            if upload < 0 or memory < 0:
                raise ValueError(f"Bad transfer or memory reading at frame {i}")
            totals[n]["upload_bytes"] += upload
            totals[n]["peak_kib"] = max(totals[n]["peak_kib"], memory)
        for name in SAME:
            if a[name] != b[name]:
                raise ValueError(f"Mismatch at frame {i}, {name} {a[name]} vs {b[name]}")
        if bool(float(a["save_ms"])) != bool(float(b["save_ms"])):
            raise ValueError(f"Save timing window changed at frame {i}")
        if not i or a["source_area"] != a["area"] or any(
                int(row["gate_fallback"]) or float(row["ms"]) > 100 for row in pair):
            arrivals.append(pair)
        previous = a["area"]
        count += 1
    if count != expected or not count:
        raise ValueError(f"Found {count} of {expected} frames")
    return totals, arrivals


def compare(before, after):
    if before.samefile(after):
        raise ValueError("Use two separate runs")
    old, a, left = inputs(before)
    new, b, right = inputs(after)
    if a != b:
        raise ValueError("Different recordings, markers or starting banks")
    totals, events = match(left, right, a["frames"])
    print(a["route"], a["marker"], a["frames"], "frames, packaged ARM IDs", old, new)
    print(" frame  from>to    frame ms     command       save       stream        CPU       upload")
    for x, y in events:
        print(f"{x['frame']:>6} {x['source_area']:>4}>{x['area']:<3}",
              *(f"{float(x[k]):6.2f}/{float(y[k]):5.2f}" for k in TIMES))
    for label, counts in zip(("before", "after"), totals):
        print(label, {k: round(v, 3) for k, v in counts.items()})
    print("PASS same commands, traveler, area changes, submitted counts and save frames")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("before", type=Path)
    cli.add_argument("after", type=Path)
    args = cli.parse_args()
    compare(args.before, args.after)
