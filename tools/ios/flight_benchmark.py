#!/usr/bin/env python3
"""Alternate Mac Metal replays over earned Kite Sea flights, Last Watch and its perches."""
import argparse
import csv
import hashlib
import math
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from audit import pages
from benchmark import median, p95
from watch_windows import GATE_WINDOWS

# Same windows as the motion album. Keep reading frames for matching but
# do not time a page of stationary text as if it were a moving approach.
APPROACHES = (("sails", 176, 78), ("eggs", 178, 5), ("pears", 171, 34),
              ("fire", 32, 84), ("gate", 215, 1))
GATE = tuple((name, mark-first, last-mark+1) for name, first, mark, last in GATE_WINDOWS)
WATCH = (("gilded", 116, 98), ("rideAlong", 355, 295))
# The pilot saves and reloads on the high path, then opens a map
# just after returning to the Stair. Time only the walk in each case.
PERCHES = (("thePerch", 138, 1), ("highShelf", 37, 27), ("twoPerches", 113, 1))
WALKS = {"thePerch": range(6790, 6929), "highShelf": [7723, *range(7730, 7787)],
         "twoPerches": range(8449, 8559)}
MATCH = ("frame tick phase page area pose x z eye_x eye_y eye_z yaw pitch lens_scale "
         "first_person precipitation character tool form mount wing_beat wing_fold").split()


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def failure_detail(path):
    # Keep the first failing submission and the game tick together.
    # Even a process that dies before its first capture has a log.
    lines = path.read_text(errors="replace").splitlines()
    failure = next((s for s in lines if s.startswith("DFMetalGL: command ")), "")
    reason = next((s for s in lines if s.startswith("Failed ")), "")
    return "\n".join(s for s in (failure, reason) if s) or "\n".join(lines[-3:])


def run_logged(command, env, path):
    with path.open("w") as log:
        status = subprocess.run(command, env=env, stdout=log, stderr=log).returncode
    if status:
        raise ValueError(f"Exit {status}, see {path}\n{failure_detail(path)}")


def capture(binary, pilot, path, spec, env, route):
    name, before, after = spec
    path.mkdir(parents=True)
    (path/"play").mkdir()
    # These are motion.sh's descriptors. The replay still draws, waits,
    # reads back all pixels and verifies the journey. Skip the encoder.
    redirect = ('exec "$@" 3>/dev/null 4>"$REVIEW_DIR/frames.csv" '
                '5>"$REVIEW_DIR/actors.csv" 6>"$REVIEW_DIR/shots.csv"')
    if route == "sail":
        redirect += ' 9>"$REVIEW_DIR/sailback.csv"'
    width, height = ("2034", "1398") if route != "kite" else ("864", "594")
    command = ["/bin/bash", "-c", redirect, "flight", binary, width, height, "2", "a",
               route, pilot/"route", pilot/"points.txt", path/"play", path, path/"frames.tsv"]
    run = dict(env, REVIEW_DIR=str(path), REVIEW_MOTION=f"{name},{before},{after},60")
    run_logged(command, run, path/"log")
    with (path/"frames.csv").open() as source:
        rows = list(csv.DictReader(source))
    if len(rows) != before+after:
        raise ValueError(f"Incomplete approach in {path}")
    start = int(rows[0]["tick"])
    if route == "watch" and (name, start, start+before, start+len(rows)-1) not in GATE_WINDOWS:
        raise ValueError(f"Unexpected real-time window for {name} at {start}")
    for i, row in enumerate(rows):
        if (int(row["frame"]) != i or int(row["tick"]) != start+i or float(row["phase"]) != 1
                or not math.isfinite(float(row["gpu_ms"])) or float(row["gpu_ms"]) <= 0):
            raise ValueError(f"Invalid sample {i} in {path}")
    if route == "sail":
        with (path/"sailback.csv").open() as source:
            bodies = list(csv.DictReader(source))
        if (len(bodies) != len(rows) or any(b["tick"] != r["tick"] or b["frame"] != r["frame"]
                                            for b, r in zip(bodies, rows))):
            raise ValueError(f"Incomplete Sailback pose log in {path}")
    return rows


def summary(tag, name, rows):
    gpu = [float(row["gpu_ms"]) for row in rows]
    triangles = [int(row["triangles"]) for row in rows]
    if not rows:
        raise ValueError(f"No gameplay in {tag} {name}")
    return (f"{tag:9} {name:6} {len(gpu):5} {median(triangles):8.0f}"
            f" {median(gpu):8.4f} {p95(gpu):8.4f} {max(gpu):8.4f}")


def compare(reference, scene=None):
    # This experiment isolates a renderer change. Both binaries read the
    # same verified data tree and input. Rebuild each host before running.
    current = Path.cwd()
    manifest = Path("ios/Generated/DawnforgeData/manifest.txt")
    if (reference/manifest).read_bytes() != (current/manifest).read_bytes():
        raise ValueError("Resource manifests differ. Compare builds using identical assets.")
    out = Path(tempfile.mkdtemp(prefix="flight-pair.", dir="build")).resolve()
    print(f"Logs and traces in {out}", flush=True)
    report = [f"Manifest {digest(manifest)}"]
    bins = {"before": reference, "after": current}
    for version, tree in bins.items():
        dest = out/version
        dest.mkdir()
        for name in ("replay", "default.metallib"):
            shutil.copy(tree/"build/ios-host"/name, dest)
            report.append(f"{version} {name} {digest(dest/name)}")

    pilot = out/"pilot"
    pilot.mkdir()
    env = {k: v for k, v in os.environ.items() if not k.startswith("REVIEW_")}
    env.update(MTL_DEBUG_LAYER="1", DF_METAL_DIAGNOSTICS="1", REVIEW_WARMUP="30",
               REVIEW_SCENE_ONLY="1", REVIEW_ACTORS="1", REVIEW_SHOTS="1")
    route, legs = {None: ("kite", APPROACHES), "watch": ("sail", WATCH),
                   "perches": ("sail", PERCHES), "gate": ("watch", GATE)}[scene]
    if route == "sail":
        env["REVIEW_SAILBACK"] = "1"
    if scene:
        env["REVIEW_SCENE_ONLY"] = "0"
        report.append(f"Last Watch, {scene}, route {route} at 2034x1398 High, with HUD")
    active = pages.index("SKY_LIFT" if scene == "watch" else "PLAY")
    run_logged(["build/adventure", pilot, route, "route"], env, out/"pilot.log")
    report.append(f"Pilot {digest(pilot/'route')}")
    # Persist provenance even when a failed process invalidates the comparison.
    (out/"inputs.txt").write_text("\n".join(report)+"\n")
    report.append("Run       Leg   Frames     Tris    GPU50    GPU95   GPUmax  (Mac Metal ms)")
    matched = {}
    totals = {version: [] for version in bins}
    for run, reverse in enumerate((False, True, True, False), 1):
        order = list(bins)
        if reverse:
            order.reverse()
        for version in order:
            key = f"{run}-{version}"
            samples = []
            offset = (run-1) % len(legs)
            for spec in legs[offset:]+legs[:offset]:
                name = spec[0]
                path = out/key/name
                frames = capture(out/version/"replay", pilot, path, spec, env, route)
                state = [tuple(frame[k] for k in MATCH) for frame in frames]
                if route == "sail":
                    state.append(digest(path/"sailback.csv"))
                if state != matched.setdefault(name, state):
                    raise ValueError(f"Camera or gameplay mismatch in {path}")
                playing = [row for row in frames if int(row["page"]) == active]
                if scene in ("watch", "gate") and len(playing) != len(frames):
                    raise ValueError(f"Unexpected page in {path}")
                if scene == "perches" and [int(r["tick"]) for r in playing] != list(WALKS[name]):
                    raise ValueError(f"Missing or unexpected ground frames in {path}")
                report.append(summary(key, name, playing))
                samples.extend(playing)
            report.append(summary(key, "all", samples))
            print(report[-1], flush=True)
            totals[version].extend(samples)
    for version, rows in totals.items():
        report.append(summary(version, "all", rows))
        print(report[-1])
    (out/"report.txt").write_text("\n".join(report)+"\n")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("reference", type=Path, help="Source directory of the previous built version")
    scene = cli.add_mutually_exclusive_group()
    for key, label in (("perches", "Earned approach and both arrivals on foot"),
                       ("watch", "Sailback climbs and descents at cover resolution"),
                       ("gate", "Last Watch from road, gateway and courtyard")):
        scene.add_argument("--"+key, action="store_const", const=key, dest="scene", help=label)
    args = cli.parse_args()
    try:
        compare(args.reference.resolve(), args.scene)
    except ValueError as error:
        raise SystemExit(str(error)) from error
