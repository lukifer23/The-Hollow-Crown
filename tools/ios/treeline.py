#!/usr/bin/env python3
"""Check both Metal depth layers or time unmodified and bounded shadow draws."""

import argparse
from collections import Counter
import csv
import hashlib
import math
import os
from pathlib import Path
import re
import resource
import shutil
from statistics import median, quantiles
import subprocess
import tempfile

from PIL import Image, ImageChops

from cold_entries import CHECK, ROOT, prepare


VISITS = ("keeper", "friends")
IMAGES = ("hill", "arrival", "resident", "settled")
DEPTH = re.compile(r"Depth check (\d+) (\w+) (\d+) to (\d+) draws (\d+) to (\d+) triangles")
COLUMNS = ("tick eye_x eye_y eye_z yaw pitch lens horizon triangles shadow_triangles draws "
           "upload_bytes metal_KiB gpu_ms render_ms shadow_draws").split()


def delta(a, b):
    with Image.open(a) as x, Image.open(b) as y:
        if x.size != (2034, 1398) or x.size != y.size:
            raise ValueError(f"Unexpected image size at {a}, {b}")
        r, g, b = ImageChops.difference(x.convert("RGB"), y.convert("RGB")).split()
        h = ImageChops.lighter(ImageChops.lighter(r, g), b).histogram()
        return sum(h[1:]), sum(h[17:]), sum(h[65:])


def check_maps(log, path, mode):
    counts = Counter()
    full = kept = draws = retained = 0
    for edge, kind, a, b, x, y in DEPTH.findall(log):
        if kind != mode or not 0 < int(b) <= int(a) or not 0 < int(y) <= int(x):
            raise ValueError(f"Unexpected shadow workload in {path}")
        counts[int(edge)] += 1
        draws += int(a)
        retained += int(b)
        full += int(x)
        kept += int(y)
    # Title, Continue, refill, 60 steps, six times of day × eight
    # directions for each depth resolution. Require actual omissions.
    if counts != {1024: 111, 1536: 48} or kept >= full or retained >= draws:
        raise ValueError(f"Incomplete comparison {counts} in {path}")
    if "PASS treeline weather, 96 views" not in log:
        raise ValueError(f"Missing weather sweep in {path}")
    print(f"{path.name} matched {sum(counts.values())} pairs of depth maps, "
          f"{draws} to {retained} draws, {full} to {kept} shadow triangles")


def visit(root, name, mode, index, test, direct=False):
    path = root / f"{index:02d}-{name}-{test}"
    path.mkdir()
    shutil.copytree(root / name, path / "card")
    env = dict(os.environ, DF_METAL_DIAGNOSTICS="1", DF_PROBE_INTERRUPTION="1", MTL_DEBUG_LAYER="1")
    for key in ("DF_ALL_TERRAIN_SHADOWS", "DF_CHECK_TERRAIN_SHADOWS", "DF_SEPARATE_SHADOWS",
                "DF_LAYERED_SHADOWS", "DF_PRIVATE_PRESENT_DEPTH", "DF_STARTUP_REPORT",
                "DF_TIME_TREELINE", "DF_BEFORE_TITLE", "DF_RELOAD_ENTRY"):
        env.pop(key, None)
    env[f"DF_{mode.upper()}_SHADOWS"] = "1"
    if test == "audit":
        env["DF_CHECK_TERRAIN_SHADOWS"] = "1"
    steps = 240 if direct else 60
    if direct:
        env["DF_TIME_TREELINE"] = "1"
    if test == "full":
        env["DF_ALL_TERRAIN_SHADOWS"] = "1"
    output = path / "run.log"
    with output.open("wb") as f:
        result = subprocess.run([CHECK, path / "card", path, "--treeline", name],
                                env=env, stdout=f, stderr=subprocess.STDOUT)
    log = output.read_text()
    if (result.returncode or f"PASS treeline, {name} after {steps} steps" not in log
            or f"DFMetalGL shadows {mode}," not in log or "DFMetalGL:" in log):
        raise ValueError(f"Visit failed, see {output}")
    if test == "audit":
        check_maps(log, path, mode)
        print(f"{name} changed pixels at refill (any, >16, >64) "
              f"{delta(path / 'arrival.png', path / 'resident.png')}")
        return
    if "Depth check" in log:
        raise ValueError(f"Readback during timing in {output}")
    samples = []
    for line in log.splitlines():
        if line.startswith("Grove "):
            row = dict(zip(COLUMNS, map(float, line.split()[1:]), strict=True))
            if (row["tick"] != len(samples)+1 or not all(map(math.isfinite, row.values()))
                    or min(row[k] for k in ("gpu_ms", "render_ms", "draws", "shadow_draws")) <= 0):
                raise ValueError(f"Bad sample {line} in {output}")
            samples.append(row)
    if len(samples) != steps:
        raise ValueError(f"Missing measurements in {output}")
    return path, samples


def compare(pair, path, writer, direct):
    left, before = pair["full"]
    right, after = pair["bounded"]
    for name in (("settled",) if direct else IMAGES):
        if delta(left / (name+".png"), right / (name+".png"))[0]:
            raise ValueError(f"Image mismatch at {left} and {right}, {name}")
    for a, b in zip(before, after, strict=True):
        if any(a[k] != b[k] for k in COLUMNS[:9] + ["draws", "upload_bytes"]):
            raise ValueError(f"Changed scene in {path} at {a['tick']}")
        if b["shadow_draws"] > a["shadow_draws"] or b["shadow_triangles"] >= a["shadow_triangles"]:
            raise ValueError(f"Unexpected shadow cost at {path}, {a['tick']}")
    for folder, samples in pair.values():
        writer.writerows(dict(visit=folder.name, **s) for s in samples)
        timings = []
        for key in ("render_ms", "gpu_ms"):
            data = [s[key] for s in samples]
            timings.append(f"{median(data):.4f}/{quantiles(data, n=20, method='inclusive')[18]:.4f}")
        print(folder.name, "render and GPU median/P95 ms", *timings, flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--layered", action="store_true", help="require a layered shadow pass")
    p.add_argument("--pairs", type=int, default=0, help="time 1 to 20 alternating pairs instead of depth checks")
    p.add_argument("--direct", action="store_true", help="time 240 steps with natural streaming and no mid-run photos")
    args = p.parse_args()
    if args.direct and not args.pairs:
        p.error("--direct needs --pairs")
    if not 0 <= args.pairs <= 20:
        p.error("use 1 to 20 pairs, or omit for depth verification")
    mode = "layered" if args.layered else "separate"
    os.chdir(ROOT)
    resource.setrlimit(resource.RLIMIT_CORE, (0, resource.getrlimit(resource.RLIMIT_CORE)[1]))
    Path("build").mkdir(exist_ok=True)
    root = Path(tempfile.mkdtemp(prefix="treeline.", dir="build"))
    print(root, flush=True)
    prepare(root, VISITS)
    with (root / "build.txt").open("w") as f:
        print(mode, args.pairs, "direct" if args.direct else "refill",
              subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(), file=f)
        for binary in (CHECK, CHECK.with_name("default.metallib")):
            print(binary.name, hashlib.sha256(binary.read_bytes()).hexdigest(), file=f)
    if not args.pairs:
        for name in VISITS:
            visit(root, name, mode, 0, "audit")
        return
    with (root / "timings.tsv").open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["visit"]+COLUMNS, delimiter="\t")
        writer.writeheader()
        for index in range(1, args.pairs+1):
            for name in VISITS:
                order = ["full", "bounded"] if index % 2 else ["bounded", "full"]
                pair = {test: visit(root, name, mode, index, test, args.direct) for test in order}
                compare(pair, root, writer, args.direct)


if __name__ == "__main__":
    main()
