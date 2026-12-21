"""Count submitted wildlife in outdoor play frames of benchmark traces."""

import argparse
import csv
from pathlib import Path


class Census:
    def __init__(self, wings):
        self.wings = wings
        self.frames = self.occupied = self.drawn = self.center = self.tris = 0
        self.slots = self.herd = self.budget = 0

    def add(self, row):
        if self.wings:
            n, visible, tris = (int(row[k]) for k in ("insects", "wing_framed", "nectar_tris"))
            slots = n
        else:
            n, visible, tris = (int(row[k]) for k in ("wild_drawn", "wild_framed", "wild_tris"))
            slots = int(row["wild_slots"])
        assert 0 <= visible <= n <= slots and tris >= 0
        self.frames += 1
        self.occupied += visible > 0
        self.drawn += n
        self.center += visible
        self.tris += tris
        self.slots = max(self.slots, slots)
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


def main(files, wings=False):
    weather = {name: Census(wings) for name in ("Day", "Night", "Rain")}
    total = Census(wings)
    peak = "Draw+" if wings else "Slots"
    print(f"Route           Frames {peak}  Drawn  Frame   Any%  Peak    Tris    Max")
    for path in files:
        run = Census(wings)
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
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wings", action="store_true", help="count insects and their host plants")
    parser.add_argument("files", type=Path, nargs="+")
    args = parser.parse_args()
    main(args.files, args.wings)
