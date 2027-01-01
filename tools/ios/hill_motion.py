"""Keep the title skyline ready on the walk away from the bell and back."""
import csv
import sys
from pathlib import Path

from motion import compare


def check(path, hz):
    with (path / "frames.csv").open() as source:
        frames = list(csv.DictReader(source))
    hill = [r for r in frames if r["page"] == "0"]
    if (len(hill) != 3 * hz or frames[0]["page"] != "2" or frames[-1]["page"] != "2"
            or int(hill[-1]["frame"]) - int(hill[0]["frame"]) + 1 != len(hill)):
        raise ValueError(f"Missing walk, three-second title or Continue at {hz} Hz")
    if any(int(r["cell_loads"]) or int(r["row_backlog"]) for r in hill):
        raise ValueError(f"A warm hill fetched another close patch or left a missing row at {hz} Hz")
    loads = sum(int(r["row_loads"]) for r in hill)
    if loads > 1 or any(int(r["row_loads"]) for r in hill[1:]):
        raise ValueError(f"The skyline kept loading after the first picture at {hz} Hz")
    if any(not int(r["shadow_triangles"]) or not int(r["horizon"]) for r in hill):
        raise ValueError(f"Missing hill, shadow or panorama at {hz} Hz")
    print(f"PASS {hz} Hz, {len(hill)} title frames, {loads} rows, no extra close patches")


if __name__ == "__main__":
    slow, normal, fast = map(Path, sys.argv[1:])
    if not compare(normal, fast, hz30=slow):
        raise ValueError("Title or Continue changed at a shared tick")
    for directory, rate in zip((slow, normal, fast), (30, 60, 120)):
        check(directory, rate)
