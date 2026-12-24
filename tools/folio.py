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
PEOPLE = ("BELL_FOLK", "SHOP_FOLK", "VALLEY_FOLK", "NIGHT_FOLK", "DEEP_FOLK", "SHORE_FOLK", "FRIENDS_BOOK")
PETS = ("STELLUM", "CLAUDE", "SASHA", "ANDARNA", "GERALD", "OLD_MOSS", "EBBS_CAT", "BAROMETER", "SNOWMAN")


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


def everybody():
    """The other half of the book, one line each. See content/everybody.txt."""
    folk, group = [], None
    for line in Path("content/everybody.txt").read_text().splitlines():
        if line.startswith("="):
            group = line[1:].strip()
            if group not in PEOPLE:
                raise ValueError(group)
        elif line and not line.startswith("#"):
            cells = [cell.strip() for cell in line.split("|")]
            row = dict(zip(("key", "site", "name", "type", "home", "text", "look", "note"), cells), group=group)
            if len(cells) != 8 or not line.isascii() or not all(cells) or max(map(len, cells)) > 160 or row["key"] in [f["key"] for f in folk]:
                raise ValueError(f"bad page: {line[:60]}")
            folk.append(row)
    return folk


def load():
    return register(json.loads(Path("content/fieldbook.json").read_text()))


def quoted(*values):
    return ", ".join(json.dumps(v) if v else "NULL" for v in values)


def compile_book(plates):
    folk = everybody()
    lines = [f'_Static_assert(LEAF_FOLK == {len(plates)} && FOLK_PAGES == {len(folk)}, "Illustrate each leaf");']
    for p in plates:
        lines.append(f'_Static_assert({p["key"]} == {p["id"]}, "Permanent plate number");')
    lines.append("const Plate folio[PLATE_COUNT] = {")
    for p in plates:
        lines.append(f"    [{p['key']}] = {{{p['group']}, {quoted(*(p[k] for k in KEYS[2:]))}}},")
    for n, p in enumerate(folk):
        lines.append(f"    [LEAF_FOLK + {n}] = {{{p['group']}, {quoted(*(p[k] for k in KEYS[2:]))}}},")
    lines += ["};", "const FolkPage everybody[FOLK_PAGES] = {"]
    for p in folk:
        judge = int(p["site"]) if p["site"].isdigit() else -1
        lines.append(f"    {{{'SHOW_JUDGE' if judge >= 0 else p['site']}, {judge}, {str(p['key'] in PETS).lower()}}},")
    return "\n".join([*lines, "};", ""])


if __name__ == "__main__":
    Path(sys.argv[1]).write_text(compile_book(load()))
