#!/usr/bin/env python3
"""Index actual game content and attach explicit, per-subject review evidence."""
import argparse
from collections import Counter
import csv
from functools import lru_cache
from io import StringIO
import os
from pathlib import Path
import re
import subprocess
import sys

from audit import pages

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import folio

DOCS = ROOT / "docs/ios"
INDEX = DOCS / "canvas.tsv"
REVIEWS = DOCS / "coverage.tsv"
REFERENCE = DOCS / "arrivals-6ff0936c.tsv"
COLUMNS = "id name area context source".split()
DIMENSIONS = ("model materials detail animation movement contact vfx sound lighting shadow "
              "camera interaction performance accessibility visibility").split()
STATES = set("sampled reviewed improved verified accepted deferred hardware human".split())


@lru_cache(None)
def source(name):
    return (ROOT / name).read_text()


def enum(path, first, last, start=0):
    # Only accept consecutive, literal values. A new alias or computed
    # constant deserves inspection instead of silently moving a review.
    text = re.sub(r"//[^\n]*|/\*.*?\*/", "", source(path), flags=re.S)
    for body in re.findall(r"\benum\s*\w*\s*\{([^{}]+)\}", text):
        if not re.match(r"\s*" + first + r"\b", body):
            continue
        names = []
        for piece in body.strip().rstrip(",").split(","):
            m = re.fullmatch(r"(\w+)(?:\s*=\s*(\d+))?", piece.strip())
            if not m or (m[2] and int(m[2]) != start + len(names)):
                raise ValueError(f"check enum {first} in {path}")
            names.append(m[1])
        if names[-1] == last:
            return names
    raise ValueError(f"missing {first} through {last} in {path}")


def channels(path, struct, first):
    text = re.sub(r"//[^\n]*", "", source(path))
    body = re.search(r"typedef struct\s*\{([^{}]*)\}\s*" + struct + r";", text)[1]
    fields = [f.strip() for decl in re.findall(r"\bfloat\s+([^;]+);", body) for f in decl.split(",")]
    return fields[fields.index(first):]


def catalog():
    items = {}

    def add(key, name, area="-", detail="-", path="tools/ios/Canvas.c"):
        if (key in items or not re.fullmatch(r"[\w-]+/[\w-]+", key)
                or not name or any(c in name + detail for c in "\n\r\t")):
            raise ValueError(f"invalid or duplicate entry {key!r} {name!r}")
        items[key] = (name, area, detail or "-", path)

    kind = enum("src/game/combat.h", "HOUND", "SPECIES")[:-1]
    cues = enum("src/game/game.h", "UI", "BAND_NOTE", 1)
    folk = folio.everybody()
    native = subprocess.check_output([ROOT / "build/ios-host/canvas"], text=True).splitlines()
    if native.pop().split("\t") != ["counts", *map(str, (len(pages), len(kind), len(cues)))]:
        raise ValueError("rebuild canvas and check the page, species and cue enums")
    for line in native:
        group, i, name, a, detail = line.split("\t")
        area = "-" if a == "-1" else "area/" + a
        if group == "folk":
            p = folk[int(i)]
            if name != p["name"]:
                raise ValueError(f"stale folk page {i} {name}")
            add("folk/" + p["key"], name, area, f'{detail} {p["group"]} {p["type"]}',
                "content/everybody.txt")
        else:
            add(group + "/" + i, kind[int(i)] if group == "species" else name, area, detail)
    if sum(k.startswith("folk/") for k in items) != len(folk):
        raise ValueError("rebuild everybody before indexing")
    for p in folio.load():
        add("plate/" + p["key"], p["name"] or p["type"] or p["key"],
            detail=f'{p["id"]} {p["group"]}', path="content/fieldbook.json")

    def series(group, names, path, start=0):
        for i, name in enumerate(names, start):
            add(f"{group}/{i}", name, path=path)

    series("page", pages, "src/game/game.h")
    series("sound", cues, "src/game/game.h", 1)
    for group, file, first, last, sentinel in (
        ("structure", "game/hearth", "WARD_WALL", "WARD_STORE", False),
        ("decoration", "game/hearth", "SITE_MARKER", "SITE_SADDLE", False),
        ("water", "game/roadside", "RIVER", "WATERS", True),
        ("bite", "game/tackle", "ANY_TIME", "LAST_OF_ALL", False),
        ("wear", "game/finery", "HAT_PLACE", "FINERY_PLACES", True),
        ("trade", "game/trades", "GROWING", "TRADES", True),
        ("habit", "render/manners", "AT_EASE", "OFFER_HELP", False),
        ("enemy-state", "game/combat", "PATROL", "WITHDRAW", False),
        ("rattlefin", "game/curtain", "FIN_RISE", "FIN_WIN", False),
        ("field-hand", "game/millrace", "ICE_HAND", "HANDS", True),
        ("fishing", "game/game", "CASTING", "SLIPPED", False),
        ("stellum", "game/pets", "SIT", "BIRD_MOODS", True),
        ("claude", "game/pets", "LOAF", "CAT_MOODS", True),
        ("sasha", "game/pets", "LIE", "DOG_MOODS", True),
    ):
        path = "src/" + file + ".h"
        names = enum(path, first, last)
        series(group, names[:-1] if sentinel else names, path)
    series("district", enum("src/game/folio.h", "BRINDLEWICK_LANES", "LOCATIONS", 1)[:-1],
           "src/game/folio.h", 1)
    stereo = "ios/Platform/DFStereo.h"
    series("emitter", enum(stereo, "DFMain", "DFPanCount")[:-1], stereo)
    for group, path, struct, field in (("ambience", "src/audio/mixer.h", "Soundscape", "wind"),
                                       ("weather", "src/game/game.h", "Weather", "sun")):
        for name in channels(path, struct, field):
            add(group + "/" + name, name, path=path)
    button = "ios/App/DFActionButton.m"
    skills = source(button).split("skillName:(int)skill {", 1)[1].split("default:", 1)[0]
    for key, name in re.findall(r'case (DFGuard\w+):\s+return @"([^"]+)";', skills):
        add("skill/" + key, name, path=button)
    if not skills.count("case ") or skills.count("case ") != sum(k.startswith("skill/") for k in items):
        raise ValueError("check touch skills")

    # Some characters, activities and rigs have no single database row.
    for key, name, path, symbol in table(DOCS / "subjects.tsv", "id name source symbol"):
        if not re.search(r"\b" + re.escape(symbol) + r"\b", source(path)):
            raise ValueError(f"missing {symbol} for {key} in {path}")
        add(key, name, detail=symbol, path=path)

    for key, (_, area, detail, _) in items.items():
        for ref in [area] + re.findall(r"(?<!\S)[a-z-]+/\d+\b", detail):
            if ref != "-" and ref not in items:
                raise ValueError(f"orphan {ref} on {key}")
    return dict(sorted(items.items(), key=order))


def order(pair):
    group, i = pair[0].split("/")
    return (group, 0, int(i)) if i.isdigit() else (group, 1, i)


def table(path, header):
    with path.open() as stream:
        fields = header.split()
        if next(stream).rstrip("\n").split("\t") != fields:
            raise ValueError(f"bad columns in {path}")
        for line, row in enumerate(stream, 2):
            values = row.rstrip("\n").split("\t")
            if len(values) != len(fields) or not all(v.strip() == v and v for v in values):
                raise ValueError(f"invalid row {line} in {path}")
            yield values


def reviews(items, path=REVIEWS, reference=REFERENCE):
    evidence = {}
    # A single frame samples the scene. Nothing propagates to an occupant,
    # its behaviors, an equipment choice, or other members of its family.
    with reference.open() as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            key = row["id"]
            if (key in evidence or not key.startswith("area/") or items[key][0] != row["name"]
                    or int(row["samples"]) <= 0 or not row["route"] or not row["tick"].isdigit()):
                raise ValueError(f"check arrival {key}")
            origin = f'{reference.name} {row["route"]} at {row["tick"]}'
            evidence[key] = {d: ("sampled", origin, "Entrance only") for d in ("camera", "visibility", "performance")}
    if set(evidence) != {k for k in items if k.startswith("area/")}:
        raise ValueError("missing arrival")
    seen = set()
    for key, name, dims, state, link, note in table(path, "id name dimensions state evidence scope"):
        if key not in items or items[key][0] != name or state not in STATES:
            raise ValueError(f"unknown or changed subject/state {key} {name} {state}")
        target = (ROOT / link).resolve()
        if ROOT not in target.parents or not target.is_file() or not target.stat().st_size:
            raise ValueError(f"missing evidence {link} on {key}")
        for d in dims.split():
            if d not in DIMENSIONS or (key, d) in seen:
                raise ValueError(f"unknown or repeated dimension {key} {d}")
            seen.add((key, d))
            evidence.setdefault(key, {})[d] = state, link, note
    return evidence


def select(items, evidence, query, gap):
    value = query.casefold()
    if value in {k.casefold() for k in items}:
        candidates = [k for k in items if k.casefold() == value]
    else:
        candidates = [k for k, row in items.items() if value in "\t".join((k, *row[:3])).casefold()]
    return [k for k in candidates if not gap or gap not in evidence.get(k, {})]


def render(items, evidence=None):
    out = StringIO()
    out.write("\t".join(COLUMNS + (DIMENSIONS if evidence is not None else [])) + "\n")
    for key, data in items.items():
        row = [key, *data]
        if evidence is not None:
            scope = evidence.get(key, {})
            row += [scope[d][0] if d in scope else "inventoried" for d in DIMENSIONS]
        out.write("\t".join(row) + "\n")
    return out.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    choice = parser.add_mutually_exclusive_group()
    choice.add_argument("--write", action="store_true", help="refresh docs/ios/canvas.tsv")
    choice.add_argument("--check", action="store_true", help="require the checked-in index to match")
    choice.add_argument("--export", type=Path, help="expand all review dimensions to a new file")
    choice.add_argument("--find", help="show individual records, evidence and scope")
    parser.add_argument("--missing", choices=DIMENSIONS, help="limit --find to records without evidence here")
    args = parser.parse_args()
    if args.missing and not args.find:
        parser.error("pass --find with --missing")
    if args.export:
        args.export = args.export.absolute()
    os.chdir(ROOT)
    items = catalog()
    evidence = reviews(items)
    if args.find:
        match = select(items, evidence, args.find, args.missing)
        for key in match:
            print(key, *items[key])
            for d, detail in evidence.get(key, {}).items():
                print("  ", d, *detail)
        if not match:
            raise SystemExit("no matching subjects")
        return
    if args.write:
        INDEX.write_text(render(items))
    elif render(items) != INDEX.read_text():
        raise SystemExit("content changed, check the source and review evidence before running canvas.py --write")
    if args.export:
        with args.export.open("x") as stream:
            stream.write(render(items, evidence))
    counts = Counter(k.split("/")[0] for k in items)
    print(f"{len(items)} subjects in {len(counts)} groups, {len(evidence)} with evidence on at least one dimension")
    if not args.check:
        print(" ".join(f"{k}={n}" for k, n in sorted(counts.items())))


if __name__ == "__main__":
    main()
