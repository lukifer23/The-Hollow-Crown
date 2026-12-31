"""Fourteen people live here for a while, and every old game is taken up again.

lives.py [SEED [HOURS [MINUTES]]]    hours for everyone new, minutes for each old game

Nobody may end up inside a wall, unable to leave a page, or with a game that
won't save or load. Being lost is reported and doesn't fail. In the Starless
Isles you jump from rock to rock, and the needle can only point.
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

# Nothing in it draws, so make rightly leaves it alone after a change to the pictures
fresh("build/lives", folders=("src/game", "src/platform", "src/audio"))
seed, hours, minutes = (list(map(int, sys.argv[1:])) + [2, 2, 5][len(sys.argv) - 1:])[:3]
games = sorted(map(str, Path("tests/fixtures").glob("*.hex")))
assert len(games) >= 107
with tempfile.TemporaryDirectory() as new, tempfile.TemporaryDirectory() as old:
    runs = [subprocess.Popen(["build/lives", folder, str(seed), *rest], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            for folder, rest in ((new, [str(hours)]), (old, [str(minutes), *games]))]
    said = [run.communicate()[0] for run in runs]
lives = []
for run, text, want in zip(runs, said, (14, len(games))):
    assert run.returncode == 0, text[-900:]
    found = re.findall(r"^life .*: ([\d.]+) h, (\d+) places, (\d+) stories finished, .* ([\d.]+) km, (\d+) of (\d+) walks arrived, (\d+) lost, "
                       r"(\d+) fights, (\d+) rides, (\d+) sittings, (\d+) refused$", text, re.M)
    skipped = text.count("not a whole game")
    assert len(found) + skipped == want and skipped <= 3, (len(found), skipped, want)
    lives += found
    if want == 14:
        assert all(int(f[1]) > 4 for f in found), "Somebody never went anywhere"
        print(re.sub(r"^(?!life).*\n", "", text, flags=re.M), end="")
    for line in re.findall(r"^lost .*", text, re.M):
        print(line[:150])
total = [sum(float(f[k]) for f in lives) for k in range(11)]
assert total[10] > 14, "Too few refused saves to say anything"
print(f"PASS {len(lives)} lives, {total[0]:.0f} hours, {total[3]:.0f} km, {total[9]:.0f} times put down, {total[10]:.0f} saves refused, {total[6]:.0f} lost")
