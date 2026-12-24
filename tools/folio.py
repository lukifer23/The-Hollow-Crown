"""Build the leaf register. Natural history is read offline in display order."""

import json
import sys
from pathlib import Path

GROUPS = (
    "TRAILS",
    "FRIENDS_BOOK",
    "MOUNTAIN_BOOK",
    "DANGERS",
    "MACHINES",
    "STREAMS",
    "LITTLE_WINGS",
    "LEGENDS",
    "NIGHT_BOOK",
    "NEIGHBOR_BOOK",
)
KEYS = ("key", "group", "name", "type", "home", "text", "look", "note")


def register(src):
    if set(src) != {"version", "plates"} or src["version"] != 1:
        raise ValueError("unknown fieldbook version")
    keys = set()
    pages = {}
    used = set()
    for row in src["plates"]:
        n, key, group = row["id"], row["key"], row["group"]
        if (
            set(row) != {"id", *KEYS}
            or type(n) is not int
            or n in pages
            or not 0 <= n < 65535
            or not key.isidentifier()
            or key in keys
            or group not in GROUPS
        ):
            raise ValueError(f"bad or repeated leaf {key}")
        if (n < 8) != (group == "TRAILS"):
            raise ValueError("the first book keeps the eight original sketches")
        for field in KEYS:
            value = row[field]
            if (
                not isinstance(value, str)
                or len(value) > 160
                or not value.isascii()
                or not value.isprintable()
                or value != value.strip()
                or (not value and (n >= 8 or field not in ("name", "text")))
            ):
                raise ValueError(f"bad text in {key}.{field}")
        pages[n] = row
        keys.add(key)
        used.add(group)
    if used != set(GROUPS) or len(pages) != max(pages) + 1:
        raise ValueError("empty section or skipped leaf")
    return [pages[n] for n in range(len(pages))]


def load():
    return register(json.loads(Path("content/fieldbook.json").read_text()))


def compile_book(plates):
    lines = [f'_Static_assert(PLATE_COUNT == {len(plates)}, "Illustrate each leaf");']
    for p in plates:
        lines.append(f'_Static_assert({p["key"]} == {p["id"]}, "Permanent plate number");')
    lines.append("const Plate folio[PLATE_COUNT] = {")
    for p in plates:
        values = ", ".join(json.dumps(p[k]) if p[k] else "NULL" for k in KEYS[2:])
        lines.append(f"    [{p['key']}] = {{{p['group']}, {values}}},")
    return "\n".join([*lines, "};", ""])


if __name__ == "__main__":
    Path(sys.argv[1]).write_text(compile_book(load()))
