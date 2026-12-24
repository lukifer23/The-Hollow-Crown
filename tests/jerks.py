"""Follow everything with joints through every journey, and look for anything
that's in one place and then another. See tests/jerks.c.

With "2 4", only the second quarter of the journeys, so that several can run at once.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

fresh("build/jerks")
part, parts = map(int, sys.argv[1:3]) if len(sys.argv) > 2 else (0, 1)
names = sorted(Path("tests/routes.txt").read_text().split() + ["adventure", "visor"])
models = {int(a, 16): name for a, kind, name in (line.split() for line in subprocess.run(
    ["nm", "--defined-only", "build/jerks"], capture_output=True, text=True, check=True).stdout.splitlines() if len(line.split()) == 3)
    if kind in "rRdD"}
# A hammer, a fistful of reins and a wave are all meant to be quick
HANDS = {"fistLeft", "fistRight", "openPalm", "pointFinger"}
followed, leaps = 0, {}
for i, name in enumerate(names):
    if i % parts != part % parts:
        continue
    trace = Path(f"build/{name}.txt")
    frames = len(trace.read_text().splitlines()) // 2
    with tempfile.TemporaryDirectory() as folder:
        run = subprocess.run(["build/jerks", "--hidden", "--width", "320", "--bench", folder + "/a.csv", "--trace", str(trace), "--frames", str(frames)],
                             env=dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy"), capture_output=True, text=True)
    assert run.returncode == 0, (name, run.stderr[-600:])
    followed += int(re.search(r"(\d+) followed", run.stdout)[1])
    for at, looks, leapt, rest in re.findall(r"^jerk 0x(\w+) looks (\d+) jumps \d+ leaps (\d+) (.*)", run.stdout, re.M):
        who = models[int(at, 16)]
        if int(leapt) and who not in HANDS:
            leaps.setdefault(who, []).append((int(leapt), name, rest))
assert followed > 5000, "Nothing was followed"
for who, where in sorted(leaps.items()):
    print(f"FAIL {who} {sum(w[0] for w in where)} in {len(where)} journeys, {max(where)[1]} {max(where)[2]}")
bad = len(leaps)
print(f"{'FAIL' if bad else 'PASS'} {followed} movements followed, {bad} creatures that jump about")
sys.exit(bad > 0)
