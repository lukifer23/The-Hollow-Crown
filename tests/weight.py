"""How much each stretch of country asks of the handheld.

On a real Tekko a frame under 30,000 triangles is almost never late. Over
35,000, one in four is. So a busy view in each place has a limit, and a longer
story or a prettier tree has to fit inside it. See docs/VALIDATION.md.
"""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile

from fresh import fresh


LIMITS = {0: ("Hearthvale", 44000), 7: ("Windmere", 40500), 8: ("Bellwater", 32000), 10: ("The White Spine", 30800),
          13: ("Blackroot", 43500), 31: ("Bellbough", 46500), 33: ("The Drowned March", 35500)}
# Whatever moves is built and sent again every frame, so it costs the most.
MOVING = 9700
# A place with less than this to spare needs some made before anything else goes in it.
SPARE = 1000
STILL = 256 * 1024  # Bytes put away for good in any one frame
# The last star, and then the day out, once everybody and their suitcase has come to stay
routes = [Path("build/readyornot.txt"), Path("build/dayout.txt")]


def overweight(trace, out):
    heavy = False
    seen, moving, still = {}, {}, []
    with out.open() as lines:
        for row in csv.DictReader(lines):
            seen.setdefault(int(row["area"]), []).append(int(row["tris"]))
            moving.setdefault(int(row["area"]), []).append(int(row["actor_tris"]))
            still.append(int(row["still_bytes"]))
    print(trace.stem)
    for area, (name, limit) in LIMITS.items():
        counts = sorted(seen[area])
        assert len(counts) > 500, name
        busy = counts[len(counts) * 95 // 100]
        heavy |= busy > limit - SPARE
        print(f"{'FAIL' if busy > limit - SPARE else 'PASS'} {name}: {busy:,} triangles in a busy view, {limit:,} allowed, {limit - busy:,} to spare")
        count = sorted(moving[area])[len(counts) * 95 // 100]
        heavy |= count > MOVING
        print(f"{'FAIL' if count > MOVING else 'PASS'} {name}: {count:,} of them moving, {MOVING:,} allowed")
    # The tent and the garden beds are sent once and kept. If they're ever sent
    # over and over, the shelf in stills.c is too small.
    often = sum(b > 0 for b in still)
    bad = max(still) > STILL or often * 50 > len(still) or not often
    print(f"{'FAIL' if bad else 'PASS'} things that stand still were sent in {often} frames of {len(still):,}, {max(still):,} bytes at most")
    heavy |= bad
    return heavy


if __name__ == "__main__":
    fresh("build/crown")
    heavy = False
    for trace in routes:
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder, "run.csv")
            subprocess.run(["build/crown", "--hidden", "--bench", out, "--width", "480", "--trace", trace,
                            "--frames", str(len(trace.read_text().splitlines()) // 2)], check=True, capture_output=True)
            heavy |= overweight(trace, out)
    sys.exit(heavy)
