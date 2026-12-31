"""Compare the Tekko gallery replay with and without joint observation.

For changes to sharing, inputs, world simulation or renderer wrappers. Not
scheduled as another replay on every release. Only synthetic, empty stores.
"""
import argparse
import csv
import filecmp
import os
from pathlib import Path
import re
import tempfile
from unittest.mock import patch

from presentation import count_frames, paths, roster
import tour


def pictures(name, requested=None):
    if name not in roster():
        raise ValueError(f"Unknown route {name}")
    points = tour.markers(paths(name)[1])
    names = list(points) if requested is None else list(requested)
    if not 1 <= len(names) <= 512:
        raise ValueError(f"{name} needs 1 to 512 pictures. Choose explicit --views for a long route.")
    if len(set(names)) != len(names) or not points.keys() >= set(names):
        raise ValueError(f"Duplicate or unknown pictures for {name}")
    if requested is not None:
        print(f"Comparing {len(names)} of {len(points)} pictures on {name}, full playback")
    return {key: points[key] for key in names}


def run(name, binary, log, points):
    route, _ = paths(name)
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


def check(name, points):
    with tempfile.TemporaryDirectory() as folder:
        plain, shared = Path(folder, "direct"), Path(folder, "observed")
        first, frames, images = run(name, "direct", plain, points)
        second, observed, watched = run(name, "observed", shared, points)
        assert first == second and frames == observed, f"Different playback on {name}"
        assert filecmp.cmp(plain, shared, shallow=False), f"Different simulation or saves on {name}"
        for key, image in images.items():
            assert image.size == watched[key].size == (640, 480)
            assert image.tobytes() == watched[key].tobytes(), f"Different pixels in {name} at {key}"
        print(f"PASS {name} direct and observed, {first[0][0]} inputs, {len(images)} views, "
              f"{len(frames)} frames, {first[0][1]} saves, states and paired banks identical")


def probe(name, binary, direct, points):
    route, _ = paths(name)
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


def compare_panels(name, first, second):
    if first == second:
        return
    if first and second:
        direct, watched = first[0][1], second[0][1]
        for a, b in zip(direct, watched):
            if a != b:
                raise AssertionError(f"Different flash samples on {name}, direct {a}, observed {b}")
        raise AssertionError(f"Different flash totals on {name}, direct {first[0][0]}, observed {second[0][0]}")
    raise AssertionError(f"Missing flash samples on {name}")


def check_probes(name, points):
    for binary in ("fullview", "twice"):
        first, frames, _ = probe(name, binary, True, points)
        second, observed, skipped = probe(name, binary, False, points)
        compare_panels(name, first, second)
        assert frames.keys() == observed.keys()
        for key, image in frames.items():
            assert image.tobytes() == observed[key].tobytes(), f"Different reference on {name} at {key}"
        print(f"PASS {name} {binary} matches direct, {skipped} unobserved draws omitted")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("routes", nargs="*")
    parser.add_argument("--views", nargs="+", help="compare these pictures on one full route")
    args = parser.parse_args()
    if args.views and len(args.routes) != 1:
        parser.error("name a single route before --views")
    for route in args.routes or ("inscribe", "weave", "warmbrick", "pail", "duckling", "whistle", "hurdle", "portrait", "friends", "pennant", "scull", "beeline", "hinges", "plimsoll", "cloudcup", "shutters", "gatewatch", "lampglass", "nightride", "dinah", "turnglass", "turnbell", "knocker", "cushion", "innkeys", "wayside", "goodhands", "captainsround", "onelamp", "oldfriend"):
        points = pictures(route, args.views)
        check(route, points)
        check_probes(route, points)
