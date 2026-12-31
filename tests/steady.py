"""Walk a few whole journeys and see whether the view jumps, or anybody skates.

See tests/steady.c. A planted foot should stay where it was put. Before
1.120 the view jumped over a meter 229 times on these walks and townspeople's
feet slid three quarters of the way.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

ROUTES = ["lamp", "adventure", "hunt", "midwinter", "neighbors", "saltwake", "yard", "thirdcup", "march"]
PEOPLE = {"townField", "townDistant", "residentsNear"}
fresh("build/steady")
symbols = subprocess.run(["nm", "--defined-only", "build/steady"], capture_output=True, text=True, check=True).stdout
names = {int(a, 16): name for a, _, name in (line.split() for line in symbols.splitlines() if len(line.split()) == 3)}
watched = far = 0
gaits = {}
for route in sys.argv[1:] or ROUTES:
    trace = Path(f"build/{route}.txt")
    frames = trace.read_bytes().count(b"\n") // 2
    with tempfile.TemporaryDirectory() as folder:
        run = subprocess.run(["build/steady", "--hidden", "--width", "480", "--bench", folder + "/a.csv", "--trace", str(trace), "--frames", str(frames)],
                             env=dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy"), capture_output=True, text=True)
    assert run.returncode == 0, (route, run.stderr[-600:])
    report, = re.findall(r"^steady \d+ ticks, (\d+) watched, \d+ lurches \d+ (\d+) \d+, \d+ inside something$", run.stdout, re.M)
    watched += int(report[0])
    far += int(report[1])
    for model, who, walked, slid in re.findall(r"^gait (\w+) (\w+) steps \d+ floating \d+ walked ([\d.]+) slid ([\d.]+) ", run.stdout, re.M):
        if names[int(model, 16)] in PEOPLE:
            total = gaits.setdefault(who, [0, 0])
            total[0] += float(walked)
            total[1] += float(slid)
assert watched > 50000 and gaits["you"][0] > 5000 and gaits["them"][0] > 80, (watched, gaits)
for who, (walked, slid) in gaits.items():
    print(f"{who}: walked {walked:.0f} m, planted feet slid {100 * slid / walked:.1f}%")
    assert slid < .15 * walked, who
assert far * 1000 < watched, f"{far} jumps of more than a meter in {watched} ticks"
print(f"PASS steady views, {far} jumps of more than a meter in {watched:,} ticks")
