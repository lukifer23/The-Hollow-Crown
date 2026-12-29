"""Compare complete packaged --save-times traces, including repeated sessions.

python3 tools/save_compare.py --run NAME frames.csv saves.csv --run NAME2 ... ...
Gzip inputs work too. Verify executable, recording, initial state, settings and
expected frame count independently. Matching save shapes cannot prove identity.
"""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
import math
from pathlib import Path
from statistics import median

from save_report import analyze

EVENT = "frame tick page area trigger revision bytes durable".split()
SCENE = "frame phase area width".split()
LIMITS = (30, 50, 60, 100, 150, 200)
STAGES = ("total input_to_swap read encode create write file_sync close rename dir_sync").split()


def distribution(values):
    """Median and nearest ranks, only where we have at least one sample in the tail."""
    x = sorted(values)
    n = len(x)
    if not n:
        raise ValueError("Empty sample")
    result = dict(count=n, low=x[0], median=median(x), high=x[-1])
    for label, denominator in (("p90", 10), ("p95", 20), ("p99", 100), ("p999", 1000)):
        result[label] = x[n - n // denominator - 1] if n >= denominator else None
    result["over"] = tuple(sum(v > t for v in x) for t in LIMITS)
    return result


class Session:
    def __init__(self, name, frames, events):
        self.name = name
        self.times = defaultdict(list)
        self.events = []
        self.saving = {}
        self.frame_count = 0
        self.phases = Counter()
        self._scene = sha256()
        self._timing = sha256()
        analyze(frames, events, on_request=self._request, on_frame=self._frame, quiet=True)
        self.path = self._scene.digest()
        self.timing = self._timing.digest()

    def _request(self, row):
        if not all(row.get(k) for k in EVENT) or row.get("durable") != "1":
            raise ValueError("Require the packaged game's durable save log")
        key = tuple(row[k] for k in EVENT)
        self.events.append(key)
        for k in STAGES:
            self.times[k].append(float(row[k + "_ms"]))
        self.saving.setdefault(int(key[0]), []).append(row)
        self._timing.update(repr(tuple(row[k + "_ms"] for k in STAGES)).encode())

    def _frame(self, row):
        phase = row["phase"]
        ms = float(row["ms"])
        self.frame_count += 1
        self.phases[phase] += 1
        self._scene.update(repr(tuple(row[k] for k in SCENE)).encode())
        self._timing.update(repr((ms, float(row["save_ms"]))).encode())
        events = self.saving.get(int(row["frame"]))
        if not events:
            return
        for request in events:
            for field in ("phase", "ms", "save_ms", "stream_kib", "stream_ms", "map_cpu_ms", "upload_ms"):
                request[field] = row[field]
            self.times[phase + " request"].append(float(request["total_ms"]))
        for k in ("ms", "save_ms", "stream_ms", "map_cpu_ms", "upload_ms"):
            value = float(row[k])
            if not math.isfinite(value) or value < 0:
                raise ValueError("Invalid frame timing " + k)
            self.times["saving frame" if k == "ms" else k].append(value)
        self.times[phase + " saving frame"].append(ms)

    def outliers(self, threshold=30):
        for events in self.saving.values():
            for row in events:
                if float(row["total_ms"]) > threshold or float(row["save_ms"]) > threshold:
                    yield row


def match(runs):
    if len(runs) < 2 or len({run.name for run in runs}) != len(runs):
        raise ValueError("Use two or more distinct session names")
    if len({run.timing for run in runs}) != len(runs):
        raise ValueError("Duplicate timing evidence")
    base = runs[0]
    for other in runs[1:]:
        if other.events != base.events:
            raise ValueError("Different save requests in " + other.name)
        if other.path != base.path:
            raise ValueError("Different frames, phases, areas or widths in " + other.name)


def show(run):
    sizes = [int(k[6]) for k in run.events]
    frames = len(run.saving)
    print(f"{run.name}   {run.frame_count} frames   {len(sizes)} durable requests in {frames} frames"
          f"   {min(sizes)}..{max(sizes)} bytes   {dict(run.phases)}")
    print("ms                       n      min   median      p90      p95      p99    p99.9      max    over",
          *LIMITS)
    for metric, sample in run.times.items():
        result = distribution(sample)
        columns = (result[k] for k in ("low", "median", "p90", "p95", "p99", "p999", "high"))
        print(f"{metric:21} {len(sample):5}", " ".join("       -" if v is None else f"{v:8.3f}"
                                                     for v in columns), "  ", *result["over"])
    for event in run.outliers():
        print("Slow save", *(f"{k}={v}" for k, v in event.items()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", nargs=3, action="append", required=True,
                        metavar=("NAME", "FRAMES", "REQUESTS"))
    sessions = [Session(k, Path(f), Path(r)) for k, f, r in parser.parse_args().run]
    match(sessions)
    for session in sessions:
        show(session)
