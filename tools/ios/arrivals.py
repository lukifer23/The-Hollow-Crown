#!/usr/bin/env python3
"""Index the first playable view of each area, or compare two matched runs."""
import argparse
import csv
import math
import statistics
import subprocess
from pathlib import Path

from PIL import Image
from audit import frames, root

LENS = "eye_x eye_y eye_z yaw pitch lens"
CONDITIONS = ("minute quality " + LENS +
              " daylight actors weapon coat sun mist cloud rain snow wind fog rumble lying bow")
TRAVELER = "x z heading outfit style xp gold"
TIMING = "cpu_ms wall_ms gpu_ms metal_KiB"
COLUMNS = ("id name route tick frame width height " + CONDITIONS + " " + TRAVELER +
           " triangles draws shadow_triangles samples " + TIMING).split()


def areas():
    lines = subprocess.check_output([root / "build/ios-host/canvas"], text=True)
    return {int(i): (name, kind) for group, i, name, _, kind in
            (s.split("\t") for s in lines.splitlines() if s.startswith("area\t"))}


def index(directory, names, quality, samples):
    found = {}
    for path in sorted(directory.glob("*/frames.tsv")):
        for r in frames(path):
            i = r["area"]
            if "arrive" not in r:
                continue
            name, kind = names[i]
            prefix = "approach" if kind in {"landscape", "flight", "open-air"} else "room"
            if (r["page"] != "PLAY" or i in found or r["label"] != f"{prefix}{i:03d}" or
                    "traveler" not in r or len(r["samples"]) != samples):
                raise ValueError(f"Bad or duplicate arrival in {path} at {r['tick']}")
            met = r["metrics"]
            data = list(zip(*r["samples"]))
            if (len(data) != 4 or int(r["arrive"][1]) != quality or
                    not all(math.isfinite(float(v)) for v in r["arrive"] + r["traveler"]) or
                    not all(math.isfinite(x) and x > 0 for rec in data for x in rec)):
                raise ValueError(f"Wrong profile or invalid measurements for {name}")
            image = path.with_name(r["label"] + ".png")
            with Image.open(image) as shot:
                width, height = shot.size
                shot.verify()
            # High/Ultra normally render the world at full drawable size, but
            # record the screenshot size independently of internal resolution.
            values = [f"area/{i}", name, r["route"], r["tick"], r["label"], width, height,
                      *r["arrive"], *r["traveler"], met[2], met[3], met[8], samples,
                      *(f"{statistics.median(rec):.5f}" for rec in data)]
            if len(values) != len(COLUMNS):
                raise ValueError("Inconsistent measurements")
            fields = dict(zip(COLUMNS, values))
            found[i] = fields, image, r
    if set(found) != set(names):
        raise ValueError(f"Missing visits in {directory}: {sorted(set(names)-set(found))}")
    return found


def compare(current, reference, allow_view, allow_art):
    changed, reframed = set(), set()
    for i, (row, path, r) in current.items():
        before, old, prev = reference[i]
        keys = ("route tick width height minute quality daylight actors weapon coat sun mist cloud "
                "rain snow wind fog rumble lying bow " + TRAVELER).split()
        differences = [k for k in keys if row[k] != before[k]]
        differences += [k for k in ("area", "page", "focus", "context") if r[k] != prev[k]]
        if differences:
            raise ValueError(f"Different game or capture state at {row['name']}: {differences}")
        if any(row[k] != before[k] for k in LENS.split()):
            reframed.add(i)
        with Image.open(path) as a, Image.open(old) as b:
            if a.convert("RGBA").tobytes() != b.convert("RGBA").tobytes():
                changed.add(i)
    print(f"{len(current)-len(changed)} identical images, changed {sorted(changed)}, "
          f"camera changes {sorted(reframed)}")
    if reframed != allow_view or changed != allow_view | allow_art:
        raise ValueError("Unexpected difference or missing change. Check the matched frames.")


def gallery(rows, out):
    out.mkdir(parents=True, exist_ok=True)
    font = root / "ios/ThirdParty/fonts/LiberationSans-Bold.ttf"
    ids = sorted(rows)
    for first in range(0, len(ids), 16):
        group = ids[first:first + 16]
        args = ["magick", "montage", "-font", str(font), "-pointsize", "13", "-fill",
                "#f8de9f", "-background", "#10192b", "-gravity", "center"]
        for i in group:
            row, image, _ = rows[i]
            args.extend(("-label", f"{i:03d}   {row['name']}", str(image)))
        name = out / f"areas-{group[0]:03d}-{group[-1]:03d}.jpg"
        subprocess.run(args + ["-tile", "4x", "-geometry", "231x+3+4", "-quality", "86",
                               str(name)], check=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("directory", type=Path)
    ap.add_argument("--quality", type=int, choices=range(4), default=2)
    ap.add_argument("--samples", type=int, default=8)
    ap.add_argument("--table", type=Path)
    ap.add_argument("--gallery", type=Path)
    ap.add_argument("--reference", type=Path)
    ap.add_argument("--view", nargs="+", type=int, default=[], help="Exact reframed area IDs")
    ap.add_argument("--art", nargs="+", type=int, default=[], help="Exact same-camera changes")
    args = ap.parse_args()
    if ((args.art or args.view) and not args.reference) or set(args.art) & set(args.view):
        ap.error("Use disjoint --art and --view lists with a reference.")
    names = areas()
    rows = index(args.directory, names, args.quality, args.samples)
    if args.reference:
        other = index(args.reference, names, args.quality, args.samples)
        compare(rows, other, set(args.view), set(args.art))
    if args.table:
        with args.table.open("w", newline="") as f:
            table = csv.DictWriter(f, COLUMNS, delimiter="\t", lineterminator="\n")
            table.writeheader()
            table.writerows(rows[i][0] for i in sorted(rows))
    if args.gallery:
        gallery(rows, args.gallery)
    measurements = [v for _, _, r in rows.values() for v in r["samples"]]
    cpu, wall, gpu, metal = zip(*measurements)
    print(f"PASS {len(rows)} areas, {len(measurements)} samples. Mac medians "
          f"CPU {statistics.median(cpu):.3f}, wall {statistics.median(wall):.3f}, "
          f"GPU {statistics.median(gpu):.3f} ms, "
          f"GPU p95 {sorted(gpu)[math.ceil(.95*len(gpu))-1]:.3f} ms, "
          f"peak Metal {max(metal)/1024:.1f} MiB.")


if __name__ == "__main__":
    main()
