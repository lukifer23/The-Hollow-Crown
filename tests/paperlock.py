"""The compiler must reject invalid or unsolvable edits before a build ships."""
from copy import deepcopy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path('tools').resolve()))
from paperlock import compile_lock

plan = json.loads(Path('content/paper-lock.json').read_text())
text, moves = compile_lock(plan)
assert text == Path('build/paperlock.inc').read_text()
assert moves[0] == 10 and len(moves) == 27 and max(moves.values()) == 10
for edit in (
    lambda s: s.update(schema=3),
    lambda s: s.update(lifts=[1, 6, 5, 10]),
    lambda s: s.update(letter=6),
    lambda s: s['basins'][4].__setitem__(0, 1),
    lambda s: s['basins'][3].__setitem__(1, 'Ford'),
    lambda s: s['basins'][5].__setitem__(1, 'Rush!'),
    lambda s: s['basins'][8].__setitem__(2, 3),
    lambda s: s['basins'].pop(),
    lambda s: s['gates'].append([3, 2]),
    lambda s: s['gates'].append([1, 0]),
    lambda s: s['gates'].append([1, -1]),
    lambda s: s['gates'].remove([10, 11]),
    lambda s: s['gates'].remove([0, 1]),
):
    case = deepcopy(plan)
    edit(case)
    try:
        compile_lock(case)
    except ValueError:
        continue
    raise AssertionError(case)
print('PASS compiled lock and rejected shifted IDs, bad lifts, gates and unreachable docks')
