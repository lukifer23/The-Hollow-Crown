#!/usr/bin/env python3
"""Verify the actual four pickups in Dot's Book, including every display sample."""
import csv
import math
from pathlib import Path
import sys

from motion import compare
from weapons import point, projected

# Area, site, reward tick, coin total and counts of honey, glass, cordial.
# Each before / after pair is from an earned visit in the complete journey.
FINDS = {
    "harrowAsleep": (88, 898, 68878, (492, 0, 7, 3), (517, 1, 7, 3)),
    "spoutAsleep": (89, 899, 63588, (422, 0, 5, 3), (452, 0, 7, 3)),
    "draughtAsleep": (90, 900, 72731, (557, 1, 7, 3), (587, 1, 7, 4)),
    "harpAsleep": (91, 901, 59383, (347, 0, 3, 3), (382, 0, 5, 3)),
}
ITEMS = ("coins", "find_honey", "find_glass", "find_cordial")
SAMPLE = ITEMS + ("find_dialog", "find_paid", "find_open", "find_faces",
                  "find_edge_x", "find_edge_y", "find_edge_z")


def inspect(name, folder, hz):
    area, site, claim, before, after = FINDS[name]
    with (folder / "frames.csv").open() as source:
        frames = list(csv.DictReader(source))
    samples = {}
    edge, faces, reply = [], [], set()
    for r in frames:
        tick = int(r["tick"])
        clock = tick - 1 + float(r["phase"])
        reading = claim <= tick < claim + 42
        if (int(r["area"]) != area or int(r["page"]) != (3 if reading else 2) or
                int(r["find_dialog"]) != (site if reading else -1)):
            raise ValueError(f"Different scene or dialogue at {clock}.")
        paid = tick >= claim
        if (int(r["find_paid"]) != paid or
                tuple(int(r[k]) for k in ITEMS) != (after if paid else before)):
            raise ValueError(f"Wrong item, reward or time of delivery at {clock}.")
        u = min(1., max(0., (clock - claim) / 32))
        if not math.isclose(float(r["find_open"]), u*u*(3-2*u), abs_tol=1e-6):
            raise ValueError(f"Lost opening motion at {clock}.")
        if reading:
            reply.add(tuple(r[k] for k in ("eye_x", "eye_y", "eye_z", "yaw", "pitch")))
            faces.append(int(r["find_faces"]))
            p = point(r, "find_edge_")
            x, y = projected(r, p)
            if not (abs(x) < .30 and .015 < y < .47):
                raise ValueError(f"Hidden behind text or out of frame at {clock}.")
            edge.append(p)
        if clock.is_integer():
            samples[tick] = tuple(r[k] for k in SAMPLE)
    if (len(reply) != 1 or len(edge) != 42*hz//60 or
            min(samples) >= claim or max(samples) <= claim+42):
        raise ValueError("Missing pickup, return to play or steady reply view.")
    if not (0 <= faces[-1] < faces[0] and max(faces) <= 800):
        raise ValueError("Unexpected dynamic mesh budget or the rewards remained behind.")
    if name == "spoutAsleep":
        if min(p[1] for p in edge) < .232 or max(p[1] for p in edge) < .55:
            raise ValueError("The wishes never broke the surface.")
    elif name == "harrowAsleep":
        if edge[0][1] < .22 or edge[-1][1] > .05:
            raise ValueError("The checked wrapper did not unfold.")
    else:
        # Measure a real leading vertex against the fixed basket and seat pins.
        if name == "draughtAsleep":
            hinge = (-11.912, .351, 12.874)
        else:
            hinge = (11.6 + .418*math.sin(.53), .491, 13.6 + .418*math.cos(.53))
        radius = math.dist(edge[0], hinge)
        if (edge[-1][1] - edge[0][1] < .32 or
                any(abs(math.dist(p, hinge) - radius) > .00002 for p in edge)):
            raise ValueError("The lid missed its circular track.")
    print(f"{name} {hz} Hz, {len(edge)} pickup samples, {max(faces)} dynamic faces")
    return samples


def check(name, paths):
    if not compare(paths[1], paths[2], hz30=paths[0]):
        raise ValueError("Different Metal frames, camera or state on shared ticks.")
    low, base, fast = [inspect(name, p, hz) for p, hz in zip(paths, (30, 60, 120))]
    if base != fast or any(base[t] != v for t, v in low.items()):
        raise ValueError("Different reward, clock or geometry on shared ticks.")
    print(f"PASS {name} at all three display rates, one reward and one opening")


if __name__ == "__main__":
    if len(sys.argv) != 5 or sys.argv[1] not in FINDS:
        raise SystemExit("Expected the Dot marker and its 30, 60 and 120 Hz folders.")
    try:
        check(sys.argv[1], [Path(s) for s in sys.argv[2:]])
    except (OSError, KeyError, ValueError) as error:
        raise SystemExit(str(error))
