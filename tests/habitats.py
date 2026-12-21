"""Exercise stable order and reject malformed wildlife before a cross build."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from habitats import compile_habitats, unique

source=json.loads(Path("content/habitats.json").read_text(),object_pairs_hook=unique)
baked=Path("build/habitats.inc").read_text()
assert compile_habitats(source)==baked
source["dens"].reverse()
source["flowers"].reverse()
assert compile_habitats(source)==baked
for damage in (
    lambda d:d.update(version=4),
    lambda d:d["flowers"].append(d["flowers"][0]),
    lambda d:d["flowers"][0].__setitem__(2,"MEADOW"),
    lambda d:d["flowers"][1].__setitem__(3,-9999),
    lambda d:d["flowers"][0].__setitem__(5,"WILLOWS_DISTRICT"),
    lambda d:d["flowers"][0].__setitem__(0,0),
    lambda d:d["dens"][0].__setitem__(6,"OUTLAND"),
    lambda d:d["dens"][0].__setitem__(6,"BELL_STREAM"),
    lambda d:d["dens"].append(d["dens"][2]),
    lambda d:d["dens"][0].__setitem__(1,"HOME"),
    lambda d:d["dens"][1].__setitem__(2,"UNICORN"),
    lambda d:d["dens"][2].__setitem__(3,float("nan")),
    lambda d:d["dens"][3].__setitem__(4,-735),
    lambda d:d["dens"][4].__setitem__(5,5.3),
    lambda d:d.update(dens=[[key,"FIELD" if k=="WIND_FAWN" else a,k,x,z,s,"GOLDEN_DISTRICT" if k=="WIND_FAWN" else loc]
                             for key,a,k,x,z,s,loc in d["dens"]]),
    lambda d:d.update(dens=[h for h in d["dens"] if h[2]!="LOCKET_OWL"]),
    lambda d:d["dens"].extend([[i+400,"FIELD","MEADOW_HARE",i*2,0,.9,"BRINDLEWICK_LANES"] for i in range(18)]),
):
    invalid=deepcopy(source)
    damage(invalid)
    try:
        compile_habitats(invalid)
    except ValueError:
        continue
    raise AssertionError(invalid)
print("PASS habitat page compilation, order independence and seventeen rejected inputs")
