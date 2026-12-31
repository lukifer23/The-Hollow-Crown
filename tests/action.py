"""Check every rolling window, including intermediate content releases."""
from pathlib import Path
import re


def windows(releases, encounters):
    return [releases[n:n + 3] for n in range(len(releases) - 2)
            if encounters.isdisjoint(releases[n:n + 3])]


EDITION = r"1\.[1-9]\d+(?:\.[1-9]\d*)?[a-z]?"


def number(label):
    major, minor, patch, suffix = re.fullmatch(r"(\d+)\.(\d+)(?:\.(\d+))?([a-z]?)", label).groups()
    return int(major), int(minor), int(patch or 0), suffix


def schedule(roadmap):
    active = roadmap.partition("## Earlier section links")[0]
    labels = set(re.findall(rf"\b{EDITION}\b", active))
    last = max(number(name)[1] for name in labels)
    assert last >= 124 and "| 2.0 |" in active, "Keep both candidates and verified publication"
    # Ranges name successive minor releases. Every sub-release named anywhere
    # in the active plan also needs a register entry from 1.76 onward.
    groups = re.findall(r"^\| 1\.(\d+)(?:–1\.(\d+))? \|", active, re.M)
    planned = []
    for a, b in groups:
        assert int(a) <= int(b or a)
        planned.extend(range(int(a), int(b or a) + 1))
    assert [n for n in planned if n >= 76] == list(range(76, last + 1))
    labels.update(f"1.{n}" for n in range(33, last + 1))
    return sorted((name for name in labels if number(name)[1] >= 33), key=number)


def verify_register(releases, register):
    entries = [line for line in register.splitlines() if line.startswith(("| 1.", "| 2."))]
    rows = [tuple(v.strip() for v in line.strip("|").split("|")) for line in entries]
    assert all(len(row) == 5 and re.fullmatch(r"[IVX]+\.[a-z]", row[1]) for row in rows)
    # One or more independently accountable requirements per edition. A
    # subdivision must be named in the roadmap as well as the register.
    ids = [key for _, key, *_ in rows]
    assert len(set(ids)) == len(ids)
    assert {key.split(".")[0] for key in ids} == set("I II III IV V VI VII VIII IX X XI XII".split())
    # The earlier assignments in the second table survive a change of dates,
    # including IDs sharing an edition with another requirement.
    followup = re.findall(r"^\| ([IVX]+\.[a-z]) · ", register, re.M)
    assert len(ids + followup) == len(set(ids + followup))
    required = {"I": "abcdef", "II": "abcd", "III": "abcdef", "IV": "abcde", "V": "abcdefghijklm",
                "VI": "abcdef", "VII": "abc", "VIII": "abcde", "IX": "abcde", "X": "abcde",
                "XI": "abcde", "XII": "abc"}
    for pillar, parts in required.items():
        for part in parts:
            key = f"{pillar}.{part}"
            assert key in ids + followup, f"Missing obligation {key}"
    dates = [r for r, *_ in rows]
    order = [r for r in releases if number(r) >= number("1.76")] + ["2.0"]
    assert list(dict.fromkeys(dates)) == order and dates == sorted(dates, key=number)
    assert all(all(row) for row in rows)


def main():
    page = Path("docs/roadmap/action.md").read_text()
    roadmap = Path("docs/ROADMAP.md").read_text()
    register = Path("docs/roadmap/forging.md").read_text()
    releases = schedule(roadmap)
    verify_register(releases, register)
    exemptions = re.search(r"passes \*\*(.+?)\*\* are outside", page)
    assert exemptions, "Identify releases which add no gameplay"
    exempt = re.findall(EDITION, exemptions[1])
    assert exempt == [r for r in releases if r in exempt]
    # Retain earlier exclusions and require deliberate review of any new one.
    assert exempt == ("1.34 1.43 1.43a 1.43b 1.44b 1.52 1.59 1.62 1.63 1.70.5 1.74 1.76 1.77 "
                      "1.95 1.107 1.108 1.110 1.111 1.112 1.113 1.114 1.120 1.121 1.122 1.123 1.124 1.125").split()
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
    assert rows == [r for r in releases if number("1.63") <= number(r) < number("1.76") and r != "1.70.5"]
    assert all(r in encounters for r in ("1.64", "1.66", "1.68", "1.71", "1.73"))
    # The deferred encounters cannot supply coverage for the existing game.
    assert all(r in encounters for r in ("1.55", "1.57", "1.60", "1.61",
                                         "1.78", "1.81", "1.84", "1.86", "1.89", "1.91", "1.94",
                                         "1.97", "1.99", "1.102", "1.104", "1.106", "1.116", "1.117"))
    assert all(r in content for r in ("1.75", "1.78", "1.84", "1.90", "1.94"))
    gaps = windows(content, encounters)
    assert not gaps, gaps
    for essential in ("1.36", "1.42", "1.44a", "1.68", "1.71", "1.73", "1.78", "1.81", "1.84", "1.89", "1.91", "1.94"):
        assert windows(content, encounters - {essential})
    assert "1.34a" in content
    assert "1.70.5" not in content and "1.100" in content
    # A newly named feature between the Fair and the ship has to count too.
    sample = schedule(roadmap.replace("## Earlier section links", "1.45a\n## Earlier section links"))
    assert ["1.45", "1.45a", "1.46"] in windows([r for r in sample if r not in exempt], encounters)
    inserted = schedule(roadmap.replace("## Earlier section links", "1.79a\n## Earlier section links"))
    assert ["1.79", "1.79a", "1.80"] in windows([r for r in inserted if r not in exempt], encounters)
    assert releases[releases.index("1.70"):releases.index("1.71") + 1] == ["1.70", "1.70.5", "1.71"]
    assert releases.index("1.99") < releases.index("1.100") < releases.index("1.101")
    try:
        schedule(roadmap.replace("| 1.100 |", "| 1.99 |"))
    except AssertionError:
        pass
    else:
        raise AssertionError("A repeated 1.99 in place of 1.100 passed")
    for extra in ("1.100a", "1.100.1"):
        changed = schedule(roadmap.replace("## Earlier section links", extra + "\n## Earlier section links"))
        assert changed[changed.index("1.100") + 1] == extra
        try:
            verify_register(changed, register)
        except AssertionError:
            continue
        raise AssertionError("A subdivision with no acceptance criteria passed")
    for changed, bad in ((inserted, register), (releases, register.replace("XI.a", "X.a")),
                         (releases, register.replace("VI.e · ", "VI.g · ")),
                         (releases, register.replace("| I.e |", "| I.f |")),
                         (releases, register.replace("| 1.100 |", "| 1.99 |")),
                         (releases, register.replace("| 1.98 |", "| 1.99 |"))):
        try:
            verify_register(changed, bad)
        except AssertionError:
            continue
        raise AssertionError("A missing release or duplicate requirement passed")
    print(f"PASS {len(content) - 2} rolling windows in {len(content)} planned content releases")


if __name__ == "__main__":
    main()
