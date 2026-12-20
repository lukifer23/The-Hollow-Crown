"""Build the Osier register. The slot, not the line number, owns the save bits."""
import json
import re
import sys
from pathlib import Path
from routines import check, unique

SHAPES = {"sun": "SUN_SAIL", "swan": "SWAN", "moth": "MOTH"}
# Published slots. A name change needs explicit review, not a silent re-sort.
PUPILS = ("Nell", "Rue", "Ollo", "Etta", "Neru", "Cal", "Jory")


def window(src):
    check(src.keys() == {"rings", "source"}, "window design")
    position = src["source"]
    check(type(position) is int and 1 <= position < len(PUPILS), "source pane")
    rows = {}
    for entry in src["rings"]:
        check(entry.keys() == {"slot", "name", "bend", "color"}, "window ring fields")
        slot = entry["slot"]
        check(type(slot) is int and 0 <= slot < 3 and slot not in rows, "window ring ID")
        bend = entry["bend"]
        check(type(bend) is int and 1 <= abs(bend) <= 4, "invalid bend")
        check(re.fullmatch("[0-9a-f]{6}", entry["color"]), "invalid glass color")
        check(re.fullmatch("[A-Z][a-z]{2,8}", entry["name"]), "short ring name")
        rows[slot] = entry
    check(len(rows) == 3, "missing ring")
    lines = ['_Static_assert(SHUTTERS == 3 && PANES == 8, "window layout");',
             f'const int raySource = {position};', 'const Shutter shutters[SHUTTERS] = {']
    # Each ring has one inlet and one outlet. Walk the connected path
    # from the hub. The final pane belongs to the teacher, after Jory.
    for k in range(3):
        ring = rows[k]
        lines.append('    [%d] = {%d, "%s", 0x%s},' %
                     (k, ring["bend"], ring["name"], ring["color"]))
        position = (position + ring["bend"]) % (len(PUPILS) + 1)
    check(position == len(PUPILS), "ray misses the eighth pane")
    return "\n".join(lines + ['};', ''])


def compile_roll(src):
    check(src.keys() == {"version", "roll", "window"} and src["version"] == 2, "register schema")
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
            + '\n'.join(entries[i] for i in range(len(entries))) + '\n};\n'
            + window(src["window"]))


if __name__ == "__main__":
    book = json.loads(Path("content/osier-class.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_roll(book))
