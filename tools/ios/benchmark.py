#!/usr/bin/env python3
"""Summarize or compare the same measured views from offscreen Metal."""
import argparse
import math
from pathlib import Path
import statistics
from audit import frames


def measured(directory):
    scenes = {}
    for path in sorted(directory.glob("*/frames.tsv")):
        for row in frames(path):
            if row["samples"]:
                key = (row["route"], row["label"], row["tick"], *row["metrics"][:2])
                if row['label'].startswith('house-') and ('house' not in row or key in scenes):
                    raise ValueError(f"Missing or duplicate village measurement at {key}")
                scenes[key] = row
    if not scenes:
        raise ValueError(f"No timed pictures under {directory}. Use REVIEW_BENCH with --capture.")
    return scenes


def median(values):
    return statistics.median(values)


def p95(values):
    return sorted(values)[math.ceil(len(values)*.95)-1]


def report(primary, reference):
    samples = measured(primary)
    previous = measured(reference) if reference else {}
    if reference and previous.keys() != samples.keys():
        raise ValueError(f"Routes, markers, ticks or scene sizes differ. {previous.keys() ^ samples.keys()}")
    if previous:
        for key, row in samples.items():
            if row.get("house") != previous[key].get("house"):
                raise ValueError(f"Village time, quality, camera, light, crowd, equipment or weather changed at {key}")
    print("Host Metal, milliseconds per warmed picture. Submission excludes the final GPU wait.")
    print("route/marker                 size       n   cpu50   gpu50   gpu95  wall95  MiB   tris    KB lamps sprites plants weather"
          + ("  delta GPU50" if previous else ""))
    for key, row in samples.items():
        route, label, _, width, height = key
        cpu, wall, gpu, memory = zip(*row["samples"])
        triangles, _, upload = row["metrics"][2:5]
        lights, particles = row['metrics'][10:12] if len(row['metrics']) >= 15 else ('-', '-')
        plants = row['metrics'][12] if len(row['metrics']) >= 17 else '-'
        weather = row['metrics'][14] if len(row['metrics']) >= 18 else '-'
        gpu = [t for t in gpu if t>0]
        gpu50 = median(gpu) if gpu else math.nan
        gpu95 = p95(gpu) if gpu else math.nan
        diff = ""
        if previous:
            baseline = [s[2] for s in previous[key]["samples"] if s[2]>0]
            if baseline:
                diff = f"  {gpu50-median(baseline):+8.3f}"
        print(f"{route+'/'+label:26s} {width:4}x{height:<4} {len(cpu):4}"
              f" {median(cpu):7.3f} {gpu50:7.3f} {gpu95:7.3f} {p95(wall):7.3f}"
              f" {max(memory)/1024:5.1f} {triangles:6} {upload/1024:5.0f} {lights:>5} {particles:>7} {plants:>6} {weather:>7}{diff}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--reference", type=Path)
    args = cli.parse_args()
    report(args.directory, args.reference)
