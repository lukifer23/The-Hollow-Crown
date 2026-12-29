"""Use the native walker's own samples, or generate once for make ledger."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ledger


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
    assert all(v["from"] and v["toward"] for v in report["areas"])
    assert report["areas"][ledger.SEA]["sites"] == []
    for k in ("skills", "pack", "trails", "oddities"):
        assert all(report["holdings"][k].values()), k


def rejects(fragment, fn, *args):
    try:
        fn(*args)
    except ValueError as error:
        if fragment in str(error):
            return
        raise
    raise AssertionError("Unnoticed " + fragment)


def bad_inputs(report):
    rejects("repeated identity", ledger.tables, "#areas\tid\n0\n0\n")
    # Missing the single stairs route, blank samples or a truncated walk.
    text = "".join(f"Grid\t{i}\t0\t1\n" for i in range(48) if i != 12)
    rejects("Incomplete walking test", ledger.grid, text, 48, 2)
    rejects("Missing tide", ledger.grid, text + "End\t48\t2\n", 48, 2)
    rejects("outside the foot grid", ledger.grid, text.replace("Grid\t3\t0\t1\n", ""), 48, 2)
    rejects("Bad prompt", ledger.grid, text + "Stand\t0\t0\t2\t1\n", 48, 2)
    source = report["tables"]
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
                            (row + "pack/0/0/1", "Unknown change")):
        rejects(message, ledger.journeys, [change], source, ["test"])


if __name__ == "__main__":
    if not __debug__ or len(sys.argv) not in (1, 3):
        raise SystemExit("Expected assertions and both the inland and coastal tables from the native run")
    result = ledger.record(*map(Path, sys.argv[1:]))
    regressions(result)
    bad_inputs(result)
    ledger.write(ledger.BUILD / "ledger.json.gz", result)
    print("PASS Ledger,", len(result["visits"]), "areas with visits and departures,",
          len(result["crossings"]), "directed links,",
          sum(j.get("checked_loads", 0) for j in result["journeys"].values()),
          "inventory comparisons on Continue")
