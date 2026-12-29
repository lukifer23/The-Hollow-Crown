"""Compare the Tekko gallery replay with and without joint observation.

For changes to sharing, inputs, world simulation or renderer wrappers. Not
scheduled as another replay on every release. Only synthetic, empty stores.
"""
import csv
import filecmp
import os
from pathlib import Path
import re
import sys
import tempfile
from unittest.mock import patch

from presentation import count_frames, paths, roster
import tour


def run(name, binary, log):
    route, index = paths(name)
    points = tour.markers(index)
    frames = []
    reports = []

    def inspect(path, count):
        count_frames(path, count)
        with path.open() as data:
            for row in csv.DictReader(data):
                frames.append(tuple(row[key] for key in
                                    ("frame", "width", "area", "minute", "rain", "page", "tris",
                                     "calls", "actors", "cells", "actor_tris", "wild_drawn")))

    def report(stdout, count):
        proof = re.findall(r"^proof (\d+) ticks (\d+) writes$", stdout, re.M)
        assert len(proof) == 1 and int(proof[0][0]) == count * 2 and int(proof[0][1])
        assert stdout.count("jerks ") == int(binary == "observed")
        reports.append(proof[0])

    with patch.dict(os.environ, CROWN_WITNESS=str(log)):
        images = tour.replay(list(points), points, 480, "build/" + binary, route, True,
                             inspect=inspect, report=report)
    assert reports and frames and images.keys() == points.keys() and log.stat().st_size
    return reports, frames, images


def check(name):
    if name not in roster():
        raise ValueError(f"Unknown route {name}")
    with tempfile.TemporaryDirectory() as folder:
        plain, shared = Path(folder, "direct"), Path(folder, "observed")
        first, frames, images = run(name, "direct", plain)
        second, observed, watched = run(name, "observed", shared)
        assert first == second and frames == observed, f"Different playback on {name}"
        assert filecmp.cmp(plain, shared, shallow=False), f"Different simulation or saves on {name}"
        for key, image in images.items():
            assert image.size == watched[key].size == (640, 480)
            assert image.tobytes() == watched[key].tobytes(), f"Different pixels in {name} at {key}"
        print(f"PASS {name} direct and observed, {first[0][0]} inputs, {len(images)} views, "
              f"{len(frames)} frames, {first[0][1]} saves, states and paired banks identical")


def probe(name, binary, direct):
    route, index = paths(name)
    points = tour.markers(index)
    names = list(points) if binary == "fullview" else []
    reports = []
    skipped = 0

    def report(stdout, count):
        nonlocal skipped
        meshes, = re.findall(r"^Omitted (\d+) temporary meshes$", stdout, re.M)
        if direct:
            assert int(meshes) == 0
        else:
            assert int(meshes) > 0
        omissions = re.findall(r"^Omitted (\d+) unobserved draws$", stdout, re.M)
        if direct:
            assert not omissions
        else:
            skipped = int(omissions[0])
            assert len(omissions) == 1 and 0 < skipped < count
        if binary == "twice":
            result, = re.findall(r"^Checked flashes (\d+) frames (\d+) looks (\d+) followups (\d+) sources$", stdout, re.M)
            frames, looks, again, sources = map(int, result)
            panels = re.findall(r"^Panel \d+ [0-4] [0-9a-f]{16}$", stdout, re.M)
            assert frames == count and looks and sources <= again <= looks
            moved = re.findall(r"^0 moving by itself, .*", stdout, re.M)
            assert not moved, (name, direct, moved[:4])
            assert len(panels) == (looks + again) * 5, (name, direct, len(panels), result)
            reports.append((result, panels))

    with patch.dict(os.environ, LOOK="60", CROWN_FLASH_WITNESS="1"):
        if direct:
            os.environ["CROWN_ALL_DRAWS"] = "1"
        else:
            os.environ.pop("CROWN_ALL_DRAWS", None)
        images = tour.replay(names, points, 480, "build/" + binary, route, True,
                             inspect=lambda path, frames: count_frames(path, frames - skipped),
                             report=report)
    return reports, images, skipped


def check_probes(name):
    for binary in ("fullview", "twice"):
        first, frames, _ = probe(name, binary, True)
        second, observed, skipped = probe(name, binary, False)
        assert first == second, f"Different flash panels on {name}"
        assert frames.keys() == observed.keys()
        for key, image in frames.items():
            assert image.tobytes() == observed[key].tobytes(), f"Different reference on {name} at {key}"
        print(f"PASS {name} {binary} matches direct, {skipped} unobserved draws omitted")


if __name__ == "__main__":
    for route in sys.argv[1:] or ("inscribe", "weave", "warmbrick", "pail", "duckling", "whistle", "hurdle", "portrait", "friends", "pennant", "scull", "beeline", "hinges", "plimsoll", "cloudcup", "shutters", "gatewatch", "lampglass", "nightride", "dinah", "turnglass", "turnbell", "knocker", "cushion", "innkeys"):
        check(route)
        check_probes(route)
