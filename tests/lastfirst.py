"""Leave every story until last, and see that somebody still gets to the point.

A is all that's pressed, so a step that asks for anything else is stuck here.
Each of those is written down below with what it wants. Anything new has to be
fixed, or read and added with a reason.
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

fresh("build/lastfirst", folders=("src/game", "src/platform", "src/audio"))
wants = {
    "Bring a bloom to Len": "a starbloom", "Relight the flood lantern": "two starblooms",
    "Ask Pip for a story": "X", "Ask Vico for a story": "X", "Ask Marn for a story": "X",
    "Ask Orrin for a story": "X", "Ask Talla for a story": "X", "Finish the quilt with Pip": "X",
    "Ask about the low note": "R1", "Ask Talla to help": "R1", "Take the bowl to Marn": "R1", "Ask about the ladle": "R1",
    "Visit the wagon": "R1", "Ask Iris about bedding": "R1", "Ask Len for short wool": "R1", "Take the wool to Iris": "R1",
    "Show Ivi one drawing": "Y", "Two thousand holes": "L1 and a stick",
    "Give the house its voice back": "three pipes set", "Open the way for Rufus": "a wait", "Cover the last cart": "a wait",
    "Walk east to the bell": "a wait", "Walk west to the goose": "a wait", "Sit with the gull": "a wait",
    "Find the star up high": "a jump", "Catch a ball of tea": "a jump", "Put the kettle on": "a wait",
    "Catch the one that giggles": "a chase", "Bring the cloud sheep home": "herding",
    "Go and look at the harbor light": "a climb", "Find the lantern that isn't one": "another lantern",
    "Follow the giggling": "another box", "Listen to both bells at once": "R1", "Choose a signal for the road": "Y",
    "Free the broken die": "R1", "Give the guest a voice": "R1", "Find the lamplighter's fire": "R1"}
# Nobody can sit down at the round table before Letter Forty-Two is finished,
# so these are games that can't exist. See validTable and notices.c.
never = {43}
roads = [str(p) for p in (Path("build") / (q.name[:-11] + ".txt") for q in sorted(Path("build").glob("*-points.txt"))) if p.exists()]
assert len(roads) > 150, "Record the journeys first"
with tempfile.TemporaryDirectory() as room:
    run = subprocess.run(["build/lastfirst", room, *map(lambda p: str(Path(p).resolve()), roads)], capture_output=True, text=True)
assert run.returncode == 0, run.stderr[-600:]
lines = run.stdout.splitlines()
found = [line.split("\t") for line in lines if line.startswith("stuck")]
bad = [f for f in found if f[3] not in wants and int(f[1]) not in never]
for f in bad:
    print(f"FAIL {f[2]}   /   {f[3]}, and all they say is: {f[4]}")
if bad:
    sys.exit(1)
quiet = [line for line in lines if line.startswith(("silent", "noway"))]
assert not quiet, quiet
things, _, places, _ = [int(n) for n in re.findall(r"\d+", lines[-2])]
assert things > 1300 and places > 150, lines[-2]
print(f"PASS all {things:,} things answer to A, and there's a way home from all {places} places")
stories, steps = int(lines[-1].split()[0]), int(lines[-1].split()[4])
assert stories == 93 and steps > 8000, lines[-1]
print(f"PASS {steps:,} steps with {stories} finished stories underneath. {len({f[3] for f in found if int(f[1]) not in never})} want something other than A")
