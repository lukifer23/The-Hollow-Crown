"""Build the Osier register. The slot, not the line number, owns the save bits."""
import json
import re
import sys
from pathlib import Path
from routines import check, unique

SHAPES = {"sun": "SUN_SAIL", "swan": "SWAN", "moth": "MOTH"}
# Published slots. A name change needs explicit review, not a silent re-sort.
PUPILS = ("Nell", "Rue", "Ollo", "Etta", "Neru", "Cal", "Jory")


def compile_roll(src):
    check(src.keys() == {"version", "roll"} and src["version"] == 1, "register schema")
    entries = {}
    for row in src["roll"]:
        check(row.keys() == {"slot", "name", "wish", "fold"}, "register fields")
        slot = row["slot"]
        check(type(slot) is int and 0 <= slot < len(PUPILS) and slot not in entries, "roll slot")
        check(PUPILS[slot] == row["name"], "published pupil ID")
        check(row["fold"] in SHAPES, "unknown paper sail")
        check(re.fullmatch(r"[a-zA-Z .?!,'-]{1,48}", row["wish"]), "short printable wish")
        entries[slot] = '    [%d] = {%s, %s, %s},' % (
            slot, json.dumps(row["name"]), json.dumps(row["wish"]), SHAPES[row["fold"]])
    check(len(entries) == len(PUPILS), "incomplete register")
    return ('_Static_assert(BOATS == %d, "register length");\n' % len(entries)
            + 'const Pupil classRoll[BOATS] = {\n'
            + '\n'.join(entries[i] for i in range(len(entries))) + '\n};\n')


if __name__ == "__main__":
    book = json.loads(Path("content/osier-class.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_roll(book))
