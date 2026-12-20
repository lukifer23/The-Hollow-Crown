"""Boat preferences bind to the published pupil slots in the profile."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from classroll import compile_roll

src = json.loads(Path("content/osier-class.json").read_text())
built = compile_roll(src)
assert built == Path("build/classroll.inc").read_text()
src["roll"].reverse()
src["window"]["rings"].reverse()
assert built == compile_roll(src)
for change in (
    lambda s: s.update(version=3),
    lambda s: s["window"].update(source=3),
    lambda s: s["window"]["rings"].pop(),
    lambda s: s["window"]["rings"][1].update(bend=0),
    lambda s: s["window"]["rings"][1].update(slot=0),
    lambda s: s["window"]["rings"][1].update(name=""),
    lambda s: s["window"]["rings"][1].update(color="gold"),
    lambda s: s["roll"].pop(),
    lambda s: s["roll"].append(s["roll"][2]),
    lambda s: s["roll"][1].update(slot=7),
    lambda s: s["roll"][1].update(name="Nell"),
    lambda s: s["roll"][1].update(fold="fish"),
    lambda s: s["roll"][1].update(wish="x"*49),
    lambda s: s["roll"][1].update(wish="torn\npage"),
):
    bad = deepcopy(src)
    change(bad)
    try:
        compile_roll(bad)
    except ValueError:
        continue
    raise AssertionError(bad)
print("PASS reordered class register, stable IDs, sail shapes, text and connected glass rings")
