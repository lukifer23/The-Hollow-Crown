"""Bad rail geometry must fail here, before an unreachable gate ships."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from region import SOURCE, validate

field=json.loads(SOURCE.read_text())
validate(field)
for damage in (
    [],                              # omitted all runs
    [[69, -57, 0, 0, 4]],            # zero length
    [[69, -57, 1.8, 0, -2]],         # negative count
    [[69, -57, 1.8, 0, 3.1]],        # fractional count
    [[69, -57, 1.8, 0, 14]],         # run wider than the visibility budget
    [[91, -54, 2, 0, 1]],            # the old cart track
    [[68, -78, 2, 0, 2]],            # barley barn
    [[67, -53, 2, 0, 2],[67, -54, 2, 0, 2]], # inaccessible alley
    [[220, -88, 2, 0, 3]],           # ends beyond the rim
    [[70, -52, float("nan"), 0, 2]], # nonfinite step
):
    doc=deepcopy(field)
    doc["rails"]=damage
    try:
        validate(doc)
    except ValueError:
        continue
    raise AssertionError(damage)
print("PASS split rail authoring and ten rejected layouts")
