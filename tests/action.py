"""Check every rolling window, including intermediate content releases."""
from pathlib import Path
import re


def windows(releases, encounters):
    return [releases[n:n + 3] for n in range(len(releases) - 2)
            if encounters.isdisjoint(releases[n:n + 3])]


def schedule(roadmap):
    # The active roadmap names intermediate releases directly. Whole chapters
    # may use ranges. Ignore historical anchors and infer no exemptions here.
    active = roadmap.partition("## Earlier section links")[0]
    labels = re.findall(r"\b1\.(\d{2})([a-z]?)\b", active)
    last = max(int(n) for n, suffix in labels)
    assert last == 99 and "| 2.0 |" in active, "Keep the final candidates and verified 2.0 publication"
    # Require explicit coverage from the start of The Final Forging.
    # The earlier mixed-format release history also includes prose.
    groups = re.findall(r"^\| 1\.(\d\d)(?:–1\.(\d\d))? \|", active, re.M)
    planned = [n for a, b in groups for n in range(int(a), int(b or a) + 1) if n >= 76]
    assert planned == list(range(76, 100))
    editions = {(n, "") for n in range(33, last + 1)}
    editions.update((int(n), suffix) for n, suffix in labels if suffix and int(n) >= 33)
    return [f"1.{n}{suffix}" for n, suffix in sorted(editions)]


def verify_register(releases, register):
    entries = [line for line in register.splitlines() if line.startswith(("| 1.", "| 2."))]
    rows = [tuple(v.strip() for v in line.strip("|").split("|")) for line in entries]
    assert all(len(row) == 5 and re.fullmatch(r"[IVX]+\.[a-z]", row[1]) for row in rows)
    # One or more independently accountable requirements per edition. A
    # subdivision must be named in the roadmap as well as the register.
    ids = [key for _, key, *_ in rows]
    assert len(set(ids)) == len(ids)
    assert {key.split(".")[0] for key in ids} == set("I II III IV V VI VII VIII IX X XI XII".split())
    dates = [r for r, *_ in rows]
    order = [r for r in releases if r >= "1.76"] + ["2.0"]
    assert list(dict.fromkeys(dates)) == order and dates == sorted(dates)
    assert all(all(row) for row in rows)


def main():
    page = Path("docs/roadmap/action.md").read_text()
    roadmap = Path("docs/ROADMAP.md").read_text()
    register = Path("docs/roadmap/forging.md").read_text()
    releases = schedule(roadmap)
    verify_register(releases, register)
    exemptions = re.search(r"passes \*\*(.+?)\*\* are outside", page)
    assert exemptions, "Identify releases which add no gameplay"
    exempt = re.findall(r"1\.\d+[a-z]?", exemptions[1])
    assert exempt == [r for r in releases if r in exempt]
    # Retain earlier exclusions and require deliberate review of any new one.
    assert exempt == "1.34 1.43 1.43a 1.43b 1.44b 1.52 1.59 1.62 1.63 1.74 1.76 1.77 1.95 1.96 1.97 1.98 1.99".split()
    content = [r for r in releases if r not in exempt]
    encounters = set()
    for row in page.splitlines():
        if not row.startswith("| 1."):
            continue
        name, encounter, alternative = (p.strip() for p in row.strip("|").split("|"))
        assert name in content and name not in encounters, name
        assert encounter and alternative and "to be decided" not in row.lower()
        encounters.add(name)
    # Read the dated rows, excluding the historical crosswalk. An added
    # playable step must also be named in the active release schedule.
    roads = Path("docs/roadmap/living-roads.md").read_text().partition("## What moved")[0]
    rows = re.findall(r"^\| (1\.\d+[a-z]?) · ", roads, re.M)
    assert rows == [r for r in releases if "1.63" <= r < "1.76"]
    assert all(r in encounters for r in ("1.64", "1.66", "1.68", "1.71", "1.73"))
    # The deferred encounters cannot supply coverage for the existing game.
    assert all(r in encounters for r in ("1.55", "1.57", "1.60", "1.61",
                                         "1.78", "1.81", "1.84", "1.86", "1.89", "1.91", "1.94"))
    assert all(r in content for r in ("1.75", "1.78", "1.84", "1.90", "1.94"))
    gaps = windows(content, encounters)
    assert not gaps, gaps
    for essential in ("1.36", "1.42", "1.44a", "1.68", "1.71", "1.73", "1.78", "1.81", "1.84", "1.89", "1.91", "1.94"):
        assert windows(content, encounters - {essential})
    assert "1.34a" in content
    # A newly named feature between the Fair and the ship has to count too.
    sample = schedule(roadmap.replace("## Earlier section links", "1.45a\n## Earlier section links"))
    assert ["1.45", "1.45a", "1.46"] in windows([r for r in sample if r not in exempt], encounters)
    inserted = schedule(roadmap.replace("## Earlier section links", "1.79a\n## Earlier section links"))
    assert ["1.79", "1.79a", "1.80"] in windows([r for r in inserted if r not in exempt], encounters)
    for changed, bad in ((inserted, register), (releases, register.replace("XI.a", "X.a")),
                         (releases, register.replace("| 1.98 |", "| 1.99 |"))):
        try:
            verify_register(changed, bad)
        except AssertionError:
            continue
        raise AssertionError("A missing release or duplicate requirement passed")
    print(f"PASS {len(content) - 2} rolling windows in {len(content)} planned content releases")


if __name__ == "__main__":
    main()
