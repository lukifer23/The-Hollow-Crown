#!/usr/bin/env python3
"""Compare actual Metal terrain sampling and cold arrivals across four routes."""
import argparse
import os
from pathlib import Path
import re
import subprocess

from PIL import Image, ImageChops, ImageStat
from audit import frames, root

# byTheBells preserves the run-up to the original tick-7012 failure.
# The other three routes include the pass, two returns and every swappable
# 512-square district. Stop immediately if an expected view goes missing.
VIEWS = {
    "kettle": ("byTheBells", "kettleBank", "shellEyes"),
    "watch": ("firstWatch", "gateView", "highBirches"),
    "detour": ("orchardArch", "summitArch", "aloneOnThePass", "bellArch",
               "wickArch", "wickWest", "farmWest"),
    "footprints": ("oneLamp", "marchFirst"),
}
LABELS = [name for names in VIEWS.values() for name in names]


def capture(directory, expanded):
    directory.mkdir()
    env = dict(os.environ, REVIEW_DIR=str(directory), REVIEW_WIDTH="800", REVIEW_HEIGHT="550",
               REVIEW_MARKS=",".join(LABELS), REVIEW_BENCH="42", REVIEW_STABILITY="1",
               REVIEW_RESIDENCY="1", DF_METAL_DIAGNOSTICS="1")
    env.pop("DF_EXPAND_TERRAIN", None)
    if expanded:
        env["DF_EXPAND_TERRAIN"] = "1"
    log = directory / "full.log"
    with log.open("w") as out:
        result = subprocess.run(["tools/ios/replay.sh", "--capture", *VIEWS], cwd=root,
                                env=env, stdout=out, stderr=subprocess.STDOUT)
    if result.returncode:
        raise SystemExit("\n".join(log.read_text().splitlines()[-20:]))


def examine(directory, storage):
    log = (directory / "full.log").read_text()
    if f"Terrain paint uses {storage}\n" not in log:
        raise ValueError(f"{directory} did not exercise {storage}")
    stable = re.findall(r"^Same tick \d+ (\w+), 0/12 changed frames,", log, re.M)
    if stable != LABELS:
        raise ValueError(f"Incomplete settled captures in {directory}: {stable}")
    surveys = {r.split()[1]: r for r in log.splitlines() if r.startswith("Survey ")}
    if set(surveys) != set(LABELS) - {"byTheBells"}:
        raise ValueError(f"Incomplete camera coverage in {directory}")
    for label, sheet in (("kettleBank", 2), ("firstWatch", 3)):
        states = [s for s in log.splitlines() if s.startswith(f"Country {label} ")]
        if len(states) != 52 or any(f" ink {sheet}+0 waiting 0 " not in s for s in states):
            raise ValueError(f"Missing full terrain paint on arrival at {label}")
    views = {}
    for route, names in VIEWS.items():
        for row in frames(directory / route / "frames.tsv"):
            key = row["label"]
            if key in names:
                # Upload bytes change with the texture format.
                m = row["metrics"]
                views[key] = (row["tick"], row["page"], row["area"], row["focus"],
                              m[:4], m[5:], surveys.get(key))
    if list(views) != LABELS:
        raise ValueError(f"Incomplete replay in {directory}")
    return views


def compare(native, expanded):
    a, b = examine(native, "B5G6R5"), examine(expanded, "RGBA8")
    peak = 0
    for route, names in VIEWS.items():
        for key in names:
            if a[key] != b[key]:
                raise ValueError(f"Unmatched scene at {key}: {a[key]} versus {b[key]}")
            with Image.open(native / route / f"{key}.png") as one, \
                 Image.open(expanded / route / f"{key}.png") as two:
                if one.size != (800, 550) or two.size != one.size:
                    raise ValueError(f"Unexpected capture size at {key}")
                delta = ImageChops.difference(one.convert("RGB"), two.convert("RGB"))
            # Direct normalized sampling skips RGB8 rounding before
            # filtering. Evaluate each channel on the displayed result.
            stats = ImageStat.Stat(delta)
            if max(stats.mean) > 1 or max(stats.rms) > 2:
                raise ValueError(f"Terrain sampling mismatch at {key}: {stats.mean}, {stats.rms}")
            peak = max(peak, *stats.rms)
    print(f"PASS coast, pass and six districts, {len(a)} views, "
          f"{len(a)*24} stable repeats, peak channel RMS {peak:.3f}/255")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for captures and traces")
    folder = parser.parse_args().output.resolve()
    folder.mkdir()
    capture(folder / "native", False)
    capture(folder / "expanded", True)
    compare(folder / "native", folder / "expanded")
