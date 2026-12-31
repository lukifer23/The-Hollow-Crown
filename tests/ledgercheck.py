"""Use the native walker's own samples, or generate once for make ledger."""
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ledger
from storygraph import Stories, measures


def regressions(report):
    ids = {int(r["id"]): r["name"] for r in report["tables"]["pack"]}
    # The first seven are the original valley items, regardless of display order.
    assert ids == dict(enumerate(("Sun tea", "Starbloom", "River trout", "Honeycomb", "Sky glass",
                                  "Honey cordial", "Trout supper", "Hushfin", "Stair eel", "Bell soup"), 1))
    edges = {(a, b) for a, b, *_ in report["crossings"]}
    for a, b in ((3, 64), (0, 65), (41, 43)):
        assert {(a, b), (b, a)} <= edges, (a, b)
    assert report["prompts"][554]["talk"] >= 2  # Water, continue and inspect again.
    for crop in (1, 2):
        sample = report["holdings"]["crops"][crop]
        assert sample["held_at_continue"][3] == 2
        assert sample["gained_at"][0] == sample["held_at_continue"][0] == "muddyknees"
        assert sample["gained_at"][1] < sample["held_at_continue"][1] < sample["lost_at"][1]
    assert report["holdings"]["club_work"][0]["held_at_continue"][0] == "muddyknees"
    for k in ("tricks", "pets", "hands", "skills"):
        assert all("held_at_continue" in sample for sample in report["holdings"][k].values()), k
    # Requests for magic at the rain tub must not all count as ordinary visits.
    tub = report["prompts"][310]
    assert 0 < tub["used"] < tub["pressed"]
    assert {a for a, v, i in report["alternate"] if i == 498} == {ledger.COAST}
    assert {v for a, v, i in report["alternate"] if i == 498} == {0, 1}
    assert {v for a, v, i, n in report["stands"] if i == 416} == {2, 3}
    assert [row["name"] for row in report["tables"]["companions"]] == ["Reed", "Cinder"]
    assert all("held_at_continue" in x for x in report["holdings"]["companions"].values())
    assert report["supply"]["crops"][2]["club_work"] == [[0, 2]]
    assert [58, 3] in report["supply"]["crops"][2]["jobs"]
    assert report["supply"]["pack"][5]["club_work"] == [[1, 3]]
    bottle, = [r for r in report["tables"]["deals"] if int(r["unloaded"])]
    assert (bottle["name"], bottle["verb"], int(bottle["item"]), int(bottle["coins"])) == (
        "Vico's market", "Buy", 6, -12)
    supply = report["supply"]["pack"][6]
    assert supply["after_unloading"] == supply["buy"] == [[int(bottle["stall"]), 4]]
    stove = [r for r in report["tables"]["deals"] if int(r["pocket_stove_step"])]
    assert [int(r["pocket_stove_step"]) for r in stove] == [1, 2, 3]
    for step, r in enumerate(stove, 1):
        key = [int(r["stall"]), int(r["row"]), step]
        assert report["supply"]["pack"][int(r["item"])]["pocket_stove"] == [key]
    cart, = report["tables"]["yard_trade"]
    site = int(cart["site"])
    assert "Cooper" in report["tables"]["sites"][site]["name"]
    assert supply["after_rack"] == [[site, 4, 2]]
    assert report["supply"]["pack"][4]["for_rack"] == [[site, 6, 2]]
    assert all(v["from"] and v["toward"] for v in report["areas"])
    assert report["areas"][ledger.SEA]["sites"] == []
    for k in ("skills", "pack", "trails", "oddities"):
        assert all(report["holdings"][k].values()), k


    pages = {int(i) for row in report["journeys"].values() for i in row["pages"]}
    assert pages == set(range(len(report["presentation"]["pages"])))
    records = report["chapters"]["records"]
    assert len(records) == len(report["tables"]["stories"])
    readings = Path("tools/stories.tsv").read_text(encoding="utf-8").splitlines()[1:]
    source = report["tables"]
    for broken, why in ((readings[:-1], "Missing story reading"),
                        (readings + readings[:1], "Stale or repeated story"),
                        ([readings[0].split("\t")[0] + "\tWrong\tkeep\ta\tb\tkept\tc"] +
                         readings[1:], "Stale or repeated story")):
        rejects(why, ledger.read_stories, source, report["chapters"], broken)
    overlap = [dict(source["jobs"][0], name=source["stories"][0]["name"].upper()), *source["jobs"][1:]]
    rejects("Ambiguous work title", ledger.links, dict(source, jobs=overlap))
    for s, record in zip(source["stories"], records, strict=True):
        decision = record["review"]
        assert decision["owner"] == s["pass"] and decision["status"] == "read"
        assert decision["decision"] in ("keep", "revise") and decision["finding"] and decision["revisit"] and decision["heard"]
        assert record["first_finish"]
    work = {j["method"]: j for j in source["jobs"] if int(j["kind"]) == 4}
    for name, weapon, marks in (("den", 1, 3), ("patrol", 1, 3), ("sketch", 0, 3),
                                ("parade", 1, 1), ("bridge or bout", 0, 1)):
        assert (int(work[name]["needs_weapon"]), int(work[name]["mark"])) == (weapon, marks)
    for i, x in enumerate(records):
        assert x.get("visible") and x.get("tracked") and x.get("finished_on"), i
        assert not (x["indirect"] or x["retired"] or x["no_witnessed_exit"]), i
    # Learning the bell first changes Wick's last errand. Both paths pay once.
    wick = records[13]
    last = [edge for edge in wick["changes"] if edge[1] in wick["ends"]]
    assert len(last) == 2 and len(wick["ends"]) == 1
    assert {x[3] for x in last} == {"forest", "eightdoors"}
    assert {wick["stages"][x[0]][2] for x in last} == {"Tell Wick about the bell", "Find the lamplighter"}
    assert all(x[7:] == [102, 102, 40, 18] for x in last)
    known = report["holdings"]["people"]
    for i, person in enumerate(report["tables"]["people"]):
        assert known[i]["gained"] and report["prompts"][int(person["site"])]["used"], i
        if person["role"] == "Show judge":
            assert known[i]["held_at_continue"][0] == "muddyshow"
    addresses = report["holdings"]["addresses"]
    for i in (124, 125, 128, 129, 130, 155):
        assert len(addresses[i]["sites"]) >= 2 and addresses[i]["held_at_continue"], i


def treasures(report):
    book = report["tables"]
    assert len({o["code"] for o in book["outfits"]}) == len(book["outfits"])
    assert all(o["source"] and o["benefit"] and o["carry"] != "none" for o in book["outfits"])
    for key, cols in ledger.FIND_SITES.items():
        for i, row in enumerate(book[key]):
            seen = report["holdings"][key][i]
            route = [(step, place) for name, _, step, place in seen["finds"] if name == "treasures"]
            assert route == [(n, int(row[c])) for n, c in enumerate(cols, 1)], row
            assert seen["held_at_continue"][-1] == len(cols), row
    # A prop index can also be a real site, in the very same area.
    # A swapped trail can even name a different valid hiding place.
    first, second, *rest = book["trails"]
    wrong = dict(first, first_site=book["hiding_places"][0]["id"])
    rejects("Missing or repeated hiding place", ledger.links, dict(book, trails=[wrong, second, *rest]))
    found = int(first["first_site"])
    rejects("Wrong discovery site", ledger.changed, ledger.account(book), {}, "trails/0/0/1",
            "sample", 32, int(book["sites"][found]["area"]), ledger.PLAY,
            book, int(first["second_site"]))


def rejects(fragment, fn, *args):
    try:
        fn(*args)
    except ValueError as error:
        if fragment in str(error):
            return
        raise
    raise AssertionError("Unnoticed " + fragment)


def stories():
    # One detour, one legitimate return, a simultaneous finish and an
    # unseen way out. Neither the return nor the gap proves a softlock.
    route = "windows"
    book = {"stories": [0, 1], "sites": [0, 1]}
    start = "+0\x1f0/1/1/0/0/First\x1f1/0/2/-1/0/Second"
    def enter(graph, page, tick=1, load=False):
        graph.visit(route, tick, -1 if tick == 1 or load else 0, 0, 0, 0, -1, -1, load, page)

    for page, why in (("", "Missing story snapshot"),
                      (start.split("\x1f1")[0], "Partial story"),
                      (start.replace("+0", "+2"), "Unknown tracked"),
                      (start.replace("1/0/2/", "0/0/2/"), "Invalid story entry"),
                      (start.replace("1/0/2/", "-1/0/2/"), "Invalid story entry"),
                      (start.replace("/-1/", "/2/"), "Invalid story entry"),
                      (start.replace("/-1/", "/-2048/"), "Invalid story entry")):
        rejects(why, enter, Stories(book), page)
    for redirect, field in (("0/1/1/0/1", "indirect"), ("0/1/0/0/0", "retired")):
        broken = Stories(book)
        enter(broken, start)
        enter(broken, "=0\x1f" + redirect + "/Diversion", 2)
        close = "=1\x1f1/1/0/0/1/Done"
        if field == "indirect":
            close += "\x1f0/1/0/-1/0/Home"
        enter(broken, close, 3)
        assert broken.report([route])["records"][1][field] == [[0, route, 2, 0, 0]]
    graph = Stories(book)
    enter(graph, start)
    rejects("Stale story delta", enter, graph, "=0\x1f0/1/1/0/0/First", 2)
    rejects("Changed story on Continue", enter, graph, "=0\x1f0/1/3/1/0/Outside", 2, True)
    enter(graph, "=0", 2, True)
    enter(graph, "=0\x1f0/1/3/1/0/Outside", 3)
    enter(graph, "=1\x1f0/1/1/0/0/First", 4)
    enter(graph, "=1\x1f0/1/0/-1/0/Home\x1f1/1/0/0/1/Done", 5)
    a, b = graph.report([route])["records"]
    assert a["same_step"] == [1] and b["same_step"] == [0]
    assert b["redirects"] == [[0, route, 1, 0, 0]] and not b["retired"]
    assert not a["always_earlier"] and not b["sometimes_earlier"]
    assert a["returns"] == [[0, 1], [1, 0]] and a["forks"] == [0]
    assert not a["no_witnessed_exit"] and b["discovered"] == [route, 5, 0]
    rejects("Story undone", enter, graph, "=1\x1f1/1/1/0/1/Again", 6)
    info = measures([(0,), (1,), (2,), (1,)], [(1, 2), (2, 1), (3, 0)])
    assert info["no_witnessed_exit"] == [1, 2]


def spoken_pages(report):
    data = report["readings"]
    walks = data["walks"]
    text = data["text"]

    def at(route, site):
        return [text[number][1] for tick, area, here, mode, number in walks[route] if here == site]
    # Bridge, Joss, the clasp. Verify lines shown, in order, including
    # the ordinary revisit after earning the reward.
    first, back = at("ride", 10)
    assert "Rowan came this way" in first and "keeper" not in first
    assert "keeper's chain" in back
    assert "up and down." in at("tideletter", 249)[0]
    assert "Thursdays" in at("keeper", 249)[-1]
    clasp, list_again = at("lowcrypt", 309)
    assert "rounded up." in clasp and "always here." in list_again and list_again.endswith("warm click.")
    print("PASS", sum(map(len, walks.values())), "readings on", sum(map(bool, walks.values())),
          "routes,", len(text), "distinct headings and lines")

    sample = "ride\t5\t0\t10\t0\tGlass tracks\tSomething in the glass.\n"
    def trial(*rows):
        return ledger.Readings(iter((ledger.Readings.columns, *rows)), ["ride"], report["tables"])
    rejects("Reading out of order", trial, sample, sample)
    rejects("Unknown reading", trial, sample.replace("ride", "return"))
    rejects("Reading after the walk", trial(sample).report)
    rejects("Wrong speaker", trial(sample).match, "ride", 5, 0, 0, 2, 3, 11)
    rejects("No open page", trial(sample).match, "ride", 6, 0, 0, 2, 2, -1)
    again = trial(sample)
    again.match("ride", 6, 0, 0, 3, 2, -1)
    again.boundary("ride", 6, [(4, 0, 1)])
    assert again.report()["text"][0][0] == "Glass tracks"
    assert again.report()["changes"] == {}  # A later step, even on the same page.
    fresh = trial(sample)
    fresh.match("ride", 5, 0, 0, 2, 3, 10)
    fresh.boundary("ride", 5, [(4, 0, 1)])
    assert fresh.report()["changes"] == {"ride": [(0, [(4, 0, 1)])]}

    # Three stories move on the same tick as one visit to Talla. Count
    # all three, without treating the page as three conversations.
    row, = [changes for i, changes in data["changes"]["ride"]
            if text[walks["ride"][i][-1]][0] == "Talla  /  Smith" and len(changes) == 3]
    assert sorted(row) == [(9, 0, 1), (11, 0, 1), (67, 0, 1)]
    for route, changes in data["changes"].items():
        indices = [i for i, _ in changes]
        assert indices == sorted(set(indices)) and 0 <= indices[0] <= indices[-1] < len(walks[route])
        for _, edges in changes:
            assert all(a != b and 0 <= q < len(report["tables"]["stories"]) for q, a, b in edges)

    # One shared line, one echo, one repeated phrase under the same name.
    same = "I have a little boat beside the river."
    near = "I have a little boat beside the gate."
    assert ledger.echoes([("Pier", same), ("Bank", same), ("Jetty", near)]) == {
        "same": [[0, 1]], "shared_seven": [(0, 1, 2)]}
    assert ledger.echoes([("Pier", same), ("Pier", near)])["shared_seven"] == []
    assert ledger.echoes([("Pier", same), ("Gate", near.replace("the gate", "a gate"))])["shared_seven"] == []
    print("PASS", sum(map(len, data["changes"].values())), "readings with simultaneous stage changes,",
          len(data["echoes"]["same"]), "exact and", len(data["echoes"]["shared_seven"]), "phrase groups")


def check_doors(report):
    source = report["tables"]
    pairs = report["thresholds"]
    rows = Path("tools/rooms.tsv").read_text(encoding="utf-8").splitlines()[1:]
    blank = [{} for _ in source["areas"]]
    for bad in (rows[:-1], rows + rows[:1], [rows[0].replace("Hearthvale", "Odd"), *rows[1:]]):
        rejects("place" if len(bad) < len(rows) else "Unrecognized or repeated place",
                ledger.inspect_places, source, bad, blank, report)
    wrong = rows[0].split("\t")
    wrong[3] = "complete"
    rejects("Missing disposition", ledger.inspect_places, source, ["\t".join(wrong), *rows[1:]], blank, report)
    rejects("Missing static floor", ledger.inspect_places,
            dict(source, floors=source["floors"][:-1]), rows, blank, report)
    rooms = report["areas"]
    assert sum(r.get("readings", 0) for r in rooms) == sum(map(len, report["readings"]["walks"].values()))
    for group in report["same_floor"]:
        assert len(group) > 1
        assert len({source["floors"][rooms[i]["floor"]]["mask"] for i in group}) == 1
    seen = {row["kind"] for row in source["doors"]}
    assert {"home", "inn", "workshop", "trade", "village", "visit", "post", "chute"} <= seen
    for pair, row in zip(pairs, source["doors"], strict=True):
        a, b = pair["outer"], pair["inner"]
        assert pair["enter"] and pair["leave"], row
        assert rooms[b]["review"]["status"] in ledger.LOOKED or row["kind"] == "post"
        assert int(row["id"]) in report["areas"][a]["doors"]
        assert int(row["id"]) in report["areas"][b]["exits"]
        # Hop Hill -> office -> Old Post Road is a through journey.
        # The direct exit and immediate return are exercised in sorting().
        if source["areas"][b]["name"] != "The Sorting Office":
            assert {"direct", "continued", "reverse_direct", "reverse_continued"} & pair.keys(), row
    fronts = report["fronts"]
    for row, front in zip(source["buildings"], fronts, strict=True):
        assert row["use"] == front["use"] and int(row["area"]) == front["area"]
        if front["access"] == "threshold":
            assert pairs[front["door"]]["building"] == int(row["id"])
        else:
            assert "door" not in front
    # Keep the original three sets pinned independently of the new joins.
    assert {pair["building"] for pair in pairs if "building" in pair} == {
        int(row["id"]) for row in source["buildings"] if row["use"] in ("street", "lake", "quay", "nest")}
    for use, kinds in (("street", {"village", "inn", "training", "home"}),
                       ("lake", {"visit"}), ("quay", {"visit"}), ("nest", {"visit"})):
        assert kinds == {source["doors"][f["door"]]["kind"] for f in fronts if f["use"] == use}
    for use in ("nest", "quay"):
        real = next(row for row in source["buildings"] if row["use"] == use)
        rejects("Blocked entrance", ledger.landscape,
                dict(source, buildings=[dict(real, use="nets")]), report, report)
    arms = source["fingers"]
    rejects("Missing direction", ledger.roadsides, dict(source, fingers=arms[:-1]))
    rejects("Same destination twice", ledger.roadsides, dict(source, fingers=arms + arms[:1]))
    rejects("Unknown sign or destination", ledger.roadsides,
            dict(source, fingers=[dict(arms[0], mark=str(len(source["waymarks"])))]))

    # Returning to the same town on another road, or using a bell to
    # arrive at the same address, is no evidence of taking this door.
    row = source["doors"][0]
    a, b = pairs[0]["outer"], pairs[0]["inner"]
    door, back = int(row["site"]), int(row["exit"])
    single = dict(source, doors=[row])
    for entered, left in ((door, -1), (-1, back), (door, back), (door, door)):
        trace = ledger.Passages()
        trace.observe("call", 10, a, b, False, entered)
        trace.observe("call", 15, -1, b, True)
        trace.observe("call", 20, b, a, False, left)
        event, = ledger.thresholds(single, trace)
        assert ("continued" in event) == (entered == door and left == back)
        assert "direct" not in event and "reverse_direct" not in event
        trace.observe("call", 30, a, b, False, door)
        event, = ledger.thresholds(single, trace)
        assert ("reverse_direct" in event) == (left == back)
    rejects("Wrong room for visit", ledger.thresholds, dict(source, doors=[dict(row, host=door)]), trace)
    rejects("Repeated door", ledger.thresholds, dict(source, doors=[row, row]), trace)
    missing = dict(source["buildings"][0], x="9999", z="9999")
    rejects("Check exterior door", ledger.landscape, dict(source, buildings=[missing]), report, report)


def check_underways(report):
    places = report["areas"]
    lines = Path("tools/underways.tsv").read_text(encoding="utf-8").splitlines()[1:]
    rejects("Missing chamber review", ledger.underways, places, lines[:-1])
    parts = lines[0].split("\t")
    parts[0] += " again"
    rejects("Unknown or repeated chamber", ledger.underways, places, lines + ["\t".join(parts)])
    parts[1] = "0"
    rejects("Unknown or repeated chamber", ledger.underways, places, lines + ["\t".join(parts)])
    # Nobody gets to skip who built it, what they left or what's still dangerous.
    for column in (2, 3, 4):
        blank = lines[0].split("\t")
        blank[column] = " "
        rejects("Incomplete structure review", ledger.underways, places, ["\t".join(blank)] + lines[1:])
    words = dict(OLD_WAITING="bench", DAMP="damp", CAMP="camp", DESK="desk", TOOLS="tools", OLD_LARDER="larder", SPEARS="spears",
                 OLD_ARMS="armor", NAMES="names", ROLLS="rolls", LOCKWORK="jammed lock", BARRICADE="barricade", NARROW_BED="bed", RANGE="range")
    pieces = [(int(a), kind) for a, kind in
              re.findall(r"^    \{(\d+), \w+, (\w+),", Path("src/render/leftbehind.inc").read_text(), re.M)]
    furnished = {room for room, _ in pieces}
    for name, group in report["underways"].items(): # What it says is there is there, and the other way about
        there = {words[kind] for room, kind in pieces if room in group["rooms"]}
        said = {word for word in words.values() if word in group["left_behind"].lower()}
        if name not in ("Thorn Court", "Hushwater", "Citadel", "Bellwater accounts"): # They talk about what was there already
            assert there == said, (name, there ^ said)
    ruins = {room for group in report["underways"].values() for room in group["rooms"]}
    print("Left behind in", len(furnished & ruins), "of", len(ruins), "rooms beneath the kingdom, and", sorted(furnished - ruins))
    for group in report["underways"].values():
        assert all(places[i]["review"]["status"] in ledger.LOOKED for i in group["rooms"])
        assert set(group["checks"]) <= set(report["journeys"]), group
    # The same two interactions can serve more than one floor. A
    # different recording, or arriving by bell, cannot supply the return.
    t = ledger.Passages()
    t.observe("a", 3, 1, 2, False, 5)
    t.observe("a", 6, 2, 1, False, 8)
    t.observe("b", 8, 1, 3, False, 5)
    t.observe("b", 10, 3, 1, False)
    t.observe("c", 11, 3, 1, False, 8)
    t.observe("d", 14, 4, 1, False, 9)
    t.observe("d", 16, 1, 1, True)
    t.observe("d", 20, 1, 4, False, 7)
    pairs = {(row["origin"], row["destination"]): row["returns"] for row in ledger.stairways(t)}
    assert pairs[1, 2] == [dict(site=8, when="direct", route="a", ticks=[3, 6])]
    assert pairs[4, 1] == [dict(site=7, when="continued", route="d", ticks=[14, 20])]
    assert not pairs[1, 3] and not pairs[3, 1]
    witness = report["tables"]["sites"]
    assert any(witness[step["site"]]["area"] == "35" for step in report["stairways"])
    print("PASS distinct thresholds,", len(report["stairways"]), "observed actions between areas,",
          len(report["underways"]), "groups beneath the kingdom")


def check_neighbors(report):
    book, people = report["tables"], report["neighbors"]["sites"]
    seats = {tuple(book["people"][i]["name"] for i in row["folio"]): row
             for row in people.values()}
    assert sorted(i for row in seats.values() for i in row["folio"]) == list(range(len(book["people"])))
    assert len(seats["Lull", "Old Moss"]["folio"]) == 2
    assert len([seat for seat in seats if "Mrs. Puddle" in seat and len(seat) == 6]) == 1
    assert seats["Orrin",]["used"] and seats["Orrin",]["pages"]
    outcomes = {}
    pages = report["presentation"]["pages"]
    for site, prompt in enumerate(report["prompts"]):
        uses = prompt.get("after_use", [])
        assert sum(count for _, count in uses) == prompt.get("used", 0)
        assert all(count > 0 and 0 <= page < len(pages) for page, count in uses)
        if site in people:
            for i in people[site]["folio"]:
                outcomes[book["people"][i]["name"]] = {pages[page] for page, _ in uses}
    for name in ("Brim", "Madder", "Pop", "Nibble", "Fudge"):
        assert "SWEET_COUNTER" in outcomes[name]
    assert {"CASE_PAGE", "QUAY_PAGE"} <= outcomes["Venn"]
    assert "AUDIENCE_PAGE" in outcomes["Veska"] and "HAUL_PAGE" in outcomes["Jemima"]
    assert "PLAY" in outcomes["The small clouds"]  # A correct step in line can be a note.
    assert all(Path(entry["check"]).is_file() for entry in report["neighbors"]["connections"])
    rounds = book["rounds"]
    assert all(people[int(r["site"])]["round"] == int(r["id"]) for r in rounds)
    assert {r["name"].split()[0] for r in rounds if int(r["porch"])} == {"Pip", "Marn"}
    assert int(rounds[seats["Maud",]["round"]]["ordinary"]) > 0
    assert rounds[seats["Orrin",]["round"]]["ordinary"] == "0"
    # Two individually valid slices cannot leave even one tick unowned.
    hours = book["hours"]
    gap = dict(hours[1], tick=str(int(hours[1]["tick"]) + 1))
    rest = report["readings"], report["prompts"]
    rejects("Broken working day", ledger.neighbors,
            dict(book, hours=[hours[0], gap, *hours[2:]]), *rest)
    rejects("Missing stop", ledger.neighbors, dict(book, hours=hours[:-1]), *rest)
    print("PASS Ledger,", len(people), "folio sites,", sum(len(r["folio"]) > 1 for r in people.values()),
          "shared,", sum(not r["pages"] for r in people.values()), "without a recorded TALK page,",
          len(hours), "schedule intervals")


def bad_inputs(report):
    rejects("repeated identity", ledger.tables, "#areas\tid\n0\n0\n")
    # Missing the single stairs route, blank samples or a truncated walk.
    text = "".join(f"Grid\t{i}\t0\t1\n" for i in range(48) if i != 12)
    rejects("Incomplete walking test", ledger.grid, text, 48, 2)
    rejects("Missing tide", ledger.grid, text + "End\t48\t2\n", 48, 2)
    rejects("outside the foot grid", ledger.grid, text.replace("Grid\t3\t0\t1\n", ""), 48, 2)
    rejects("Bad prompt", ledger.grid, text + "Stand\t0\t0\t2\t1\n", 48, 2)
    source = report["tables"]
    # Two edges found in different saves must never pass for a round trip.
    log = ledger.Passages()
    log.observe("way", 2, 4, 5, False)
    log.observe("way", 5, -1, 5, True)
    log.observe("way", 8, 5, 4, False)
    log.observe("way", 9, 4, 9, False)
    assert log.examples[5] == {"out_and_back_continued": ["way", 4, 2, 8, 4]}
    assert log.examples[4] == {"revisit_continued": ["way", 2, 8], "through": ["way", 5, 8, 9, 9]}
    for route, room, loaded in (("way", 1, True), ("way", 9, False), ("home", 9, True)):
        here = ledger.Passages()
        here.observe("way", 2, 4, 9, False)
        here.observe(route, 3, -1, room, loaded)
        here.observe(route, 4, room, 4, False)
        assert not here.examples
    for room, visit in zip(report["tables"]["areas"], report["visits"]):
        assert any(not k.startswith("revisit") for k in visit["passages"]), room["name"]
    assert report["visits"][9]["passages"]["out_and_back_continued"][1::3] == [8, 8]
    assert report["pressure"].keys() == report["journeys"].keys()
    ram = [row for row in report["pressure"]["turnbell"]
           if source["encounters"][row[0]]["name"] == "Gate ram"]
    assert any(row[4] for row in ram) and any(row[3] and row[5] for row in ram)
    # Two enemies can be signalling on the same pre-input tick.
    roster = [{"area": "1"}, {"area": "1"}, {"area": "2"}]
    def signals(row, page=ledger.PLAY):
        return ledger.warnings(row, roster, 1, 60, 12, page)
    swing = "0/49/8/1/6/2/0"
    rush = "1/52/9/0/0/0/1"
    assert signals(swing + " " + rush) == [[0, 49, 8, 1, 6, 2, 0], [1, 52, 9, 0, 0, 0, 1]]
    rejects("Wrong warning source", signals, swing + " " + swing)
    rejects("Wrong warning source", signals, "2" + swing[1:])
    rejects("Wrong warning source", signals, swing, -1)
    rejects("Invalid warning span", signals, swing.replace("49", "48"))
    rejects("Invalid warning span", signals, rush.replace("52", "53"))
    rejects("Invalid warning span", signals, rush.replace("/9/", "/0/"))
    rejects("Invalid warning span", signals, swing.replace("/6/", "/9/"))
    rejects("Invalid warning", signals, swing[:-1])
    sword = {11: 19}
    line = "400/9/16/11/6/4/45/2/35/0/0/0/0/0"
    assert ledger.strength(line, sword)[6] == 45
    for wrong, reason in (("16", "Wrong level"), ("45", "Wrong base hit"), ("35", "Premature style")):
        rejects(reason, ledger.strength, line.replace(wrong, "0"), sword)
    altered = dict(source, deals=[dict(source["deals"][0], item="99999")])
    rejects("Unknown goods", ledger.links, altered)
    bad_plan = dict(source["club_work"][0], input2="9999")
    rejects("Unknown club ingredient", ledger.links, dict(source, club_work=[bad_plan]))
    bad_meal = dict(source["larder"][0], source="dishes")
    rejects("Unknown larder item", ledger.links, dict(source, larder=[bad_meal]))
    # Independently of trace identity, a malformed visit may not count.
    row = "test\t4\t4\t0\t0\t2\t2\t0\t-1\t-1\t-1\t0\t0\t0\t0\t0\t-1\t"
    for change, message in ((row, "No ordinary visit or exit"),
                            (row.replace("4\t4", "5\t4"), "Missing span"),
                            (row.replace("4\t0\t0", "4\t0\t65535"), "Unknown room"),
                            (row[:-3] + "0\t", "Invalid action"),
                            (row + "R", "Unexpected Continue"),
                            (row + "addresses/0/0/99999", "Unknown address"),
                            (row.replace("-1\t0\t0\t0\t0\t0\t-1", "-1\t0\t0\t1\t0\t0\t-1"), "Missing story checkpoint"),
                            (row + "pack/0/0/1", "Unknown change")):
        rejects(message, ledger.journeys, [change + "\t\t\t"], source, ["test"])


if __name__ == "__main__":
    if not __debug__ or len(sys.argv) not in (1, 3):
        raise SystemExit("Expected assertions and both the inland and coastal tables from the native run")
    result = ledger.record(*map(Path, sys.argv[1:]))
    spoken_pages(result)
    regressions(result)
    treasures(result)
    check_doors(result)
    check_underways(result)
    check_neighbors(result)
    bad_inputs(result)
    stories()
    ledger.write(ledger.BUILD / "ledger.json.gz", result)
    print("PASS Ledger,", len(result["visits"]), "areas with visits and departures,",
          len(result["crossings"]), "directed links,",
          sum(j.get("checked_loads", 0) for j in result["journeys"].values()),
          "inventory comparisons on Continue")
