"""Share full 480-wide playbacks within one run of the graphics suite.

A successful replay can supply checks of the image, geometry budget and
visibility at once. The uncropped reference scene always gets its own
executable. No screenshots or successful results survive the process.
"""
from pathlib import Path
import re
import time

from fresh import fresh
import visibility
from motion import Motion
import weight
import tour


def roster():
    names = ["adventure", *Path("tests/routes.txt").read_text().splitlines(), "visor"]
    if len(set(names)) != len(names) or any(not re.fullmatch("[a-z][a-z0-9]*", n) for n in names):
        raise ValueError("Invalid or duplicate replay name")
    missing = (visibility.views.keys() | {p.stem for p in weight.routes}) - set(names)
    if missing:
        raise ValueError(f"Missing replay for {missing}")
    return names


def count_frames(path, frames):
    # As in replays.sh, one header and one complete row per presentation.
    with path.open("rb") as stream:
        lines = sum(block.count(b"\n") for block in iter(lambda: stream.read(1024 * 1024), b""))
        if not stream.tell():
            raise ValueError("Empty presentation log")
        stream.seek(-1, 2)
        complete = stream.read(1) == b"\n"
    if frames <= 0 or not complete or lines != frames + 1:
        raise ValueError(f"Expected {frames} presentations, got {lines - 1}")


def paths(name):
    index = "points" if name == "adventure" else name + "-points"
    return f"build/{name}.txt", f"build/{index}.txt"


class Presentation:
    def __init__(self, joints=False):
        fresh("build/crown", "build/fullview")
        self.names = roster()
        self.motion = Motion(self.names) if joints else None
        self.done = {}
        self.shared = 0
        self.galleries = set()

    def capture(self, names=(), width=480, binary="build/crown", route="build/adventure.txt",
                index="build/points.txt", verify=False, metrics=None, save_times=None):
        name = Path(route).stem
        if verify and binary == "build/crown" and (route, index) == paths(name):
            key = (name, width)
            if key in self.galleries:
                raise ValueError(f"Combine the two {width}-wide galleries for {name}")
            self.galleries.add(key)
            if width == 480:
                return self.play(name, names, metrics, save_times)
            if self.motion is not None:
                raise ValueError(f"Unexpected Tekko gallery width {width} on {name}")
        return tour.capture(names, width, binary, route, index, verify, metrics, save_times)

    def play(self, name, shots=None, metrics=None, save_times=None):
        if name in self.done or name not in self.names:
            raise ValueError(f"Unexpected replay {name}")
        route, index = paths(name)
        points = tour.markers(index)
        # Empty selection in a gallery means all its named moments. None
        # means that this route only needs replay and any visibility views.
        requested = () if shots is None else (shots or list(points))
        views = (visibility.views[name] or list(points)) if name in visibility.views else ()
        names = list(dict.fromkeys([*requested, *views]))
        if len(names) > 512 or (name in visibility.views and not views):
            raise ValueError(f"Invalid snapshot count for {name}")
        started = time.monotonic()
        frames = 0
        weigh = Path(route) in weight.routes

        def inspect(path, count):
            nonlocal frames
            count_frames(path, count)
            if weigh and weight.overweight(Path(route), path):
                raise AssertionError(f"Over budget in {name}")
            frames = count

        # The observer wraps the same draw calls. The full-scene
        # reference, custom inputs and preset sweeps still run separately.
        def joints(output, count):
            self.motion.record(name, output, count)

        images = tour.replay(names, points, 480, "build/jerks" if self.motion else "build/crown",
                             route, True, metrics, save_times, inspect, joints if self.motion else None)
        if not frames or images.keys() != set(names):
            raise ValueError(f"Incomplete replay of {name}")
        if views:
            visibility.compare_full(name, visibility.views[name], {v: images[v] for v in views})
        self.done[name] = frames
        self.shared += frames * (int(shots is not None) + int(weigh))
        print(f"Presented {name} in {time.monotonic() - started:.2f}s", flush=True)
        return {n: images[n] for n in requested}

    def finish(self):
        for name in self.names:
            if name not in self.done:
                self.play(name)
        if self.motion is not None:
            self.motion.finish()
            if self.motion.frames != sum(self.done.values()):
                raise ValueError("Motion and picture counts differ")
            self.shared += self.motion.frames
        for name in self.names:
            print(f"PASS {name}  {self.done[name]} frames")
        print(f"PASS {sum(self.done.values())} replay frames, {self.shared} repeated frames avoided")
