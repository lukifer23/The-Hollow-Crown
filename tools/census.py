"""Count submitted wildlife in outdoor play frames of benchmark traces."""

import csv
import sys
from pathlib import Path


class Census:
    def __init__(self):
        self.frames = self.occupied = self.drawn = self.center = self.tris = 0
        self.slots = self.herd = self.budget = 0

    def add(self, row):
        n, visible, tris = (int(row[k]) for k in ("wild_drawn", "wild_framed", "wild_tris"))
        assert 0 <= visible <= n <= int(row["wild_slots"]) and tris >= 0
        self.frames += 1
        self.occupied += visible > 0
        self.drawn += n
        self.center += visible
        self.tris += tris
        self.slots = max(self.slots, int(row["wild_slots"]))
        self.herd = max(self.herd, visible)
        self.budget = max(self.budget, tris)

    def report(self, label):
        n = self.frames
        if n:
            print(
                f"{label:14} {n:7} {self.slots:5} {self.drawn / n:6.3f} "
                f"{self.center / n:6.3f} {100 * self.occupied / n:6.2f} {self.herd:5} "
                f"{self.tris / n:7.1f} {self.budget:6}"
            )


def main(files):
    weather = {name: Census() for name in ("Day", "Night", "Rain")}
    total = Census()
    print("Route           Frames Slots  Drawn  Frame   Any%  Peak    Tris    Max")
    for path in files:
        run = Census()
        with path.open() as stream:
            for row in csv.DictReader(stream):
                if row["phase"] != "play" or row["outdoors"] != "1":
                    continue
                for group in (run, total):
                    group.add(row)
                weather["Day" if 360 <= int(row["minute"]) < 1080 else "Night"].add(row)
                if float(row["rain"]) > 0.25:
                    weather["Rain"].add(row)
        run.report(path.stem.split("-")[-1])
    if not total.frames:
        raise SystemExit("No outdoor play frames")
    for name, group in weather.items():
        group.report(name)
    total.report("Combined")


if __name__ == "__main__":
    main(list(map(Path, sys.argv[1:])))
