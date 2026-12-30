"""Compare controller choices in the Low Crypt. Run at the repository root.

make build/adventure
python3 tools/lowcrypt.py build/attempts --jobs 3 --keep 1160 1230
No personal save input. A fresh Odyssey supplies the shared veteran opening.
Two ordinary travelers start at the title in every row. See Steel and Sorcery
for what the pilot can observe and which parts use exact navigation.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import gzip
import hashlib
import io
import itertools
import os
from pathlib import Path
import re
import shutil
import subprocess

DRIVER = Path("build/adventure").resolve()
KEYS = ["".join(map(str, x)) for x in itertools.product(range(3), range(8), range(8), range(3))]
KITS = ["Hearthguard", "Glasswalker", "Lantern Keeper", "Greenwright",
        "Mixed", "Unmarked", "First visit", "First visit manual"]
POLICIES = ["Early", "Measured", "Late", "Rush", "Roll often", "Wrong spell", "Learned", "Fixed target"]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def execute(folder, name, *extra):
    # Keep controls and logs of a failure for diagnosis.
    with (folder / "log").open("xb") as log:
        subprocess.run([DRIVER, folder, name, *extra], check=True, stdout=log,
                       stderr=subprocess.STDOUT, env=dict(os.environ, XDG_DATA_HOME=str(folder)))
    text = (folder / "log").read_text()
    result = re.findall(r"^PASS ([a-z0-9]+) flags=[0-9a-f]+ coins=(\d+) XP=(\d+)$", text, re.M)
    if len(result) != 1 or result[0][0] != name or re.search("^FAIL ", text, re.M):
        raise ValueError(f"Missing or ambiguous result in {folder}")
    return text, int(result[0][1]), int(result[0][2])


def fields(text, prefix):
    line, = (s[len(prefix):] for s in text.splitlines() if s.startswith(prefix))
    for pair in ("marks", "spent", "gained", "low"):
        line = re.sub(r"\b" + pair + r" ([0-9.]+) ([0-9.]+)",
                      pair + r"1 \1 " + pair + r"2 \2", line)
    tokens = line.split()
    pairs = dict(zip(tokens[::2], tokens[1::2]))
    if len(pairs) * 2 != len(tokens):
        raise ValueError(line)
    return {k: float(v) if "." in v else int(v) for k, v in pairs.items()}


def summarize(key, text, gold, xp):
    setup = fields(text, "Trial ")
    duel = fields(text, "Duel ")
    pace = fields(text, "Pace Duel ")
    result = fields(text, "Ending ")
    mode, kit, policy, delay = map(int, key)
    if tuple(setup[k] for k in ("mode", "kit", "policy", "seed")) != (mode, kit, policy, delay):
        raise ValueError(f"{key} wrong trial")
    if setup["guide"] != setup["assist"] or setup["assist"] != int(kit != 7):
        raise ValueError(f"{key} wrong assistance")
    start = setup.pop("hp")
    prior = setup.pop("xp")
    if start + duel["healed"] - duel["taken"] != result["hp"] or prior + result["xp"] != xp:
        raise ValueError(f"{key} health or experience mismatch")
    won = result["won"]
    if won not in (0, 1) or bool(won) != (result["hp"] > 0) or text.count("Lamp took last ") != 1 - won:
        raise ValueError(f"{key} inconsistent refuge")
    if gold < result["coins"] or gold - result["coins"] != setup.pop("gold"):
        raise ValueError(f"{key} payment mismatch")
    result["rollRequests"] = result.pop("rolls")
    if any(a.keys() & b.keys() for a, b in itertools.combinations((setup, duel, pace, result), 2)):
        raise ValueError(f"{key} ambiguous measure")
    return dict(trial=key, traveler=KITS[kit], style=POLICIES[policy],
                delay=(19 if policy == 2 else 9) + delay * 4, startHP=start, startXP=prior,
                startCoins=gold - result["coins"], **setup, **duel, **pace, **result)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="new work directory on a local filesystem")
    parser.add_argument("--cases", nargs="+", help="subset of four-digit comparison keys")
    parser.add_argument("--keep", nargs="+", default=[], help="retain controls and synthetic saves for these keys")
    parser.add_argument("--jobs", type=int, default=1)
    parser.add_argument("--compare", type=Path, help="check these rows against a previous .csv.gz")
    args = parser.parse_args()
    keys = args.cases or KEYS
    if (len(set(keys)) != len(keys) or set(keys) - set(KEYS) or set(args.keep) - set(keys)
            or args.jobs < 1 or not DRIVER.is_file() or not __debug__):
        parser.error("Check comparison keys, build/adventure and job count")
    root = args.directory.resolve()
    root.mkdir(mode=0o700)
    seed = root / "odyssey"
    if any(k[1] not in "67" for k in keys):
        seed.mkdir()
        execute(seed, "odyssey", "odyssey.txt")
        recording = seed / "odyssey.txt"
        if Path("build/odyssey.txt").exists() and sha(recording) != sha(Path("build/odyssey.txt")):
            raise ValueError("Odyssey changed since the current trace was made")
        print("Shared opening", sha(recording), flush=True)

    def trial(key):
        folder = root / key
        folder.mkdir()
        if key[1] not in "67":
            for bank in ("dawn-0-0.save", "dawn-0-1.save"):
                shutil.copyfile(seed / bank, folder / bank)
        row = summarize(key, *execute(folder, "timing" + key))
        row["controls"] = sha(folder / "timing.txt")
        for i in range(2):
            row[f"bank{i}"] = sha(folder / f"dawn-0-{i}.save")
        if key not in args.keep:
            shutil.rmtree(folder)
        return row

    with ThreadPoolExecutor(args.jobs) as pool:
        rows = list(pool.map(trial, keys))
    stream = io.StringIO()
    table = csv.DictWriter(stream, rows[0].keys(), lineterminator="\n")
    table.writeheader()
    table.writerows(rows)
    data = stream.getvalue()
    target = root / "comparison.csv.gz"
    with target.open("xb") as out:
        out.write(gzip.compress(data.encode(), mtime=0))
    print(len(rows), "cases,", len({x["controls"] for x in rows}), "different input streams,",
          sum(x["won"] for x in rows), "finished through Continue")
    if args.compare:
        with gzip.open(args.compare, "rt") as f:
            baseline = list(csv.DictReader(f))
        lookup = {r["trial"]: r for r in baseline}
        if len(lookup) != len(baseline):
            raise ValueError("Repeated trial in reference")
        mismatches = [r["trial"] for r in csv.DictReader(io.StringIO(data)) if r != lookup.get(r["trial"])]
        if mismatches:
            raise ValueError(f"{len(mismatches)} differences, starting with {mismatches[:6]}. See {target}")
        print("PASS controls, outcomes and both banks for", len(rows), "cases")


if __name__ == "__main__":
    main()
