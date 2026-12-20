"""Compile the survey glass against named features in Hearthvale."""
from pathlib import Path
import json
import math
import sys
from routines import unique


def compile_survey(doc, valley):
    if doc.get("schema") != 1:
        raise ValueError("unsupported survey")
    places = {row[1]: row for row in valley["places"]}
    roads = {row[0]: row for row in valley["roads"]}
    lines = []
    def text(s, limit):
        if not isinstance(s, str) or not s.strip() or not s.isascii() or not s.isprintable() or len(s)>limit:
            raise ValueError(f"check length and alphabet in {s!r}")
        return json.dumps(s)

    bits = {"name":"INSCRIPTION", "glass":"SPYGLASS", "water":"MOORING", "stand":"LANTERNS"}
    seen, groups = set(), set()
    lines.append("static const Evidence evidence[NMARKS] = {")
    for name, kind, line in doc["clues"]:
        if (name not in places or name in seen or kind not in bits or
                (kind=="stand")!=(name=="LINTEL")):
            raise ValueError(f"bad survey clue {name}")
        lines.append(f"    [{name}] = {{{bits[kind]}, {text(line,144)}}},")
        seen.add(name)
        groups.add(kind)
    leads = dict(FIRST_STONE="name",OLD_SURVEY="glass",DRY_SPAN="water",LINTEL="stand")
    types = {key:kind for key,kind,_ in doc["clues"]}
    if any(types.get(key) != kind for key,kind in leads.items()):
        raise ValueError("journal leads to missing evidence")
    if groups != set(bits):
        raise ValueError("missing evidence")
    lines.append("};")
    ids = set()
    sights = set()
    angles = []
    x, z = places["LINTEL"][3:5]
    lines.append("const Bearing bearings[BEARINGS] = {")
    for bit, name, title, riddle, hint, height in doc["bearings"]:
        if name not in places or name in sights or type(bit) is not int or bit not in (1, 2, 4) or bit in ids:
            raise ValueError("bad bearing")
        u, v = places[name][3:5]
        if not 25 < math.hypot(u-x,v-z) < 120 or not 0 < height < 24:
            raise ValueError(f"out of range {name}")
        a = math.atan2(u-x,v-z)
        if any(abs(math.remainder(a-b, math.tau)) < .38 for b in angles):
            raise ValueError("overlapping targets")
        angles.append(a)
        sights.add(name)
        ids.add(bit)
        lines.append(f"    {{{bit}, {name}, {float(height)}f, {text(title,12)}, {text(riddle,43)}, {text(hint,50)}}},")
    if len(ids)!=3:
        raise ValueError("missing lamp")
    lines.append("};")
    matches = doc["lanes"]
    if len(matches)!=3 or len(set(matches))!=3 or not set(matches)<=roads.keys():
        raise ValueError("invalid road")
    lines.append("static const int lampRoads[] = {")
    for lane in matches:
        lines.append(f"    {list(roads).index(lane)},")
    lines.append("};")
    # Half of a three-hour out-and-back trip. Repeated points are stops.
    lines.append("static const CartStop deliveries[] = {")
    prev = None
    for minute, lane, index in doc["market"]:
        if (lane not in matches or not isinstance(index,int) or
                not 0 <= index < len(roads[lane][2]) or not isinstance(minute,int)):
            raise ValueError("unknown delivery stop")
        x,z = roads[lane][2][index]
        if prev is None and minute != 0:
            raise ValueError("missing first delivery")
        if prev:
            t,a,b = prev
            if minute <= t or math.hypot(x-a,z-b) > (minute-t)*2.3:
                raise ValueError("market schedule too fast")
        lines.append(f"    {{{minute} * MINUTE_TICKS, {{{x}, {z}}}}},")
        prev = minute,x,z
    if (not prev or prev[0] != 90 or len(doc['market']) > 32 or
            len({tuple(row[1:]) for row in doc['market']}) < 5):
        raise ValueError("market route must last 90 minutes")
    lines.append("};")
    return lines


if __name__ == "__main__":
    doc = json.loads(Path("content/osier.json").read_text(), object_pairs_hook=unique)
    valley = json.loads(Path("content/hearthvale.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text("\n".join(compile_survey(doc, valley))+"\n")
