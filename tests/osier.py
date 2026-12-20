"""Reject broken investigation leads, views and traveling markets."""
from copy import deepcopy
from pathlib import Path
import json
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from osier import compile_survey, unique

source=json.loads(Path("content/osier.json").read_text(), object_pairs_hook=unique)
valley=json.loads(Path("content/hearthvale.json").read_text(), object_pairs_hook=unique)
assert "\n".join(compile_survey(source,valley))+"\n" == Path("build/osier.inc").read_text()
for change in (
    lambda d:d.update(schema=2),
    lambda d:d["clues"].pop(0),
    lambda d:d["clues"].append(d["clues"][0]),
    lambda d:d["clues"][3].__setitem__(1,"name"),
    lambda d:d["clues"][2].__setitem__(2," " * 140),
    lambda d:d["bearings"].pop(),
    lambda d:d["bearings"][1].__setitem__(1,"GOLDEN_MILL"),
    lambda d:d["bearings"][2].__setitem__(0,2),
    lambda d:d["bearings"][0].__setitem__(1,"GLASS_BALCONY"),
    lambda d:d["lanes"].__setitem__(1,"phantom_road"),
    lambda d:d["market"][1].__setitem__(0,32),
    lambda d:d["market"][4].__setitem__(2,54),
    lambda d:d["market"][5].__setitem__(0,42),
    lambda d:d["market"][-1].__setitem__(0,88)
):
    case=deepcopy(source)
    change(case)
    try:
        compile_survey(case,valley)
    except ValueError:
        continue
    raise AssertionError(case)
print("PASS survey compiler and malformed clues, bearings and deliveries")
