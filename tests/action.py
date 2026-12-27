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
    assert last >= 99, "Keep the full schedule through Goodnight, Everybody"
    editions = {(n, "") for n in range(33, last + 1)}
    editions.update((int(n), suffix) for n, suffix in labels if suffix and int(n) >= 33)
    return [f"1.{n}{suffix}" for n, suffix in sorted(editions)]


def main():
    page = Path("docs/roadmap/action.md").read_text()
    roadmap = Path("docs/ROADMAP.md").read_text()
    releases = schedule(roadmap)
    exemptions = re.search(r"passes \*\*(.+?)\*\* are outside", page)
    assert exemptions, "Identify releases which add no gameplay"
    exempt = re.findall(r"1\.\d+[a-z]?", exemptions[1])
    assert exempt == [r for r in releases if r in exempt]
    # Retain earlier exclusions and require deliberate review of any new one.
    assert exempt == "1.34 1.43 1.43a 1.43b 1.44b 1.52 1.59 1.62 1.63 1.74 1.84 1.90 1.98".split()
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
    # Protect the original fights on both sides of the move.
    assert all(r in encounters for r in ("1.55", "1.57", "1.60", "1.61",
                                         "1.77", "1.80", "1.83", "1.86", "1.89"))
    assert all(f"1.{r}" in encounters for r in range(92, 98))
    gaps = windows(content, encounters)
    assert not gaps, gaps
    for essential in ("1.36", "1.42", "1.44a", "1.68", "1.71", "1.73", "1.77"):
        assert windows(content, encounters - {essential})
    assert "1.34a" in content
    # A newly named feature between the Fair and the ship has to count too.
    sample = schedule(roadmap.replace("## Earlier section links", "1.45a\n## Earlier section links"))
    assert ["1.45", "1.45a", "1.46"] in windows([r for r in sample if r not in exempt], encounters)
    print(f"PASS {len(content) - 2} rolling windows in {len(content)} planned content releases")


if __name__ == "__main__":
    main()
