"""Build the Adventurer's Ledger from this build, in fresh synthetic storage.

Identity comes from the linked game. Observations come from recorded inputs
and the existing reach test. Count attempts and visits independently of the
stronger per-story assertions. Shared openings count in each route.
"""
from collections import Counter, defaultdict
import gzip
import json
from pathlib import Path
import re
import subprocess
import tempfile

from storygraph import Stories

BUILD = Path("build")
PLAY, TALK = 2, 3
# The Kite Sea is open water. The Glass Coast has four grids of its own.
SEA, COAST = 12, 47
MOVES = {(223, 29), (224, 0), (259, 31)}  # Iris and Penny, Dot
GROUPS = {"deals": "stall", "job_stops": "job", "investments": "trade",
          "specialties": "trade", "fingers": "sign"}
ONE_BASED = {"jobs", "pack", "larder", "dishes", "furniture", "crops"}


def require(ok, *problem):
    if not ok:
        raise ValueError(" ".join(map(str, problem)))


def tables(text):
    result = {}
    columns = ()
    for raw in text.splitlines():
        key, *values = raw.split("\t")
        if key.startswith("#"):
            name = key[1:]
            require(name.isidentifier() and name not in result and len(set(values)) == len(values),
                    "Invalid or repeated section", name)
            rows = result[name] = []
            columns = values
        else:
            require(len(columns) == len(values) + 1, "Malformed compiled record", raw)
            rows.append(dict(zip(columns, [key, *values])))
    for section, rows in result.items():
        require(rows, "Empty section", section)
        if section in GROUPS:
            used = defaultdict(list)
            for row in rows:
                used[int(row[GROUPS[section]])].append(int(row["row"]))
            for group, seq in used.items():
                require(seq == list(range(len(seq))), "Bad row sequence", section, group)
        else:
            first = int(section in ONE_BASED)
            expected = [11, 22, 33, 44] if section == "weapons" else range(first, len(rows) + first)
            ids = [int(row["id"]) for row in rows]
            require(sorted(ids) == list(expected), "Missing or repeated identity", section)
            if not first and section != "weapons":
                require(ids == sorted(ids), "Index changed", section)
        for row in rows:
            require(row.get("name", ".").strip(), "Missing name", section, row)
    return result


FIND_SITES = {"oddities": ("site",), "trails": ("first_site", "second_site", "last_site")}


def links(book):
    """Check the references before attaching observations or costs."""
    valid = {k: {int(r["id"]) for r in rows} for k, rows in book.items() if "id" in rows[0]}
    for section, rows in book.items():
        for r in rows:
            for key, target in (("area", "areas"), ("map_area", "areas"), ("site", "sites"),
                                ("job", "jobs"), ("animal", "animals"), ("first_site", "sites"),
                                ("second_site", "sites"), ("last_site", "sites"),
                                ("stand", "sites"), ("first_stop", "sites")):
                if key in r:
                    require(int(r[key]) in valid[target], section, "bad", key, r)
    hiding = {row["site"] for row in book["hiding_places"]}
    for where in book["hiding_places"]:
        require(where["area"] == book["sites"][int(where["site"])]["area"], "Wrong hiding area", where)
    finds = [r[col] for group, cols in FIND_SITES.items() for r in book[group] for col in cols]
    require(len(finds) == len(hiding) == len(book["hiding_places"]) and set(finds) == hiding,
            "Missing or repeated hiding place")
    require({r["weapon"] for r in book["trails"]} == {r["id"] for r in book["weapons"]},
            "Unpaired weapon")
    for site in book["sites"]:
        gate = int(site["gate_to"])
        if gate != -1:
            require(gate in valid["sites"] and book["sites"][gate]["gate_to"] == site["id"],
                    "Unpaired road", site)
    for section in ("deals", "repairs", "forage", "furniture", "yard_trade"):
        for r in book[section]:
            for key in ("item", "item1", "item2", "need"):
                item = int(r.get(key, 0))
                require(not item or item in valid["pack"], "Unknown goods", section, r)
            weapon = int(r.get("improve", 0))
            require(not weapon or weapon in valid["weapons"], "Unknown improvement", r)
    for r in book["club_work"]:
        source = r["source"]
        require(source in ("crops", "pack", "spoor"), "Unknown club material", r)
        for q in ("1", "2"):
            if q == "1" or int(r["n" + q]):
                require(int(r["n" + q]) > 0 and int(r["input" + q]) in valid[source],
                        "Unknown club ingredient", r)
    for r in book["larder"]:
        require(r["source"] in ("pack", "crops") and int(r["input"]) in valid[r["source"]],
                "Unknown larder item", r)
    for r in book["dishes"]:
        for key in ("first", "second", "third"):
            require(not int(r[key]) or int(r[key]) in valid["larder"], "Unknown ingredient", r)
    stops = Counter(r["job"] for r in book["job_stops"])
    titles = {s["name"].casefold() for s in book["stories"]}
    for r in book["jobs"]:
        title = r["name"].casefold()
        require(title and title not in titles, "Ambiguous work title", title)
        titles.add(title)
        require(r["request"] and r["first_goal"] and r["reply"] and r["method"],
                "Missing work text", title)
        kind, item = int(r["kind"]), int(r["item"])
        if kind == 0:
            require(item in valid["pack"] or item - 100 in valid["crops"], "Unknown delivery", r)
        require(stops[r["id"]] == (int(r["quantity"]) if kind in (1, 2) else 0),
                "Unaccounted job stop", r)


def grid(text, count, size):
    layouts, direct = {}, []
    other, outer = [], []
    for line in text.splitlines():
        if line.startswith("Grid\t"):
            a, variant, samples = map(int, line.split()[1:])
            require(0 <= a < count and samples > 0 and (a, variant) not in layouts, "Invalid grid", line)
            layouts[a, variant] = samples
        elif line.startswith("Stand\t"):
            a, variant, site, n = map(int, line.split()[1:])
            require(0 < n <= layouts.get((a, variant), 0) and 0 <= site < size, "Bad prompt", line)
            direct.append([a, variant, site, n])
        elif line.startswith("Alternate\t"):
            a, variant, site = map(int, line.split()[1:])
            require((a, variant) in layouts and 0 <= site < size, "Bad alternative", line)
            other.append([a, variant, site])
        elif line.startswith("Outer\t"):
            site = int(line.split()[1])
            require(0 <= site < size and site not in outer, "Bad outer site", line)
            outer.append(site)
    missing = set(range(count)) - {a for a, _ in layouts}
    require(missing == {SEA}, "Check areas outside the foot grid", sorted(missing))
    require(text.splitlines().count(f"End\t{count}\t{size}") == 1, "Incomplete walking test")
    require({v for a, v in layouts if a == COAST} == set(range(4)), "Missing tide")
    require(outer and other, "Incomplete alternative approaches")
    return dict(layouts=[[a, v, n] for (a, v), n in sorted(layouts.items())], stands=direct,
                alternate=other, outer=outer)


def account(book):
    # Immutable indices. A dish can be learned and tasted on different visits.
    result = {}
    for key in ("pack", "skills", "crops", "dishes", "investments", "finery", "trails",
                "oddities", "furniture", "tasted", "jobs", "hands", "pets", "bond", "tricks",
                "curios", "spoor", "club_work", "businesses", "companions", "trust", "flyers", "people", "addresses"):
        source = {"tasted": "dishes", "bond": "pets", "trust": "companions", "addresses": "people"}.get(key, key)
        field = "trade" if key == "investments" else "id"
        result[key] = {int(r[field]): Counter() for r in book[source]}
    return result


def changed(items, pending, code, route, tick, area, page, book, used):
    sites = book["sites"]
    # These are checkpoint deltas, not proof of the reason for a change.
    for part in code.split():
        key, who, old, fresh = part.split("/")
        i, a, b = map(int, (who, old, fresh))
        require(i in items.get(key, {}) and a != b and min(a, b) >= 0, "Unknown change", part)
        out = items[key][i]
        verb = "gained" if not a else "lost" if not b else "changed"
        out[verb] += 1
        out.setdefault(verb + "_at", [route, tick, area, page, a, b])
        if key in FIND_SITES:
            cols = FIND_SITES[key]
            require(b == a + 1 and b <= len(cols) and used == int(book[key][i][cols[a]]) and
                    int(sites[used]["area"]) == area, "Wrong discovery site", part, route, tick, used)
            out.setdefault("finds", []).append([route, tick, b, used])
        if key == "addresses":
            require(max(a, b) < len(sites), "Unknown address", part)
            out.setdefault("sites", {}).setdefault(str(a), [route, tick])
            out["sites"].setdefault(str(b), [route, tick])
        elif key != "furniture":  # Placement and rotation are packed into one word.
            out["up" if a < b else "down"] += abs(b - a)
        pending[key, i] = b


def echoes(pages):
    """Index shared words across different headings for editorial review.

    One line can pair two ends of a bell or describe a common action.
    Report the overlap once, without judging either speaker or counting
    repeated playback of the same page as new writing.
    """
    same, phrases = defaultdict(list), defaultdict(list)
    for i, (_, line) in enumerate(pages):
        same[line].append(i)
        words = re.findall(r"[a-z0-9]+(?:'[a-z]+)?", line.lower())
        for phrase in dict.fromkeys(tuple(words[j:j + 7]) for j in range(len(words) - 6)):
            phrases[phrase].append(i)
    groups = {tuple(rows) for rows in phrases.values()
              if len({pages[i][0] for i in rows}) > 1 and len({pages[i][1] for i in rows}) > 1}
    return {"same": [rows for rows in same.values() if len(rows) > 1],
            "shared_seven": sorted(groups)}


class Readings:
    """Match a line to the actual page and room in that recording.

    A reply can replace the text in place, between two changes of page.
    Only a fresh entry into TALK also carries the speaker in visits.tsv.
    """
    columns = "route\ttick\tarea\tsite\tmode\theading\tline\n"

    def __init__(self, stream, routes, book):
        require(next(stream, "") == self.columns, "Wrong readings header")
        self.by_route = {name: [] for name in routes}
        self.checked = Counter()
        self.pages = {}
        self.changes = defaultdict(list)
        for row in stream:
            route, t, a, s, m, title, line = row.rstrip("\n").split("\t")
            tick, area, site, mode = map(int, (t, a, s, m))
            require(route in self.by_route and 0 <= area < len(book["areas"]) and
                    0 <= site < len(book["sites"]) and mode in (0, 2, 3, 5, 6, 7, 8)
                    and title.strip() and line.strip(), "Unknown reading", route, tick, site)
            trip = self.by_route[route]
            require(tick > (trip[-1][0] if trip else 0), "Reading out of order", route, tick)
            number = self.pages.setdefault((title, line), len(self.pages))
            trip.append((tick, area, site, mode, number))

    def match(self, route, end, before, after, page, into, speaker):
        entries = self.by_route[route]
        i = self.checked[route]
        while i < len(entries) and entries[i][0] <= end:
            t, area, site, _, _ = entries[i]
            if t == end:
                require(into == TALK and area == after and (page == TALK or site == speaker),
                        "Wrong speaker or place", route, t)
            else:
                require(page == TALK and area == before, "No open page", route, t)
            i += 1
        self.checked[route] = i

    def boundary(self, route, end, changes):
        # Never attach a later reward to an earlier line on a page that
        # stayed open. Only the exact tick can share this observation.
        i = self.checked[route] - 1
        if i >= 0 and changes and self.by_route[route][i][0] == end:
            self.changes[route].append((i, changes))

    def report(self):
        for route, entries in self.by_route.items():
            require(self.checked[route] == len(entries), "Reading after the walk", route)
        pages = list(self.pages)
        return dict(text=pages, walks=self.by_route, changes=dict(self.changes), echoes=echoes(pages))


def strength(sample, weapons):
    """Recompute the gear card from the compiled weapon table and recorded training."""
    row = list(map(int, sample.split("/")))
    require(len(row) == 14, "Wrong number of training fields")
    xp, level, power, weapon, skill, kit, hit, ready, *practice = row
    require(0 <= xp <= 99999 and level == 1 + xp // 50 and power == 2 * min(level - 1, 8),
            "Wrong level or bonus", row)
    require(0 <= ready < 16 and all(0 <= t <= 100 for t in practice), "Invalid mastery", row)
    ranks = [sum(t >= goal for goal in (5, 15, 35, 60, 100)) for t in practice]
    for k, discipline in enumerate((3, 0, 2, 5)):
        require(not ready & (1 << k) or ranks[discipline] >= 3, "Premature style", row)
    if weapon:
        require(weapon in weapons and weapon in (11, 22, 33, 44), "Unknown weapon", row)
        armed = {11: 0, 22: 1, 33: 2, 44: 5}[weapon]
        require(skill == 2 * ranks[armed] and hit == weapons[weapon] + power + skill + kit,
                "Wrong base hit", row)
    else:
        require(not (skill or kit or hit), "Unarmed hit", row)
    return row


def warnings(row, roster, area, end, span, page):
    """Count pre-input ticks. Several opponents can wind up on the same tick."""
    seen = set()
    result = []
    for word in row.split():
        fields = word.split("/")
        require(len(fields) == 7 and all(v.isdecimal() for v in fields), "Invalid warning", word)
        n, first, ticks, *counts = map(int, fields)
        require(page == PLAY and 0 <= n < len(roster) and n not in seen
                and int(roster[n]["area"]) == area, "Wrong warning source", word)
        require(end - span < first <= end and 0 < ticks <= end - first + 1
                and all(0 <= v <= ticks for v in counts), "Invalid warning span", word)
        seen.add(n)
        result.append([n, first, ticks, *counts])
    return result


class Passages:
    """Keep a witness to entry and exit in a single recording.

    A reload in the same room is useful evidence in its own right.
    Never bridge separate routes, a new character or a relocated save.
    """
    def __init__(self):
        self.route = self.room = self.arrival = None
        self.returns = {}
        self.loads = 0
        self.examples = defaultdict(dict)
        self.doors = defaultdict(dict)
        self.crossings = {}

    def observe(self, route, end, a, b, loaded, used=-1):
        if (route != self.route or b < 0 or
                (b if loaded else a) != self.room or (a < 0 and not loaded)):
            self.returns.clear()
            self.arrival = None
            self.loads = 0
        self.route, self.room = route, b
        if loaded:
            self.loads += 1
        if a < 0 or b < 0 or a == b:
            return
        if used >= 0:
            event = self.crossings.setdefault((a, b, used), dict(count=0, first=[route, end]))
            event["count"] += 1
        if self.arrival:
            origin, first, loads, door = self.arrival
            if origin == b and door >= 0 and used >= 0:
                key = "continued" if self.loads != loads else "direct"
                self.doors[origin, a, door, used].setdefault(key, [route, first, end])
            name = "out_and_back" if origin == b else "through"
            if self.loads != loads:
                name += "_continued"
            self.examples[a].setdefault(name, [route, origin, first, end, b])
        if b in self.returns:
            first, loads = self.returns[b]
            name = "revisit" if self.loads == loads else "revisit_continued"
            self.examples[b].setdefault(name, [route, first, end])
        self.returns[a] = end, self.loads
        self.arrival = a, end, self.loads, used


def stairways(passages):
    """Preserve each observed action. Two stairs can connect the same floors.

    A ↔ B somewhere in the survey does not identify the way back. Only
    report a return where the same character actually went straight back
    with a second action, possibly continuing from a save in the room.
    """
    returns = defaultdict(list)
    for (a, b, site, back), sample in sorted(passages.doors.items()):
        for when, (route, first, last) in sample.items():
            returns[a, b, site].append(dict(site=back, when=when, route=route, ticks=[first, last]))
    return [dict(origin=a, destination=b, site=site, returns=returns[a, b, site], **event)
            for (a, b, site), event in sorted(passages.crossings.items())]


def thresholds(book, passages):
    """Join only the two exact interactions. An arrival by bell is not a door."""
    sites, seen, result = book["sites"], set(), []
    for row in book["doors"]:
        door, back, host, again = (int(row[k]) for k in ("site", "exit", "host", "again"))
        require(0 <= door < len(sites) and 0 <= back < len(sites), "Bad door", row)
        outer, inner = (int(sites[k]["area"]) for k in (door, back))
        require(outer != inner and not seen.intersection((door, back)), "Repeated door", row)
        seen.update((door, back))
        for addr in (host, again):
            require(addr == -1 or (0 <= addr < len(sites) and int(sites[addr]["area"]) == inner),
                    "Wrong room for visit", row)
        entry = passages.crossings.get((outer, inner, door))
        exit_ = passages.crossings.get((inner, outer, back))
        evidence = dict(outer=outer, inner=inner, enter=entry, leave=exit_,
                        **passages.doors.get((outer, inner, door, back), {}))
        for key, sample in passages.doors.get((inner, outer, back, door), {}).items():
            evidence["reverse_" + key] = sample
        result.append(evidence)
    return result


def journeys(lines, book, expected, readings=None):
    rooms, sites = book["areas"], book["sites"]
    counts = [Counter() for _ in rooms]
    travel = [set() for _ in rooms]
    events = [Counter() for _ in sites]
    responses = defaultdict(Counter)
    examples = {}
    edges = Counter()
    total = defaultdict(Counter)
    stories = Stories(book)
    growth, pressure = defaultdict(list), defaultdict(list)
    passages = Passages()
    weapons = {int(r["id"]): int(r["damage"]) for r in book["weapons"]}
    items, pending, previous = account(book), {}, None
    for num, line in enumerate(lines, 1):
        route, *fields = line.split("\t")
        require(len(fields) == 20 and route in expected, "Malformed visit", num)
        end, span, a, b, page, into, hit, target, speaker, sign, xp, gold, save = map(int, fields[:13])
        walk, ride = map(float, fields[13:15])
        used = int(fields[15])
        t = total[route]
        require(span > 0 and t["ticks"] + span == end, "Missing span", route, end)
        require(-1 <= a < len(rooms) and -1 <= b < len(rooms), "Unknown room", route, end)
        if readings:
            readings.match(route, end, a, b, page, into, speaker)
        require(walk >= 0 and ride >= 0 and walk + ride <= .5 * span + .0002,
                "Impossible travel", route, end)
        require(hit in (0, 1) and save in (0, 1) and (page == PLAY if hit else target == used == -1),
                "Invalid action", route, end)
        if hit and target != used:
            t["other_action"] += 1
        if previous != route:
            pending.clear()
            previous = route
        code = fields[16].strip()
        if code == "R":
            require(a == -1 and b >= 0 and into == PLAY, "Unexpected Continue", route, end)
            t["checked_loads"] += 1
            for (key, i), value in pending.items():
                out = items[key][i]
                out["checked_again"] += 1
                if value:
                    out.setdefault("held_at_continue", [route, end, b, value])
            pending.clear()
        elif a == -1 and b >= 0:
            pending.clear()  # New character or an ordinary unchecked reload.
        elif code:
            require(a >= 0 and b >= 0, "Change at title", route, end)
            changed(items, pending, code, route, end, a, page, book, used)
        require(not save or b < 0 or fields[17].strip(), "Missing story checkpoint", route, end)
        sample = fields[18].strip()
        pressure[route].extend(warnings(fields[19], book["encounters"], a, end, span, page))
        passages.observe(route, end, a, b, code == "R", used)
        require(sample or b < 0 or not (xp or save or a < 0), "Missing strength", route, end)
        if sample:
            require(b >= 0, "Strength at title", route, end)
            card = strength(sample, weapons)
            growth[route].append([end, b, int(code == "R"), *card])
        changes = stories.visit(route, end, a, b, xp, gold, used, speaker, code == "R",
                                fields[17].rstrip("\n"))
        if readings:
            readings.boundary(route, end, changes)
        t.update(ticks=span, save_flags=save, actions=hit, xp=xp, coins=gold,
                 foot=walk, riding=ride, play=span if page == PLAY else 0,
                 dialogue=span if page == TALK else 0, meetings=int(speaker >= 0),
                 moves=int(a >= 0 and b >= 0 and a != b))
        t.setdefault("pages", Counter())[str(page)] += span
        if a >= 0:
            c = counts[a]
            c.update(ticks=span, save_flags=save, actions=hit, walk=walk, ride=ride)
            if page == PLAY:
                travel[a].add(route)
                c["play"] += span
            if a != b and b >= 0:
                key = (a, b)
                edges[key] += 1
                examples.setdefault(key, [route, end, used, page, into])
                counts[b]["entries"] += 1
                c["departures"] += 1
        for key, site in (("pressed", target), ("used", used), ("talk", speaker), ("wayside", sign)):
            require(-1 <= site < len(sites), "Unknown site", route, end, site)
            if site >= 0:
                if key in ("pressed", "used"):
                    require(int(sites[site]["area"]) == a or (site, a) in MOVES,
                            "Check moving prompt", route, end, site, a)
                if key == "used":
                    responses[site][into] += 1
                events[site][key] += 1
                examples.setdefault((site, key), [route, end])
    require(set(total) == set(expected), "Missing journeys", set(expected) - set(total))
    for t in total.values():
        for column in ("foot", "riding"):
            t[column] = round(t[column], 3)
    for i, row in enumerate(counts):
        require(row["play"] and row["departures"] and (row["entries"] or i == 0),
                "No ordinary visit or exit", i, rooms[i]["name"])
        for k in ("walk", "ride"):
            row[k] = round(row[k], 3)
        row["routes"] = sorted(travel[i])
        row["passages"] = passages.examples[i]
    for i, row in enumerate(events):
        for kind in list(row):
            row[kind + "_at"] = examples[i, kind]
        if i in responses:
            row["after_use"] = sorted(responses[i].items())
    crossings = [[a, b, n, *examples[a, b]] for (a, b), n in sorted(edges.items())]
    return dict(visits=counts, prompts=events, journeys=total, crossings=crossings, holdings=items,
                thresholds=thresholds(book, passages), stairways=stairways(passages),
                chapters=stories.report(expected), growth=growth, pressure=pressure)


def roadsides(book):
    """Directions on actual signposts. A carving can point to a named
    waymark or home. Several signs can refer to that same destination.
    Neither pointing nor pinning implies the traveler has been there."""
    signs, marks = book["signs"], book["waymarks"]
    arms = [set() for _ in signs]
    require(len({s["key"] for s in signs}) == len(signs), "Repeated sign key")
    sources = defaultdict(list)
    for row in book["fingers"]:
        i, target = int(row["sign"]), int(row["mark"])
        require(0 <= i < len(signs) and -1 <= target < len(marks), "Unknown sign or destination", row)
        require(row["clue"] and row["carving"] and (target == -1 or marks[target]["pointer"]) and
                int(row["points"]) > 0, "Incomplete direction", row)
        require(target not in arms[i], "Same destination twice", signs[i])
        arms[i].add(target)
        sources[target].append(int(signs[i]["key"]))
    for sign, targets in zip(signs, arms, strict=True):
        require(0 < len(targets) == int(sign["arms"]), "Missing direction", sign)
    return dict(sources)


def landscape(book, evidence, walking):
    """One row per game area. Never sum alternate grids of the same place."""
    areas, sites = book["areas"], book["sites"]
    details = [defaultdict(list) for _ in areas]
    for key in ("sites", "dens", "encounters", "fishing"):
        for entry in book[key]:
            details[int(entry["area"])][key].append(int(entry["id"]))
    for key in ("landmarks", "people", "forage", "businesses", "bells"):
        for entry in book[key]:
            area = int(sites[int(entry["site"])]["area"])
            details[area][key].append(int(entry["id"]))
    for i, pair in enumerate(evidence["thresholds"]):
        details[pair["outer"]]["doors"].append(i)
        details[pair["inner"]]["exits"].append(i)
    fronts = []
    for row in book["buildings"]:
        area = int(row["area"])
        exterior = details[area]
        exterior["buildings"].append(int(row["id"]))
        use = row["use"]
        front = dict(area=area, use=use, shape=row["shape"])
        fronts.append(front)
        if use == "submerged":
            front["access"] = "flooded"
            continue
        # The approach is just beyond the near face. Match by position
        # rather than counting a nearby resident or roof as another door.
        matches = []
        for i in exterior["doors"]:
            s = sites[int(book["doors"][i]["site"])]
            x, z = (abs(float(s[k]) - float(row[k])) for k in ("x", "z"))
            w, d = float(row["half_width"]), float(row["half_depth"])
            if row["shape"] == "dome":
                # These quilted domes face the lake at different angles.
                # Check the distance independently of the painted doorstep.
                near = 1 < ((x / w) ** 2 + (z / d) ** 2) <= 1.75 ** 2
            else:
                near = (x < .1 and 0 < z - d <= 1.5) or (z < .1 and 0 < x - w <= 1.5)
            if near:
                matches.append(i)
        if use in ("nets", "fish", "bed", "topsy"):
            require(not matches, "Blocked entrance", row, matches)
            front["access"] = "outdoor service" if use == "bed" else "scenic"
            continue
        require(use in ("street", "lake", "quay", "nest") and len(matches) == 1,
                "Check exterior door", row, matches)
        front.update(access="threshold", door=matches[0])
        pair = evidence["thresholds"][matches[0]]
        require("building" not in pair, "Repeated facade", row)
        pair["building"] = int(row["id"])
    for a, b, *_ in evidence["crossings"]:
        details[a]["toward"].append(b)
        details[b]["from"].append(a)
    for a, variant, samples in walking["layouts"]:
        details[a]["layouts"].append([variant, samples])
    for a, variant, site, n in walking["stands"]:
        details[a]["selectable"].append(site)
    for i, row in enumerate(details):
        row["selectable"] = sorted(set(row["selectable"]))
        row["dispatched"] = [k for k in row["sites"] if evidence["prompts"][k].get("used")]
        row["intro_sites"] = [k for k in row["sites"] if sites[k]["introduction"] == "1"]
        require(row["from"] and row["toward"], "Missing connected doorway", i)
    # Crossings are actual consecutive rooms. Counts include all entrances,
    # including bells and one-way shortcuts. A reverse route may be indirect.
    for direction in ("from", "toward"):
        reached, todo = {0}, [0]
        while todo:
            for neighbor in details[todo.pop()][direction]:
                if neighbor not in reached:
                    reached.add(neighbor)
                    todo.append(neighbor)
        require(len(reached) == len(areas), "Disconnected journey graph", direction,
                sorted(set(range(len(areas))) - reached))
    classes = ["dispatch" if prompt.get("used") else "" for prompt in evidence["prompts"]]
    for _, _, site, _ in walking["stands"]:
        classes[site] = classes[site] or "grid"
    for _, _, site in walking["alternate"]:
        classes[site] = classes[site] or "conditional"
    for site in walking["outer"]:
        classes[site] = classes[site] or "outlying"
    # This is a following person, never a fixed point in the garden. Keep
    # the interactive walkRound fixture separate from the recorded routes.
    for i, evidence_type in enumerate(classes):
        if not evidence_type and i == 992 and sites[i]["name"] == "Your housemate":
            classes[i] = "see tests/together.c walkRound"
    require(all(classes), "No approach identified", [i for i, name in enumerate(classes) if not name])
    return dict(areas=details, access=classes, fronts=fronts, directions=roadsides(book))


# How far a place has got. "open" is only listed. "reviewed" was looked at by itself,
# "sampled" in passing. Accepted, deferred and waiting have to say why.
LOOKED = ("sampled", "reviewed", "revised", "accepted", "deferred", "waiting")


def inspect_places(book, rows, area_records, evidence):
    """Associate a review with a compiled identity, never just a row number."""
    by_place = {}
    for line in rows:
        key, title, owner, status, finding = line.split("\t")
        i = int(key)
        require(0 <= i < len(area_records) and key not in by_place and
                book["areas"][i]["name"] == title, "Unrecognized or repeated place", line)
        require(owner in ("IV.c", "IX.d", "V.h") and status in ("open", "working", *LOOKED)
                and finding.strip() and (finding == "-") == (status == "open"),
                "Missing disposition", line)
        by_place[key] = dict(owner=owner, status=status, finding=None if status == "open" else finding)
    require(len(by_place) == len(area_records), "Missing place review")
    masks = defaultdict(list)
    linked = set()
    for row in book["floors"]:
        a, cols, height = (int(row[k]) for k in ("area", "columns", "rows"))
        mask = row["mask"]
        require(a not in linked and cols > 0 and height > 0 and len(mask) == (cols * height + 3) // 4
                and re.fullmatch("[0-9a-f]+", mask), "Check static floor", a)
        linked.add(a)
        masks[cols, height, mask].append(a)
        area_records[a]["floor"] = int(row["id"])
    require(linked == {i for i, place in enumerate(book["areas"])
                       if place["open_air"] == "0" and i != SEA}, "Missing static floor")
    for i, place in enumerate(area_records):
        place["review"] = by_place[str(i)]

    # A recorded target can be a notice, a possible detour or a way
    # through a shared room. Do not turn the links into prerequisites.
    regional = defaultdict(set)
    for site, stories in evidence["chapters"]["story_sites"].items():
        regional[int(book["sites"][int(site)]["area"])].update(stories)
    for i, group in regional.items():
        area_records[i]["story_targets"] = sorted(group)
    for route, walk in evidence["readings"]["walks"].items():
        for tick, a, speaker, _, text in walk:
            place = area_records[a]
            place.setdefault("first_reading", [route, tick, speaker, text])
            place["readings"] = place.get("readings", 0) + 1
    return [group for group in masks.values() if len(group) > 1]


def read_stories(book, chapters, lines):
    """Keep a reading distinct from recorded completion and player feedback."""
    by_id = {}
    known = {s["id"]: s for s in book["stories"]}
    for line in lines:
        key, title, decision, why, revisit, voice, heard = line.split("\t")
        require(key in known and key not in by_id and known[key]["name"] == title,
                "Stale or repeated story", key, title)
        owner = known[key]["pass"]
        require(owner in ("III.c", "IV.d") and decision in ("keep", "revise") and
                why.strip() and revisit.strip() and voice in ("kept", "changed") and heard.strip(),
                "Missing story decision", key)
        by_id[key] = dict(owner=owner, status="read", decision=decision, finding=why,
                          revisit=revisit, voice=voice, heard=heard)
    require(len(by_id) == len(known), "Missing story reading", sorted(set(known) - set(by_id)))
    for story, record in zip(book["stories"], chapters["records"], strict=True):
        record["review"] = by_id[story["id"]]


def underways(areas, lines):
    """Join contextual readings to the room census by checked ID."""
    remaining = {i for i, room in enumerate(areas) if room["review"]["owner"] == "V.h"}
    places = {}
    for line in lines:
        name, ids, builders, left_behind, danger, history, choice, return_trip, checks = line.split("\t")
        require(name and name not in places and all(s.strip() for s in
                (ids, builders, left_behind, danger, history, choice, return_trip, checks)), "Incomplete structure review", name)
        rooms = [int(v) for v in ids.split()]
        for room in rooms:
            require(room in remaining, "Unknown or repeated chamber", room, name)
            remaining.remove(room)
        places[name] = dict(rooms=rooms, builders=builders, left_behind=left_behind,
                            danger=danger, history=history, choice=choice,
                            return_trip=return_trip, checks=checks.split())
    require(not remaining, "Missing chamber review", sorted(remaining))
    return places


def supply(book):
    """Reverse references by stable item and table IDs. A design link is
    separate from the observed inventory deltas in holdings."""
    links = {k: {int(r["id"]): defaultdict(list) for r in book[k]}
             for k in ("pack", "crops", "spoor", "weapons")}
    for row in book.get("yard_trade", ()):
        site, item, need, count = (int(row[k]) for k in ("site", "item", "need", "count"))
        links["pack"][item]["after_rack"].append([site, need, count])
        links["pack"][need]["for_rack"].append([site, item, count])
    for row in book["deals"]:
        pair = [int(row["stall"]), int(row["row"])]
        if int(row["item"]):
            links["pack"][int(row["item"])][row["verb"].lower()].append(pair)
            if int(row.get("unloaded", 0)):
                links["pack"][int(row["item"])]["after_unloading"].append(pair)
            if step := int(row.get("pocket_stove_step", 0)):
                links["pack"][int(row["item"])]["pocket_stove"].append([*pair, step])
        if int(row["improve"]):
            links["weapons"][int(row["improve"])]["upgrade"].append(pair)
        for j in ("1", "2"):
            if int(row["item" + j]):
                links["pack"][int(row["item" + j])]["material"].append([*pair, int(row["n" + j])])
    for row in book["forage"]:
        links["pack"][int(row["item"])]["gather"].append(int(row["site"]))
    for row in book["jobs"]:
        if int(row["kind"]) == 0:
            item = int(row["item"])
            group, i = ("pack", item) if item < 100 else ("crops", item - 100)
            links[group][i]["jobs"].append([int(row["id"]), int(row["quantity"])])
    for row in book["club_work"]:
        for j in ("1", "2"):
            if int(row["n" + j]):
                entry = links[row["source"]][int(row["input" + j])]
                entry["club_work"].append([int(row["id"]), int(row["n" + j])])
    for row in book["furniture"]:
        for j in ("1", "2"):
            if int(row["item" + j]):
                entry = links["pack"][int(row["item" + j])]
                entry["furniture"].append([int(row["id"]), int(row["n" + j])])
    for row in book["repairs"]:
        if int(row["item"]):
            links["pack"][int(row["item"])]["repairs"].append(int(row["id"]))
    for row in book["dishes"]:
        for key in ("first", "second", "third"):
            if int(row[key]):
                r = book["larder"][int(row[key]) - 1]
                require(r["id"] == row[key], "Unordered ingredient", r)
                links[r["source"]][int(r["input"])]["dishes"].append(int(row["id"]))
    return links


def presentation(book, runs):
    # No assumptions about how long a person spends on a page. Values are
    # simulation ticks spent on the named screen at the *start* of a step.
    header = re.sub(r"//[^\n]*", "", Path("src/game/game.h").read_text())
    limits = book["format"][0]

    def names(first, last, size):
        blocks = re.findall(r"enum\s*\{([^{}]+)\}", header)
        body, = [b for b in blocks if b.strip().startswith(first)]
        entries = [v.strip() for v in body.strip().rstrip(",").split(",")]
        require(entries[0] == first and entries[-1] == last and len(entries) == int(limits[size]),
                "Check the compiled range", size)
        entries[0] = first.split()[0]
        require(all(v.isidentifier() for v in entries) and len(set(entries)) == len(entries),
                "Check the presentation identities", size)
        return entries

    pages = names("TITLE", "BUTTON_PAGE", "pages")
    require(pages[PLAY] == "PLAY" and pages[TALK] == "TALK", "Changed play or dialogue mode")
    for route, run in runs.items():
        require(all(0 <= int(i) < len(pages) for i in run["pages"]) and
                sum(run["pages"].values()) == run["ticks"], "Unknown page", route)
    # The score has designated indices, independent of the order of the notes.
    score = (BUILD / "score.h").read_text()
    cues = {}
    offset = 0
    for key, start, length, samples in re.findall(r"^\[(M_\w+)\]=\{(\d+),(\d+),(\d+)\},$", score, re.M):
        require(int(start) == offset and int(length) > 0 and int(samples) > 0 and key not in cues,
                "Incomplete or repeated music", key)
        cues[key] = [int(length), int(samples)]
        offset += int(length)
    require(len(cues) == len(book["themes"]) == int(limits["themes"]) and
            set(cues) == {v["key"] for v in book["themes"]}, "Unmatched score")
    return dict(pages=pages, effects=names("UI = 1", "BAND_NOTE", "effects"), music=cues)


def neighbors(book, readings, prompts):
    """Join by site. A shared lectern, judge or creature is not a speaker ID."""
    day, = book["calendar"]
    ticks = int(day["day"])
    paths = defaultdict(list)
    owners = {}
    bodies = {int(s["id"]) for s in book["sites"] if int(s["actor"]) >= 0}
    for r in book["rounds"]:
        site = int(r["site"])
        require(site not in owners and 0 <= site < len(book["sites"])
                and r["body"] == book["sites"][site]["actor"], "Wrong body", site)
        owners[site] = r
    require(bodies <= owners.keys(), "Unlisted bodies", bodies - owners.keys())
    for move in book["hours"]:
        site, wet = int(move["site"]), int(move["porch"])
        require(site in owners and wet in (0, 1), "No schedule owner", site)
        path = paths[site, wet]
        start = int(path[-1]["until"]) if path else 0
        require(start == int(move["tick"]) < int(move["until"]) <= ticks
                and move["caption"].strip(), "Broken working day", site, start)
        path.append(move)
    for site, owner in owners.items():
        for wet, key in enumerate(("ordinary", "porch")):
            path = paths[site, wet]
            require(len(path) == int(owner[key]) and
                    (not path or int(path[-1]["until"]) == ticks), "Missing stop", site, key)
    seats, people = {}, {}
    for i, p in enumerate(book["people"]):
        site = int(p["site"])
        if site not in seats:
            seats[site] = dict(folio=[], pages=set(), used=prompts[site].get("used_at"),
                               round=int(owners[site]["id"]) if site in owners else None)
        seats[site]["folio"].append(i)
        people[p["name"]] = i
    for visit in readings["walks"].values():
        for _, _, site, _, page in visit:
            if site in seats:
                seats[site]["pages"].add(page)
    for seat in seats.values():
        seat["pages"] = sorted(seat["pages"])

    # A small reading list of connected work. Name the actual dependency,
    # not an inferred relationship from standing near one another.
    examples = [
        ("Iris", "Hobb", "Return with Penny and reopen the wagon", "caravan"),
        ("Jemima", "Pip", "Unload the cart before a new lid", "settingchecks"),
        ("Pip", "Ivi", "After a design, felt protects the duck", "settingchecks"),
        ("Vico", "Marn", "Onions on the market round", "settingchecks"),
        ("Marn", "Pip", "Yard or porch in a shower", "settingchecks"),
        ("Kit", "Maud", "Third cup and thanks", "thirdcup"),
        ("Bess", "Maud", "Third cup and thanks", "thirdcup"),
        ("Nettle", "Brim", "Knot and the spoon net", "money"),
        ("Twill", "Madder", "Mend the tune and hang a bell", "money"),
        ("Lull", "Nibble", "Bedtime wool and scarves", "money"),
        ("Brock", "Dot", "Leave a bowl and take a shift", "driverchecks"),
    ]
    edges = []
    for left, right, change, test in examples:
        require(all(sum(p["name"] == n for p in book["people"]) == 1 for n in (left, right)),
                "Ambiguous neighbor", left, right)
        edges.append(dict(left=people[left], right=people[right], change=change,
                          check=f"tests/{test}.c"))
    return dict(sites=seats, connections=edges)


def assemble(source, walk, spans, routes, spoken):
    book = tables(source)
    links(book)
    walking = grid(walk, len(book["areas"]), len(book["sites"]))
    readings = Readings(spoken, routes, book)
    evidence = journeys(spans, book, routes, readings)
    evidence["readings"] = readings.report()
    evidence["neighbors"] = neighbors(book, evidence["readings"], evidence["prompts"])
    atlas = landscape(book, evidence, walking)
    reviews = Path(__file__).with_name("rooms.tsv").read_text(encoding="utf-8").splitlines()
    atlas["same_floor"] = inspect_places(book, reviews[1:], atlas["areas"], evidence)
    stories = Path(__file__).with_name("stories.tsv").read_text(encoding="utf-8").splitlines()
    read_stories(book, evidence["chapters"], stories[1:])
    chambers = Path(__file__).with_name("underways.tsv").read_text(encoding="utf-8").splitlines()
    atlas["underways"] = underways(atlas["areas"], chambers[1:])
    return dict(tables=book, **walking, **evidence, **atlas, supply=supply(book),
                presentation=presentation(book, evidence["journeys"]))


def record(*walkfiles):
    subprocess.run(["bash", "tools/trace.sh", "--verify"], check=True)
    routes = ["adventure", *Path("tests/routes.txt").read_text().split()]
    source = subprocess.check_output([BUILD / "ledger"], text=True)
    if not walkfiles:
        with tempfile.TemporaryDirectory() as tmp:
            walk = subprocess.check_output([BUILD / "adventure", tmp, "ledger-grid"], text=True)
    else:
        walk = "".join(f.read_text() for f in walkfiles)
    with (BUILD / "visits.tsv").open() as spans, (BUILD / "spoken.tsv").open() as spoken:
        return assemble(source, walk, spans, routes, spoken)


def write(path, result):
    data = (json.dumps(result, ensure_ascii=False, separators=(",", ":"), sort_keys=True) + "\n").encode()
    path = Path(path)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        f.write(gzip.compress(data, mtime=0))
    Path(f.name).replace(path)


if __name__ == "__main__":
    report = record()
    write(BUILD / "ledger.json.gz", report)
    print("Ledger:", len(report["visits"]), "areas with ordinary play and departures,",
          len(report["crossings"]), "directed links,", len(report["journeys"]), "controller journeys")
