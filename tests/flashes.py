"""Play every journey, and look for anything that flashes. See tests/twice.c.

With "2 4", only the second quarter of the journeys, so that several can run at once.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

fresh("build/twice")

BIG = 50  # Pixels of 640 by 480. Less than that is a crease between two leaves
part, parts = map(int, sys.argv[1:3]) if len(sys.argv) > 2 else (0, 1)
names = Path("tests/routes.txt").read_text().split() + ["adventure", "visor"]
failed = looks = 0
for i, name in enumerate(sorted(names)):
    if i % parts != part % parts:
        continue
    trace = Path(f"build/{name}.txt")
    frames = len(trace.read_text().splitlines()) // 2
    with tempfile.TemporaryDirectory() as folder:
        env = dict(os.environ, LOOK=os.environ.get("LOOK", "60"), SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
        run = subprocess.run(["build/twice", "--hidden", "--width", "640", "--bench", folder + "/a.csv", "--trace", str(trace), "--frames", str(frames)],
                             env=env, capture_output=True, text=True)
    assert run.returncode == 0, (name, run.stderr[-600:])
    looks += frames // int(env["LOOK"])
    found = re.findall(r"^\d+ pixels.*\n(?:  .*\n)*", run.stdout, re.M)
    found = [f for f in found if int(f.split()[0]) >= BIG and "only paint" not in f]
    if found:
        failed += 1
        print(f"FAIL {name}\n" + "".join(found[:4]) + "Ask addr2line -f -i -e build/twice about those addresses")
print(f"{'FAIL' if failed else 'PASS'} {looks} looks, {failed} journeys with something flashing")
sys.exit(failed > 0)
