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
def trips(data, site):
    return next(r["departures"] for r in data["days"] if r["site"] == site)


for invalid in (
    lambda d: next(w for w in d["days"] if w["site"] == "PIP")["shelter"][0].__setitem__(0,"07:00"),
    lambda d: next(w for w in d["days"] if w["site"] == "PIP")["shelter"][0].__setitem__(1,"yard"),
    lambda d: next(w for w in d["days"] if w["site"] == "INNKEEPER")["shelter"][1].__setitem__(1,"porch"),
    lambda d: trips(d,"KIT")[3].__setitem__(0,"12:29"),
    lambda d: trips(d,"TANSY")[3].__setitem__(0,"11:52"),
    lambda d: trips(d,"JOSS")[3].__setitem__(0,"10:25"),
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
        raise AssertionError(f"Accepted invalid schedule at line {invalid.__code__.co_firstlineno}")

try:
    json.loads('{"days": [], "days": []}', object_pairs_hook=unique)
except ValueError:
    pass
else:
    raise AssertionError("Duplicate keys were accepted")
print("PASS Village, coast and Bellbough itineraries and 18 rejected inputs")
