#!/usr/bin/env python3
"""Check Metal suspension and audio movement while UIKit edits the layout."""
import argparse
import csv
from pathlib import Path

PAD_CHECK = "10"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    covered = []
    peak = 0.
    for path in args.directory.glob("trace-*.csv"):
        with path.open(newline="") as trace:
            rows = [r for r in csv.DictReader(trace) if all(r.values())]
        longest = 0
        for a, b in zip(rows, rows[1:]):
            if a["page"] != PAD_CHECK:
                continue
            peak = max(peak, float(a["draw_ms"]))
            if b["page"] == PAD_CHECK and a["audio_starts"] == b["audio_starts"]:
                # The real mixer keeps delivering PCM between the last Metal
                # submission before the editor and the first after dismissal.
                span = int(b["audio_samples"]) - int(a["audio_samples"])
                longest = max(longest, span)
        if longest >= 22050:
            covered.append(longest / 22050)
    if peak >= 500:
        raise SystemExit(f"Layout page blocked Metal for {peak:.2f} ms")
    if len(covered) < 2:
        raise SystemExit("Missing continuous audio across either layout session")
    print(f"PASS {len(covered)} layout launches, longest editor visit {max(covered):.2f} s "
          f"with continuous queue progression, max layout page draw {peak:.2f} ms")


if __name__ == "__main__":
    main()
