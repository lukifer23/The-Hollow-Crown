#!/usr/bin/env python3
"""Find what hides the traveler from the camera.

  tools/lens.py build/lens SEED SPOTS          Count hidden views everywhere.
  tools/lens.py build/lens SEED SPOTS --check  Fail if there are too many.
  tools/lens.py build/lens SEED SPOTS --learn  Add what was found to src/game/lensposts.h.

A learned square only counts for the spots it was learned from until another
seed agrees. Always finish on a seed that hasn't been learned."""
import collections
import os
import pathlib
import re
import subprocess
import sys
import tempfile

TABLE = pathlib.Path(__file__).parent.parent / "src/game/lensposts.h"
PARTS = int(os.environ.get("JOBS", 4))
# In a thousand. At 1.110 an unseen seed had 1.6 hidden and 102 too close.
HIDDEN, CLOSE = 3, 107


said = []  # About the ruins, and how far you can see in each room


def sweep(probe, seed, spots):
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy",
               SEED=str(seed), SPOTS=str(spots), PARTS=str(PARTS),
               LEARN=str(int("--learn" in sys.argv)))
    found, places = [], {}
    said.clear()
    with tempfile.TemporaryDirectory() as home:
        jobs = [subprocess.Popen(
            [os.path.abspath(probe), "--hidden", "--width", "640", "--bench", f"{home}/{i}", "--frames", "10"],
            env=dict(env, PART=str(i)), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
            for i in range(PARTS)]
        for job in jobs:
            for line in job.communicate()[0].splitlines():
                f = line.split(maxsplit=5) if line.startswith("AREA") else line.split()
                if line.startswith("HID "):
                    found.append((int(f[1]), *map(float, f[2:])))
                elif line.startswith(("LEFT ", "RUINS ", "AIR ")):
                    said.append(line)
                elif line.startswith("AREA "):
                    places[int(f[1])] = (int(f[2]), int(f[3]), int(f[4]), f[5])
            assert job.returncode == 0, f"The sweep stopped early, {job.returncode}"
    return found, places


def posts():
    return {(int(a), int(x), int(z)): int(top)
            for x, z, a, top in re.findall(r"\{(-?\d+), (-?\d+), (\d+), (\d+)\}", TABLE.read_text())}


def learn(found):
    table = posts()
    for area, _, _, _, _, near, x, z, high in found:
        if near < .75:
            continue  # Right at their back. The lens is already as close as it goes.
        at = area, round(x * 2), round(z * 2)
        table[at] = max(table.get(at, 0), min(250, int(high * 10) + 4))
    rows = [f"{{{x}, {z}, {a}, {top}}}," for (a, x, z), top in sorted(table.items())]
    lines = ["    " + " ".join(rows[i:i + 6]) for i in range(0, len(rows), 6)]
    TABLE.write_text("// Found by tools/lens.py. Half metres east and south, area, decimetres high.\n" +
                     "\n".join(lines) + "\n")
    print(len(table), "posts")


if __name__ == "__main__":
    found, places = sweep(sys.argv[1], int(sys.argv[2]), int(sys.argv[3]))
    seen = sum(p[0] for p in places.values())
    # A post that pulls the lens in too far hides them as surely as a pillar. Watch both.
    close = sum(p[2] for p in places.values())
    print(f"{len(found)} hidden and {close} too close of {seen} views in {len(places)} places")
    for area, n in collections.Counter(f[0] for f in found).most_common(8):
        print(f"  {places[area][3]}: {n} of {places[area][0]}")
    if "--check" in sys.argv:
        assert len(places) == 160 and seen > 400 * int(sys.argv[3]), "The sweep missed some places"
        assert len(found) * 1000 <= HIDDEN * seen, "Something hides the traveler too often"
        assert close * 1000 <= CLOSE * seen, "The lens gets too close too often"
        # A room's air has to be as long as the room, or its far wall is black.
        rooms = [line.split(maxsplit=4) for line in said if line.startswith("AIR ")]
        short = [r for r in rooms if int(r[2]) < int(r[3])]
        assert len(rooms) >= 90 and not short, (len(rooms), short)
        left, = [line.split() for line in said if line.startswith("RUINS ")]
        assert int(left[1]) >= 130 and left[2] == "0", [line for line in said if line.startswith("LEFT ")]
        print("PASS", len(rooms), "rooms seen from end to end,", left[1], "pieces left in ruins, all clear of doors and pillars")
        print("PASS the traveler stays in view")
    if "--learn" in sys.argv:
        learn(found)
