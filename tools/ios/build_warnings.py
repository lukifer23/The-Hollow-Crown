"""Summarize a local xcodebuild log without copying its paths or signing data."""
import argparse
from collections import Counter
from pathlib import Path
import re


def summarize(log, strict):
    # Header diagnostics can be reissued by hundreds of translation units.
    # Count by source location and flag, alongside the raw volume.
    sites = Counter()
    other = actions = 0
    complete = False
    for line in log:
        if line.startswith("CompileC "):
            actions += 1
        if line.startswith("** BUILD "):
            complete = line.strip() == "** BUILD SUCCEEDED **"
        if "warning:" not in line:
            continue
        where = re.search(r"(?:^|/)((?:ios|src)/[\w./-]+):(\d+):(\d+): warning:", line)
        if where is None:
            other += 1
            continue
        flag = re.search(r"\[(-W[\w-]+)\]", line)
        sites[(*where.groups(), flag[1] if flag else "unclassified")] += 1
    print(f"{actions} CompileC actions, {sum(sites.values())} source warnings "
          f"at {len(sites)} sites, {other} other warnings")
    print("Only compiled files contribute. Use a fresh DerivedData directory for a full inventory.")
    groups = Counter((file.split("/")[0], flag) for file, _, _, flag in sites)
    for (tree, flag), count in sorted(groups.items()):
        print(f"{tree} {flag}    {count}")
    files = Counter(file for file, _, _, _ in sites)
    for file, count in files.most_common(6):
        print(f"  {file} at {count} sites")
    for (file, row, col, flag), count in sites.most_common(10):
        if count > 1:
            print(f"  {count} occurrences of {flag} at {file}:{row}:{col}")
    if not complete or not actions:
        raise SystemExit("Expected a successful build containing compiler actions")
    if strict and any(file.startswith("ios/") for file in files):
        raise SystemExit("The iOS layer emitted compiler warnings")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--strict-ios", action="store_true", help="fail on warnings in ios/")
    args = parser.parse_args()
    with args.log.open(errors="replace") as stream:
        summarize(stream, args.strict_ios)
