#!/usr/bin/env python3
"""Inspect the text and hit regions actually submitted by iOS journey replays."""
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import re
import sys

root = Path(__file__).resolve().parents[2]
game = (root / "src/game/game.h").read_text()
sections = game[game.index("\n    TITLE,\n"):].split("};", 1)[0]
pages = [p.strip() for p in re.sub("//.*", "", sections).split(",") if p.strip()]
assert pages[:3] == ["TITLE", "CREATE", "PLAY"] and pages[-1] == "BUTTON_PAGE"
pattern = re.compile(r"^A$|\b(?:[LR][123]|[BXYLR]|START|SELECT|D-?pad|D-Pad|left stick|right stick)\b"
                     r"|\b(?:hold|Hold|[pP]ress|[tT]ap|with|and|or) A(?:\W|$)"
                     r"|\b(?:[Tt]ap|[Pp]ress|[Hh]old) (?:Up|Down|Left|Right)\b"
                     r"|\b(?:Left (?:or|and) Right|Up (?:or|and) Down|Up/down|Left/right)\b"
                     r"|\b(?:[Uu]se|beside|then|[Tt]ry|for) A(?:\W|$)"
                     r"|\bA(?::| (?:turns|pulls|takes|waits|at|on|by|then|pins|reads|tests)\b|\s*[/+]\s*|\s{2,}|\s+to\b)")
# These screens have UIKit controls or can consist only of an animation.
overlays = {"PLAY", "CREATE", "DRESSING", "TALK"}


def frames(path):
    row = None
    with path.open() as f:
        for line in f:
            values = line.rstrip("\n").split("\t")
            if values[0] == "F":
                if row is not None:
                    assert "metrics" in row
                    yield row
                _, tick, page, area, focus, context, label = values
                row = dict(tick=int(tick), page=pages[int(page)], area=int(area),
                           focus=int(focus), context=int(context), label=label,
                           texts=[], hits=[], covered=[], controls=[], samples=[], route=path.parent.name)
            elif values[0] == "WAIT":
                row["delay"] = int(values[1])
            elif values[0] == "U":
                row["minTap"] = int(values[1])
                assert row["minTap"] > 0
            elif values[0] == "W":
                row["width"] = int(values[1])
                assert 640 <= row["width"] <= 920
            elif values[0] == "M":
                row["metrics"] = tuple(map(int, values[1:]))
                assert row["metrics"][-1] == len(row["hits"])
            elif values[0] == "HOUSE":
                if len(values) != 23 or "house" in row or not row["label"].startswith("house-"):
                    raise ValueError(f"Bad village view at {path} {row['label']}")
                row["house"] = tuple(values[1:])
            elif values[0] in ("ARRIVE", "TRAVELER"):
                key = values[0].lower()
                label = row["label"]
                if (len(values) != (23 if key == "arrive" else 8) or key in row or
                        label not in {f"room{row['area']:03d}", f"approach{row['area']:03d}"}):
                    raise ValueError(f"Bad arrival sample at {path} {label}")
                row[key] = tuple(values[1:])
            elif values[0] == "DUST":
                hour, particles = map(int, values[1:])
                counts = row.setdefault("windowDust", {})
                if hour in counts:
                    raise ValueError(f"Duplicate window capture in {path} at {hour}")
                counts[hour] = particles
            elif values[0] == "D":
                row["textures"], row["windows"], row["lamps"] = map(int,values[1:4])
                row["roof"], row["extent"] = map(float,values[4:])
            elif values[0] == "WALL":
                row["wallActive"], row["wallBytes"] = map(int,values[1:])
            elif values[0] == "V":
                row["floorActive"], row["floorBytes"] = map(int,values[1:])
            elif values[0] == "K":
                row["islandSky"], row["skyTextures"], row["skyQuality"] = map(int, values[1:])
            elif values[0] == "J":
                row["rigs"], row["actorTris"], row["meshKiB"], row["rigBytes"] = map(int,values[1:])
            elif values[0] == "G":
                row["marks"], row["scuffs"] = map(int,values[1:])
            elif values[0] == "P":
                row["samples"].append(tuple(map(float,values[2:])))
            elif values[0] == "B":
                row["controls"].append(tuple(map(int,values[1:])))
            elif values[0] == "O":
                row["covered"].append(tuple(map(int, values[1:])))
            elif values[0] == "I":
                row["command"] = tuple(map(int,values[1:]))
            elif values[0] == "EDGE":
                _, mask, result, index, move, hit, held, page, focus = values
                if "command" not in row or not 0 <= int(page) < len(pages):
                    raise ValueError(f"Unpaired gesture branch in {path} at {row['tick']}")
                row.setdefault("edges", []).append(dict(
                    missing=int(mask), result=result, index=int(index), move=move,
                    hit=int(hit), held=int(held), page=pages[int(page)], focus=int(focus)))
            else:
                values = line.rstrip("\n").split("\t", 5 if values[0] == "T" else 8)
                key = {"T": "texts", "H": "hits"}[values[0]]
                row[key].append((*map(int, values[1:-1]), values[-1]))
    if row is not None:
        if "metrics" not in row:
            raise ValueError(f"truncated trace {path}")
        yield row


def inspect(frame):
    page = frame["page"]
    width = frame.get("width",640)
    texts, hits = frame["texts"], frame["hits"]
    if page == "WIND_TALE":
        rewards = [t for t in texts if t[-1] in ("+40 XP", "XP full")]
        if frame["label"] == "herdSong" and len(rewards) != 1:
            yield "perch-reward", "Missing or repeated first whistle XP"
        if frame["label"] in {"again", "highWhistle"} and rewards:
            yield "perch-reward", "Return to a perch showed the first whistle XP"
        for x, y, w, h, caption in rewards:
            if (not hits or y+h > min(t[1] for t in hits) or
                    any(x < a+c and a < x+w and y < b+d and b < y+h
                        for a,b,c,d,text in texts if text != caption)):
                yield "perch-reward", f"{caption!r} overlaps the story or action row"
    if not hits and page not in overlays:
        limit = {"WATER_LIGHT": 80, "ROUND_PAGE": 50, "PAN_STACK": 80,
                 "LAKE_LIGHTS": 80, "LOW_SONG": 260}.get(page, 0)
        if not 0 < frame.get("delay", 0) <= limit:
            yield "no-target", " ".join(t[-1] for t in texts[:2])
    if "command" in frame and (page not in overlays or page == "PLAY"):
        hit, held, moving, looking, analog, *extra = frame["command"]
        sustained, rotate = extra or (0, 0)
        if rotate and not moving:
            looking = False
        if sustained:
            if analog:
                sustained &= ~(15 << 8)
            if rotate:
                sustained &= ~(3 << 4)
            for r in hits:
                if r[4] in {9,17}:
                    sustained &= ~r[6]
            if page == "ANGLING" and sustained & 1 and not hit & 1 and any(
                    r[4] == 0 and r[6] == 1 and r[-1] in {"Return", "Try again"} for r in hits):
                # The pilot can still be holding the reel on the result
                # page. angleLine only accepts a fresh tap on that page.
                yield "reel-release", "answer requires a fresh tap"
                sustained &= ~1
            if sustained:
                yield "hold", str(sustained)
        if (moving or looking) and not analog and page not in {"MAP","BOOK","OPTIONS","MOVES","PORTRAIT_PAGE"}:
            yield "analog", "move" if moving else "look"
        # A directional swipe or row choice can replace an arrow press. Other
        # differences need review, as some screens have direct shortcuts.
        inputs = ["accept","back","secondary","alternate","previous","next",
                  "left-trigger","right-trigger","up","down","left","right",
                  "menu","book","guide"]
        available = 15 << 8
        for *_, key, title in hits:
            available |= key
        missing = (hit|held) & ~available
        if missing:
            yield "input", " ".join(s for k,s in enumerate(inputs) if missing & 1<<k)
    for x, y, w, h, s in texts:
        value = s.strip()
        if not value:
            continue
        # Single letters on the keyboard and Burdock's signed notes
        # are literal text. Scan the rest of the line as usual.
        line = re.sub(r"(?:^|\s)- B(?=$|\.[\'\s])", "", value) if page in {"CONTENTS","TALK"} else value
        # Una's question compares handwriting on five entries in the register.
        # Only the literal question row may contain this letter on its own.
        if page=="TALK" and value=="All five wrote the same crooked Y." and any(h[-1]==value for h in hits):
            line = ""
        if pattern.search(line) and not (len(value) == 1 and page in {"CREATE", "NAMING", "DRESSING"}):
            yield "legend", value
        if x < -1 or y < -1 or x+w > width+1 or y+h > 484:
            yield "text-bounds", f"{x},{y} {w}x{h} {value}"
    for x, y, w, h, *rest in texts+hits:
        for bx, by, bw, bh in frame.get("controls",()):
            if x<bx+bw and bx<x+w and y<by+bh and by<y+h:
                yield "play-overlay", f"{rest[-1]!r} at {x},{y} under control at {bx},{by}"
                break
    for origin, winner in frame["covered"]:
        x, y, w, h, kind, _, _, s = hits[origin]
        dest = hits[winner] if winner >= 0 else None
        yield "covered", f"{kind} {s!r} at {x},{y} covered by {dest[4] if dest else '-'} {dest[-1] if dest else '-'}"
    for i, (x, y, w, h, kind, index, key, s) in enumerate(hits):
        if x < 0 or y < 0 or x+w > width or y+h > 480:
            yield "target-bounds", f"{x},{y} {w}x{h} {s}"
        minimum = frame.get("minTap",0)
        if min(w,h) < minimum:
            yield "under-44pt", f"{w}x{h} needs {minimum} for {s}"
        if kind in (0,17):
            # Touch footers can hide the last line even if the button
            # centers and every glyph individually pass the safe-area test.
            if y >= 393 and h >= 46:
                for u, v, a, b, caption in texts:
                    if v+b <= y+3 or v >= y+h-3 or u+a <= x+3 or u >= x+w-3:
                        continue
                    if caption == s or (x-2 <= u and u+a <= x+w+2 and y-2 <= v and v+b <= y+h+2):
                        continue
                    yield "caption-covered", f"{caption!r} at {u},{v} under {s!r} at {x},{y}"
            for u, v, a, b, other, _, _, title in hits[i+1:]:
                if other in (0,17) and min(x+w,u+a)-max(x,u) > 3 and min(y+h,v+b)-max(y,v) > 3:
                    yield "actions-overlap", f"{s!r} {title!r} at {x},{y} and {u},{v}"
            if w < 34 or h < 22:
                yield "small-action", f"{w}x{h} {s}"


def run(args):
    issues = defaultdict(Counter)
    examples = {}
    visited = Counter()
    metrics = Counter()
    paths = sorted(args.directory.glob("*/frames.tsv"))
    if not paths:
        raise ValueError(f"missing per-route traces in {args.directory}")
    for path in paths:
        for row in frames(path):
            page = row["page"]
            if args.page and page != args.page:
                continue
            visited[page] += 1
            metrics["measured"] += "minTap" in row
            metrics["timed"] += "delay" in row
            if len(row['metrics']) in (13,15,17,18):
                metrics['probes'] += row['metrics'][-3]
                metrics['holds'] += row['metrics'][-2]
            metrics["strings"] += len(row["texts"])
            metrics["targets"] += len(row["hits"])
            for kind, problem in inspect(row):
                issues[kind][page] += 1
                key = kind, page, re.sub(r"\d+", "#", problem)
                if key not in examples:
                    examples[key] = f"{kind}\t{page}\t{row['route']}\t{row['tick']}\t{row['label']}\t{problem}"
    print(f"{len(paths)} routes, {sum(visited.values())} screens, {len(visited)} pages, "
          f"{metrics['strings']} strings, {metrics['targets']} targets")
    print(f"{metrics['probes']} action probes, including {metrics['holds']} hold and release tests")
    if metrics["timed"]:
        print(f"{metrics['timed']} timed transitions reached the next interaction without input")
    for kind, counts in sorted(issues.items()):
        print(f"{kind} {sum(counts.values())}: " + ", ".join(f"{k} {v}" for k,v in counts.most_common()))
    if args.examples:
        args.examples.write_text("\n".join(sorted(examples.values()))+"\n")
    if args.reach:
        if not visited or metrics['measured'] != sum(visited.values()):
            print("Replay with point measurements before checking reach.", file=sys.stderr)
            return 1
        if issues["under-44pt"]:
            return 1
    if args.strict:
        missing = (set((root / "tests/routes.txt").read_text().splitlines()) | {"adventure"}) - {p.parent.name for p in paths}
        if missing:
            print(f"Missing routes {sorted(missing)}", file=sys.stderr)
        if missing or any(issues[k] for k in ("legend", "no-target", "actions-overlap", "caption-covered", "target-bounds", "covered", "hold", "text-bounds", "play-overlay", "perch-reward")):
            return 1
    return 0


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--page")
    cli.add_argument("--examples", type=Path)
    cli.add_argument("--reach", action="store_true",
                     help="Require every recorded target to be at least 44 points on each side")
    cli.add_argument("--strict", action="store_true")
    sys.exit(run(cli.parse_args()))
