"""Real Metal flight, release and interrupted warnings for the patrol flyers."""
import csv
import math
from pathlib import Path
import sys

from motion import compare
from trail_motion import read as shot_history
from wolf_motion import angle, point


# First and last whole tick in the scene, including the last dissolve
# sample. The curtain and the 13-frame ticket are separate presentations.
ROUTES = {
    "arrow": (251, {3: (1871, 2084)}, [(1946, 3), (2073, 3)]),
    "kites": (239, {6: (2639, 2864), 7: (2639, 2864)}, [(2717, 6), (2790, 7)]),
    "visorLash": (222, {6: (2371, 2544), 7: (2371, 2592)}, [(2401, 6), (2487, 7)]),
}


def measure(series, actor, hz, name):
    kite = actor != 3
    mesh = (2639, 2831, 11324) if kite else (3964, 4604, 18416)
    if any(p["faces"] not in mesh or not 1 <= p["coverage"] <= 16 or
           (not p["fading"] and p["coverage"] != 16) for p in series):
        raise ValueError(f"Missing canopy or brasswork on {actor}")
    if any(b["coverage"] > a["coverage"] or a["frame"]+1 != b["frame"]
           for a, b in zip(series, series[1:])):
        raise ValueError("Reappearing or non-contiguous flyer")
    if name == "visorLash" and actor == 6:
        stopped = [p for p in series if p["tick"] >= 2511]
        if (not any(p["wind"] and 2498 <= p["tick"] < 2511 for p in series)
                or not stopped or stopped[-1]["coverage"] != 1
                or any(not p["fading"] or p["attacks"] != 1 or p["kick"] for p in stopped)):
            raise ValueError("Peal must drop out of the second warning without firing")
    live = [p for p in series if not p["fading"]]
    if min(p["opening"] for p in live) > -.14 or max(p["opening"] for p in live) < .98:
        raise ValueError("Incomplete stroke")
    if max(abs(p["drift"]) for p in live) < .15:
        raise ValueError("Missing bank")
    for part, limit in (("core", .124), ("head", .14), ("wing", .408), ("lower", .24), ("silk", .28)):
        peak = max(math.dist(point(a, part+i), point(b, part+i))
                   for i in ([""] if part in ("core", "head") else "01")
                   for a, b in zip(series, series[1:])) * hz/60
        if peak > limit:
            raise ValueError(f"{actor} {part} jumped {peak:.4f} m per tick")
    for i in "01":
        lengths = [("fore", "wrist", .6240), ("wrist", "wing", .7858 if kite else .7856),
                   ("cape", "heel", .4586), ("heel", "lower", .6757 if kite else .7512)]
        if not kite:
            lengths.append(("leg", "silk", .2004))
        for a, b, length in lengths:
            if any(abs(math.dist(point(p, a+i), point(p, b+i)) - length) > .00012 for p in series):
                raise ValueError(f"{actor} stretched {a} to {b}")
        for parts, threshold in ((("fore", "wrist", "wing"), 22), (("cape", "heel", "lower"), 1)):
            angles = [angle(*(point(p, k+i) for k in parts)) for p in live]
            if min(angles) < 123 or max(angles)-min(angles) < threshold:
                raise ValueError(f"Fold lost or inverted at {parts[1]}")
        if min(p["lower"+i+"_y"]-p["origin_y"]+1.23 for p in series) < .085:
            raise ValueError("A lower spar skimmed the floor")
        if kite and any(p["clearance"+i] < .13 or abs(p["length"+i]-.8406) > .0013
                        or math.dist(point(p, "leg"+i), point(p, "silk"+i)) > p["length"+i]
                        for p in series):
            raise ValueError("A silk edge clipped the floor or a link stretched")
    print(f"{hz} Hz, actor {actor}, {len(series)} poses, "
          f"lowest spar {min(p['lower'+i+'_y']-p['origin_y']+1.23 for p in series for i in '01'):.3f} m")


def inspect(path, hz, name):
    total, windows, releases = ROUTES[name]
    def read(file):
        with (path/(file+".csv")).open() as stream:
            return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    frames = read("frames")
    if len(frames) != (total*hz+59)//60:
        raise ValueError(f"Incomplete route at {hz} Hz")
    shots = shot_history(path, releases, hz)
    samples = [{} for f in frames]
    for p in read("signal"):
        i, actor = int(p["frame"]), int(p["id"])
        if (not all(map(math.isfinite, p.values())) or not 0 <= i < len(frames)
                or frames[i]["tick"] != p["tick"] or actor not in windows or actor in samples[i]):
            raise ValueError("Invalid pose or duplicate actor")
        samples[i][actor] = p
    for actor, (first, last) in windows.items():
        for f, scene in zip(frames, samples):
            # The final half tick of a continuous dissolve can still
            # cover one sample after the last visible whole tick.
            fading = name == "visorLash" and actor == 6 and f["phase"] == .5 and f["tick"] == last+1
            if (actor in scene) != (first <= f["tick"] <= last or fading):
                raise ValueError(f"Wrong visibility of {actor} at {f['tick']} phase {f['phase']}")
        measure([s[actor] for s in samples if actor in s], actor, hz, name)
    for tick, actor in releases:
        # 30 Hz can first see a shot one tick out. shot_history checks
        # that interval. Always inspect the exact half and whole launches.
        for i, f in enumerate(frames):
            if f["tick"] != tick:
                continue
            p = samples[i][actor]
            launch = [s for s in shots[i] if int(s["owner"]) == actor
                      and s["x"] == s["origin_x"] and s["z"] == s["origin_z"]]
            if len(launch) != 1 or p["charge"] < .9 or p["kick"] or p["opening"] > -.15:
                raise ValueError(f"Missing or premature shot at {tick}")
            s = launch[0]
            velocity = math.atan2(float(s["dx"]), float(s["dz"]))
            if (math.dist(point(p, "core"), [float(s[k]) for k in "xyz"]) > .00005
                    or abs(math.remainder(p["heading"]-velocity, math.tau)) > .0001):
                raise ValueError(f"Bolt missed the lantern at {tick}")
        if not any(tick+5 <= f["tick"] <= tick+7 and scene[actor]["kick"] > .9
                   for f, scene in zip(frames, samples)):
            raise ValueError(f"No recoil after {tick}")
    for scene in samples:
        for p in scene.values():
            del p["frame"]
    return list(zip(samples, shots))


def check(name, slow, normal, fast):
    if not compare(normal, fast, hz30=slow):
        raise ValueError("Metal images or gameplay changed at a matching tick")
    a, b, c = [inspect(path, hz, name) for path, hz in zip((slow, normal, fast), (30, 60, 120))]
    if a != b[::2] or b != c[1::2]:
        raise ValueError("Pose or projectile history changed between refresh rates")
    print(f"PASS {name}, {len(a)+len(b)} matching frames, {sum(len(p) for p,s in a+b)} matched poses")


if __name__ == "__main__":
    check(sys.argv[1], *(Path(arg) for arg in sys.argv[2:]))
