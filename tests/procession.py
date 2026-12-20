"""The post shares road geometry with the painted lanes."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from procession import compile_walk
from routines import unique

src, region = [json.loads(Path(f"content/{name}.json").read_text(), object_pairs_hook=unique)
               for name in ("procession","hearthvale")]
built = compile_walk(src, region)
assert built == Path("build/procession.inc").read_text()
region["roads"].reverse()
region["places"].reverse()
assert built == compile_walk(src, region)
for change in (
    lambda s,r: s.update(schema=2),
    lambda s,r: s["legs"].pop(),
    lambda s,r: s["legs"][0].update(to="OSIER"),
    lambda s,r: s["legs"][1]["path"].pop(0),
    lambda s,r: s["legs"][0]["path"].insert(2, ["missing", 0, 3]),
    lambda s,r: s["legs"][0]["path"].insert(2, ["south_lane", -1, 1]),
    lambda s,r: s["legs"][0]["path"].insert(2, ["south_lane", 1, 1]),
    lambda s,r: s["legs"][0]["path"].insert(2, ["south_lane", True, 3]),
    lambda s,r: s["legs"][0]["path"].insert(2, [True, 0]),
    lambda s,r: s["legs"][0]["path"].insert(2, [-112.4,-88.6]), # reverses in place
    lambda s,r: s["legs"][0]["path"].insert(2, [114, 22]),
    lambda s,r: s["legs"][1]["path"].append([7,-197]),
    lambda s,r: s["legs"][1]["path"].insert(1, [float("nan"), 6]),
    lambda s,r: r["roads"].append(r["roads"][0]),
    lambda s,r: r["places"].append(r["places"][0]),
    lambda s,r: r["places"].clear(),
):
    a,b = deepcopy(src),deepcopy(region)
    change(a,b)
    try:
        compile_walk(a,b)
    except ValueError:
        continue
    raise AssertionError(a)
print("PASS stable post geometry, shared lanes, stop clearance, branch continuity and sharp turns")
