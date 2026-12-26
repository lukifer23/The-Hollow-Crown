"""The action schedule is a rolling window of feature releases, not calendar blocks."""
from pathlib import Path
import re


def windows(releases, encounters):
    return [releases[n:n + 3] for n in range(len(releases) - 2)
            if encounters.isdisjoint(releases[n:n + 3])]


def main():
    page = Path("docs/roadmap/action.md").read_text()
    releases = [f"1.{i}" for i in range(33, 87)]
    releases.insert(2, "1.34a")
    exemptions = re.search(r"passes \*\*(.+?)\*\* are outside", page)
    assert exemptions, "Identify releases which add no gameplay"
    exempt = re.findall(r"1\.\d+[a-z]?", exemptions[1])
    assert exempt == "1.34 1.43 1.52 1.59 1.62 1.71 1.77 1.85".split()
    content = [r for r in releases if r not in exempt]
    encounters = set()
    for row in page.splitlines():
        if not row.startswith("| 1."):
            continue
        name, encounter, alternative = (p.strip() for p in row.strip("|").split("|"))
        assert name in content and name not in encounters, name
        assert encounter and alternative and "to be decided" not in row.lower()
        encounters.add(name)
    gaps = windows(content, encounters)
    assert not gaps, gaps
    # A flight alone at the finale, or no fight between the trials and magic,
    # would break the guarantee even though nearby groups of three pass.
    for essential in ("1.36", "1.42"):
        assert windows(content, encounters - {essential})
    print(f"PASS {len(content) - 2} rolling windows in {len(content)} planned content releases")


if __name__ == "__main__":
    main()
