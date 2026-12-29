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
_places = re.findall(r"\[([A-Z_]+)\] = \{\"[^\"]+\", [\w.]+, [\w.]+, (?:true|false)\}", Path("src/game/sites.c").read_text(), re.M)
_drawn = set(re.findall(r"\bcase ([A-Z_]+):", Path("src/render/plans.c").read_text()))
_named = Path("src/render/plans.c").read_text()
# A symbol or a way out does not supply the description at the right.
# Match complete arms of the room switch. Adjacent case labels can share one.
_sheet = _named.split("void underMap(", 1)[1].split("    switch (p->area) {", 1)[1]
_arms = re.split(r"^        break;", _sheet, flags=re.M)
_described = set()
for _arm in _arms:
    _ids = re.findall(r"^    case (\w+):", _arm, re.M)
    if _ids:
        assert re.search(r"\bline\s*=(?!=)", _arm), ("Missing map description", _ids)
        _described.update(_ids)
assert "DRAGON_HOUSE" in _described
_lost = [r for r in _rooms if r not in _drawn and r != "VAULT" and f"area == {r}" not in _named]
assert not _lost and len(_rooms) > 40, _lost
# And it isn't any good unless the page opens. Everywhere that isn't open country has to be on one
_mapped = set(re.findall(r"\bcase ([A-Z_]+):", _named[_named.index("void underMap("):])) | set(re.findall(r"area == ([A-Z_]+)", _named[_named.index("void underMap("):]))
_open = set(re.findall(r"^    F\(([A-Z_]+),", Path("src/game/country.h").read_text(), re.M))
_lost = [r for r in _places if r not in _open | {"KITE_SEA", "TRAINING", "HOME", "INN", "VAULT"} and r not in _mapped]
assert "FIELD" in _places and not _lost and len(_places) > 60 and len(_open) == 7, (_lost, len(_places), _open)
assert "else if (ownMap(g->p.area))\n        underMap(g);" in Path("src/render/journal.c").read_text()
print(f"PASS {len(_places)} places, and each one opens at the right page")
print(f"PASS {len(_rooms)} rooms each have their own map")
