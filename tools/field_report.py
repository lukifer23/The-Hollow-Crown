"""Compare a full fieldprobe run to draws with exactly one layer suppressed.

For each prefix supply .csv, .frames.csv and .saves.csv (optionally gzipped).
Use --scene-times and sample from zero at stride one. First run draws everything.
Verify the executable, trace, device and starting bank bytes before comparison.
"""
import argparse
import math
from pathlib import Path
import statistics

from save_report import rows


LAYERS = {
    "villagers": {"site_tris"},
    "pets": {"walker_tris"},
    "party": {"party_tris"},
    "wildlife": {"wild_drawn", "wild_framed", "wild_tris", "insects", "wing_framed", "nectar_tris"},
    "march": set(),
    "road": set(),
}
DRAW = {"actor_tris", "actors", "tris", "calls", "scene_vertices", "moving_tris", "omit"}
METRICS = {"ms", "sim", "draw", "swap", "rss_kib", "resident_kib"}


def series(prefix, kind):
    path = Path(str(prefix) + kind + ".csv")
    gz = path.with_suffix(".csv.gz")
    if path.exists() == gz.exists():
        raise ValueError(f"Need exactly one of {path} or {gz}")
    return rows(gz if gz.exists() else path)


def agree(ref, row, skip, where):
    if not row or None in row or None in row.values() or ref.keys() != row.keys():
        raise ValueError(f"Missing or malformed data at {where}")
    for key, value in row.items():
        if key in METRICS or key.endswith("_ms"):
            number = float(value)
            if not math.isfinite(number) or number < 0:
                raise ValueError(f"Invalid {key} at {where}")
        elif key not in skip and value != ref[key]:
            raise ValueError(f"Uncontrolled change in {key} at {where}")


def compare(paths, frames, area):
    if not 0 < frames <= 8192:
        raise ValueError("Choose a full fieldprobe sample within its buffer")
    layers = [None] * len(paths)
    skipped = [set() for _ in paths]
    samples = [[] for _ in paths]
    observed = set()
    saved = set()
    late = [0] * len(paths)
    streak = [0] * len(paths)
    streams = [zip(series(p, ""), series(p, ".frames"), strict=True) for p in paths]
    n = 0
    for group in zip(*streams, strict=True):
        baseline, ordinary = group[0]
        for j, (probe, frame) in enumerate(group):
            where = f"{paths[j]} frame {n}"
            if not n:
                layer = layers[j] = probe["omit"]
                if layer != "all":
                    if not j or layer not in LAYERS:
                        raise ValueError(f"Invalid control or omitted layer at {where}")
                    skipped[j] = DRAW | LAYERS[layer] | {layer + "_vertices"}
            agree(baseline, probe, skipped[j], where)
            agree(ordinary, frame, skipped[j], where)
            if any(frame[key] != probe[key] for key in ("frame", "area", "page")) or int(frame["frame"]) != n:
                raise ValueError(f"Unmatched simulation at {where}")
            if int(probe["party_vertices"]) != 3 * int(frame["party_tris"]):
                raise ValueError(f"Companion counters disagree at {where}")
            if probe["omit"] != layers[j] or (layers[j] != "all" and int(probe[layers[j] + "_vertices"])):
                raise ValueError(f"Layer still present or changed at {where}")
            if bool(float(frame["save_ms"])) != bool(float(ordinary["save_ms"])):
                raise ValueError(f"Save differs at {where}")
            if float(frame["save_ms"]):
                saved.add(n)
            play = frame["phase"] == "play" and int(frame["area"]) == area
            streak[j] = streak[j] + 1 if play and float(frame["ms"]) >= 30 else 0
            late[j] = max(late[j], streak[j])
            if play:
                if not j:
                    observed.update(k for k in LAYERS if int(probe[k + "_vertices"]) > 0)
                samples[j].append((float(frame["ms"]), float(frame["draw"]), int(probe["moving_tris"])))
        n += 1
    if n != frames or not samples[0]:
        raise ValueError(f"Expected {frames} frames with play in area {area}, got {n}")
    saves, tick, events_seen = 0, -1, set()
    for events in zip(*(series(p, ".saves") for p in paths), strict=True):
        if int(events[0]["tick"]) <= tick:
            raise ValueError("Invalid order of save events")
        tick = int(events[0]["tick"])
        events_seen.add(tick // 2)
        for path, event in zip(paths, events):
            agree(events[0], event, set(), f"{path} save {saves}")
            if event["durable"] != "1" or int(event["frame"]) != tick // 2:
                raise ValueError(f"Invalid save at {path} request {saves}")
        saves += 1
    if saved != events_seen:
        raise ValueError("Save events do not match frame log")
    absent = set(layers) - {"all"} - observed
    if absent:
        raise ValueError(f"Unused comparison layers in selected play {sorted(absent)}")
    print(f"{n} matched frames, {saves} matched durable events, {len(samples[0])} selected play frames")
    print("omitted,play/s,median,p95,p99,max,>=30,>=60,>=100,streak,median_draw,mean_moving_tris")
    for layer, games, longest in zip(layers, samples, late):
        times, draws, moving = zip(*games)
        times = sorted(times)
        count = len(times)
        print(layer, round(1000 / statistics.mean(times), 2), statistics.median(times),
              times[math.ceil(.95 * count) - 1], times[math.ceil(.99 * count) - 1], times[-1],
              *(sum(t >= limit for t in times) for limit in (30, 60, 100)), longest,
              statistics.median(draws), round(statistics.mean(moving)), sep=",")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--frames", type=int, required=True)
    cli.add_argument("--area", type=int, required=True)
    cli.add_argument("prefixes", type=Path, nargs="+")
    args = cli.parse_args()
    compare(args.prefixes, args.frames, args.area)
