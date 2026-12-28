"""Compare --bench --trace --scene-times CSVs from controlled runs.

Supply the expected total frame count, even for a single-area slice.
Check controller bytes, build, device and starting saves separately.
Run save_report.py for the accompanying durable save events.
"""
import argparse
import math
import statistics
from itertools import zip_longest
from pathlib import Path

from save_report import rows


PARTS = "assembly_ms sky_ms terrain_ms moving_ms ui_ms walker_ms sites_ms wild_ms party_ms".split()
TIMES = ["ms", "sim", "draw", "swap", "command_to_swap_ms", *PARTS]
COUNTS = "tris static_tris actor_tris actors walker_tris site_tris wild_tris party_tris".split()
CONTEXT = "frame phase area render_area source_area source_page page minute rain outdoors width".split()


def compare(paths, frames, area):
    samples = [[] for _ in paths]
    last, streak, worst = [-2] * len(paths), [0] * len(paths), [0] * len(paths)
    keys, seen = None, 0
    for i, group in enumerate(zip_longest(*map(rows, paths))):
        for j, row in enumerate(group):
            if not row or None in row or None in row.values() or row["frame"] != str(i):
                raise ValueError(f"{paths[j]} missing or malformed frame {i}")
            if keys is None:
                required = TIMES + COUNTS + CONTEXT + ["rss_kib", "save_ms"]
                if not set(required).issubset(row):
                    raise ValueError(f"{paths[j]} lacks scene or timing columns")
                keys = [k for k in row if not k.endswith("_ms")
                        and k not in {"ms", "sim", "draw", "swap", "rss_kib"}]
            if row.keys() != group[0].keys():
                raise ValueError(f"different columns at frame {i}")
            if j:
                for key in keys:
                    if row[key] != group[0][key]:
                        raise ValueError(f"{paths[j]} frame {i} differs in {key}")
            for key in TIMES + COUNTS + ["rss_kib", "save_ms"]:
                value = float(row[key])
                if not math.isfinite(value) or value < 0:
                    raise ValueError(f"{paths[j]} frame {i} invalid {key}")
            if row["phase"] != "play" or (area is not None and int(row["area"]) != area):
                continue
            samples[j].append([float(row[key]) for key in TIMES + COUNTS + ["rss_kib"]])
            if float(row["ms"]) >= 30:
                streak[j] = streak[j] + 1 if i == last[j] + 1 else 1
                worst[j] = max(worst[j], streak[j])
                last[j] = i
        seen += 1
    if seen != frames or not samples[0]:
        raise ValueError(f"{seen} frames expected {frames}, {len(samples[0])} selected")
    print(f"{seen} frames, {len(keys)} non-timing columns, {len(samples[0])} selected play frames")
    for path, sample, late in zip(paths, samples, worst):
        columns = dict(zip(TIMES + COUNTS + ["rss_kib"], zip(*sample)))
        n, times = len(sample), columns["ms"]
        print(path, f"{1000*n/sum(times):.2f} presentations/s,",
              int(max(columns["rss_kib"])), "KiB peak in sample")
        print(">=30/60/100 ms, longest >=30 ms streak",
              *(sum(v >= x for v in times) for x in (30, 60, 100)), late)
        print("CPU submission includes driver waits. Assembly includes walker, sites, wild and party.")
        print("sky_ms includes opaque models and stills. moving_ms covers alpha and first-person hands.")
        print(f"{'measure':<20}  median      p95      p99    worst")
        for key in TIMES + COUNTS:
            x = sorted(columns[key])
            print(f"{key:<20}", *(f"{v:8.3f}" for v in
                  (statistics.median(x), x[math.ceil(.95*n)-1], x[math.ceil(.99*n)-1], x[-1])))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path, nargs="+")
    parser.add_argument("--frames", required=True, type=int)
    parser.add_argument("--area", type=int)
    args = parser.parse_args()
    compare(args.csv, args.frames, args.area)
