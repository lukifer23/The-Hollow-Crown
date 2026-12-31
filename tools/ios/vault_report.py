#!/usr/bin/env python3
"""Check the real Cradle Hall encounter in a profiled simulator session."""
import argparse
import csv
from pathlib import Path

PLAY, VAULT, KEEPER = 2, 1, 1


def report(path):
    with path.open(newline="") as src:
        play = [{key: float(value) for key, value in row.items()}
                for row in csv.DictReader(src) if all(row.values()) and
                int(row["page"]) == PLAY and int(row["area"]) == VAULT]
    if not play:
        return False
    fight = [r for r in play if r["opponent"] == KEEPER]
    if not fight:
        return False

    def check(ok, detail):
        if not ok:
            raise ValueError(f"{path.name} failed {detail}")

    check(fight[0]["opponent_hp"] == 145, "intact keeper")
    check(any(r["windup"] > 0 for r in fight), "enemy attack")
    check(any(r["staff_shots"] for r in fight), "spell in flight")
    check(any(r["quick_arrows"] for r in play), "quick shot")
    check(any(0 < r["opponent_hp"] < 145 for r in fight), "impact")
    check(fight[-1]["opponent_hp"] <= 0, "defeat")
    check(min(r["health"] for r in play) > 0, "traveler survived")
    # A profile ends on an arbitrary flush boundary. The UIKit journey
    # checks the new objective directly, including after a return to title.
    check(play[-1]["frame"] > fight[-1]["frame"], "continued play")
    check(all(r["shadow_levels"] == 2 and r["shadow_size"] == 1024 and
              r["shadow_triangles"] > 0 and 0 < r["local_lights"] <= 4
              for r in play), "High interior light and casters")
    actors = max(int(r["triangles"]) for r in fight)
    print(f"PASS Cradle Hall, {len(play)} playable frames, {len(fight)} facing the keeper, "
          f"health {play[-1]['health']:.0f}, peak {actors} scene triangles, "
          "two 1024 shadow maps and local lighting throughout.")
    return True


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    args = cli.parse_args()
    if not any(report(path) for path in sorted(args.directory.glob("trace-*.csv"))):
        raise SystemExit("No encounter with the Brass keeper found")
