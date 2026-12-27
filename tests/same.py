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


if __name__ == "__main__":
    for route in sys.argv[1:] or ("inscribe", "weave", "warmbrick"):
        check(route)
