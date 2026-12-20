"""Reject bad Brindlewick content before building a target binary."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from routines import compile_routines, unique

source = json.loads(Path("content/brindlewick.json").read_text(), object_pairs_hook=unique)
assert compile_routines(source) == Path("build/routines.inc").read_text()
for invalid in (
    lambda d: d["days"][-1]["departures"][3].__setitem__(0,"12:29"),
    lambda d: d["days"].append(d["days"][0]),
    lambda d: d.update(schema=2),
    lambda d: d["days"][0].update(site="GHOST"),
    lambda d: d["days"][0].update(speed=90),
    lambda d: d["days"][0]["departures"][1].__setitem__(0, "25:09"),
    lambda d: d["days"][0]["departures"][1].__setitem__(0, "07:34"),
    lambda d: d["days"][0]["departures"][1].__setitem__(1, "nowhere"),
    lambda d: d["days"][0]["stations"]["forge"].__setitem__(0, float("nan")),
    lambda d: d["days"][0]["stations"]["forge"].__setitem__(1, 701),
    lambda d: d["days"][0]["departures"][-1].__setitem__(1, "coals"),
    lambda d: d["days"][0]["departures"][-1].__setitem__(0, "05:59"),
):
    case = deepcopy(source)
    invalid(case)
    try:
        compile_routines(case)
    except ValueError:
        pass
    else:
        raise AssertionError(case)

try:
    json.loads('{"days": [], "days": []}', object_pairs_hook=unique)
except ValueError:
    pass
else:
    raise AssertionError("Duplicate keys were accepted")
print("PASS Brindlewick itinerary compilation and 13 rejected inputs")
