"""Reproduce the 1.93 no-mark controls after building the native driver.

Run from the 1.93 source root. Needs a new directory on a local filesystem.
Only temporary controller source changes. No engine edits or player data.
"""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

DRIVER = Path("build/adventure").resolve()
STYLE = ("Hearthguard", "Glasswalker", "Lantern Keeper", "Greenwright", "Mixed", "Unmarked")
MODES = ("Story", "Adventure", "Legend")


def replace(text, old, new):
    assert text.count(old) == 1, old
    return text.replace(old, new)


def make_control(folder):
    # Change the buttons that choose the two marks. Retain the policy's
    # movement, spell and weapon choices. No writes to the Game instance.
    source = Path("tests/crypt.c").read_text()
    a = source.index("        int style = kit == TWO_STYLES")
    b = source.index("        int id = slot", a)
    source = source[:a] + "        int style = UNMARKED;\n" + source[b:]
    begin = source.index("    for (int i = 0; i < FIELD_STYLES; i++)\n        assert(styleReady")
    end = source.index("\n}", begin)
    source = source[:begin] + """    for (int i = 0; i < FIELD_STYLES; i++)
        assert(!styleReady(&g.p, i));
    assert(!g.p.sunMark && !g.p.moonMark);""" + source[end:]
    source = replace(source, "finishDuel(kit);", "finishDuel(UNMARKED);")
    # An ordinary loss is a valid outcome for the counterfactual only.
    # Require the actual refuge state. Do not continue with fresh lives.
    before = "        assert(g.page == PLAY && g.p.area == CRYPT && g.p.z > CRYPT_LINE);"
    source = replace(source, before, """        if (g.p.z <= CRYPT_LINE) {
            assert(g.page == PLAY && g.p.area == CRYPT && g.p.hp == 100);
            assert(g.p.x == 0 && g.p.z == refugeAt(CRYPT));
            assert(!strcmp(g.msg, "Safe by the lamp. Nothing lost."));
            printf("Refuge foe %d tick %d at %.1f,%.1f\\n", n, routeTicks(), g.p.x, g.p.z);
            exit(23);
        }
""" + before)
    (folder / "crypt.c").write_text('#include <stdlib.h>\n' + source)
    # Query the build's object list, then link a second test driver without
    # touching the game's build directory or the qualified executable.
    command = """include Makefile
.PHONY: pair
pair:
	$(CC) $(WARN) $(OPT) $(CFLAGS) -Itests -c "$(OUT)/crypt.c" -o "$(OUT)/crypt.o"
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $(filter-out build/native/tests/crypt.o,$(native_test)) $(call native,tests/observe.c) "$(OUT)/crypt.o" -lm -Wl,--wrap=interact,--wrap=askForStory -o "$(OUT)/control"
"""
    subprocess.run(["make", "-s", "-f", "-", "pair", "OUT=" + str(folder)], input=command, text=True, check=True)


def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def run(case, name, binary, seed=None):
    case.mkdir()
    if seed:
        for n in range(2):
            shutil.copyfile(seed / f"dawn-0-{n}.save", case / f"dawn-0-{n}.save")
    trace = ["odyssey.txt"] if name == "odyssey" else []
    with (case / "log").open("xb") as log:
        rc = subprocess.run([binary, case, name, *trace], stdout=log, stderr=log, env=dict(os.environ, CROWN_VISITS="1")).returncode
    text = (case / "log").read_text()
    if binary != DRIVER and rc == 23 and re.search(r"^Refuge foe \d+ tick \d+", text, re.M):
        return text, "Refuge"
    if rc or not re.search("^PASS " + name + r" flags=[0-9a-f]+ coins=\d+ XP=\d+\n$", text, re.M):
        raise RuntimeError(f"Check {case}/log ({rc})")
    return text, "Complete"


def measure(text, result, mode, kit, control):
    row = dict(mode=MODES[mode], kit=STYLE[kit], condition=control, outcome=result)
    if result == "Refuge":
        row["foe"], row["tick"] = re.search(r"Refuge foe (\d+) tick (\d+)", text).groups()
        return row
    for name in ("Duel", "Wolves"):
        for label in (name, "Pace " + name):
            match = re.search("^" + label + r" (.*)$", text, re.M)
            assert match
            fields = list(re.findall(r"([a-zA-Z]+) ([0-9.]+)(?: ([0-9.]+))?", match[1]))
            for key, first, second in fields:
                title = name.lower() + "_" + key
                if second:
                    assert key in ("gained", "spent", "low")
                    row[title + "_stamina"], row[title + "_mana"] = first, second
                else:
                    row[title] = first
    row["coins"], row["xp"] = re.search(r"flags=[0-9a-f]+ coins=(\d+) XP=(\d+)", text).groups()
    row["retry_ticks"] = re.search(r"Upper rematch (\d+) ticks after a loss", text)[1]
    return row


def main():
    assert __debug__
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("folder", type=Path)
    root = args.parse_args().folder.resolve()
    before = sha(DRIVER)
    root.mkdir(mode=0o700)
    with tempfile.TemporaryDirectory() as lab:
        control = Path(lab)
        make_control(control)
        seed = root / "odyssey"
        run(seed, "odyssey", DRIVER)
        assert sha(seed / "odyssey.txt") == sha(Path("build/odyssey.txt"))
        rows = []
        for mode in range(3):
            for kit in range(6):
                name = f"earned{mode}{kit}"
                for label, exe in [("equipped", DRIVER), ("bare", control / "control")]:
                    folder = root / (name + "-" + label)
                    text, status = run(folder, name, exe, seed)
                    row = measure(text, status, mode, kit, label)
                    row["trace"] = sha(folder / "earned.txt")
                    rows.append(row)
                    print(name, label, status, row.get("duel_ticks"), row.get("duel_taken"), flush=True)
                if kit == 5:
                    assert rows[-1]["trace"] == rows[-2]["trace"]
                    for key in rows[-1]:
                        if key != "condition":
                            assert rows[-1][key] == rows[-2][key], key
        with (root / "measurements.csv").open("x", newline="") as file:
            writer = csv.DictWriter(file, list(dict.fromkeys(k for row in rows for k in row)))
            writer.writeheader()
            writer.writerows(rows)
    assert sha(DRIVER) == before
    print("PASS paired strategies with a fresh Odyssey and unmarked trace controls", before)


if __name__ == "__main__":
    main()
