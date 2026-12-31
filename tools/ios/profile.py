#!/usr/bin/env python3
"""Report measurements from a DF_PROFILE run without extrapolating device FPS."""
import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(fraction * len(ordered))-1)] if ordered else 0


def summarize(path, warmup):
    groups = defaultdict(list)
    with path.open(newline="") as fp:
        data = csv.DictReader(fp)
        # If the app is still writing, ignore a partially flushed final line.
        frames = [{k: float(v) for k, v in row.items()} for row in data if all(row.values()) and row["audio_samples"].isdecimal()]
    if not frames:
        raise ValueError(f"no complete frames in {path}")
    for i, row in enumerate(frames):
        if i < warmup:
            continue
        row["cpu"] = row["sim_ms"] + row["draw_ms"] + row["present_ms"]
        groups[int(row["page"]), int(row["area"]), int(row["width"]), int(row["height"])].append(row)
    audio = int(frames[-1]["audio_samples"] - frames[0]["audio_samples"])
    elapsed = sum(row["dt_ms"] for row in frames[1:])/1000
    print(f"{path.name}   {len(frames)} callbacks, {elapsed:.2f}s, {audio} queued samples, "
          f"peak RSS {max(f['rss_kib'] for f in frames)/1024:.1f} MiB")
    print(f"Skipping {warmup} startup frames. Cadence uses display-link intervals. "
          "GPU times trail by up to three submissions.")
    print("page/area  resolution  frames  queued/s    p95dt    p99dt  cpu p95  gpu p95"
          "   tris  draws   KB/frame  resident  passes")
    for (page, area, w, h), group in groups.items():
        def p(key, q=.95):
            return percentile([row[key] for row in group], q)

        def avg(key):
            return statistics.fmean(row[key] for row in group)

        gpu = [r["gpu_ms"] for r in group if r["gpu_ms"] > 0]
        gpu_time = f"{percentile(gpu, .95):7.2f}" if gpu else "    n/a"
        fps = 1000 * avg("presented") / avg("dt_ms")
        print(f"{page:4}/{area:<3}  {w:4}x{h:<4}   {len(group):5}  {fps:8.2f}"
              f"  {p('dt_ms'):7.2f}  {p('dt_ms', .99):7.2f}  {p('cpu'):7.2f}  {gpu_time}"
              f" {avg('triangles'):6.0f} {avg('draws'):6.1f} {avg('upload_bytes')/1000:10.1f}"
              f" {avg('resident_draws'):9.1f}  {avg('passes'):6.2f}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("capture", type=Path, nargs="+")
    cli.add_argument("--warmup", type=int, default=60, help="discard this many initial frames")
    args = cli.parse_args()
    for capture in args.capture:
        summarize(capture, args.warmup)
