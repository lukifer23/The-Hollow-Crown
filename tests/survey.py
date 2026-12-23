"""Reject mixed sheets and impassable southern tracks before baking."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
import bellcut
from region import SOURCE, validate

field = json.loads(SOURCE.read_text())
validate(field)
for key, index, value in (
    ("salt_run", None, "quiet"),
    ("wick_lane", 1, [-4,-385]),    # rise of five metres in one step
    ("winch_path", 3, [-140,-280]), # over the lip
    ("pipe_road", -1, None),         # out of sync with baked grades
    ("LAMP_HOUSE", 4, -136),        # wrong sheet
    ("laurel_stair", 3, [282,78]),
    ("ox_cart", -1, None),
    ("HOUR_TABLE", 3, 247),
    ("BELL_RUNNER", 0, 56),         # overflow
    ("BELL_CUT", 0, 24.0),          # not a stable integer
    ("SALT_GATE", 0, 25),
    ("PASS_BOWL",4,-470),
    ("LAMP_LOFT",3,180),
    ("salt_stitch",2,[-48,-737]),           # duplicate
):
    wrong = deepcopy(field)
    if key.islower():
        road = next(r for r in wrong["roads"] if r[0] == key)
        if index is None:
            road[0] = value
        elif value is None:
            road[2].pop(index)
        else:
            road[2][index] = value
    else:
        place = next(p for p in wrong["places"] if p[1] == key)
        place[index] = value
    try:
        validate(wrong)
    except ValueError:
        continue
    raise AssertionError(key)

pages = list(bellcut.pages())
assert len(pages) == len(set(pages)) == 448
assert pages[255] == (7,7) and pages[256] == (-4,-16)
assert pages[319] == (3,-9) and pages[320] == (-4,-24)
assert pages[383] == (3,-17) and (-5,-9) not in pages and (-5,-24) not in pages
assert pages[384] == (8,-6) and pages[-1] == (15,1) and (8,2) not in pages
print("PASS four survey sheets, graded lanes and fourteen invalid edits")

# Every room with a sheet of its own says something of its own on it. A new
# one that's forgotten here would borrow the brass vault's.
import re
from pathlib import Path
_rooms = re.findall(r"\[([A-Z_]+)\] = \{\"[^\"]+\", [\d.]+f?, [\d.]+f?, true\}", Path("src/game/sites.c").read_text())
_drawn = set(re.findall(r"\bcase ([A-Z_]+):", Path("src/render/plans.c").read_text()))
_named = Path("src/render/plans.c").read_text()
_lost = [r for r in _rooms if r not in _drawn and r != "VAULT" and f"area == {r}" not in _named]
assert not _lost and len(_rooms) > 40, _lost
print(f"PASS {len(_rooms)} rooms each have their own map")
