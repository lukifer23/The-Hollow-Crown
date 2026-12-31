"""Update, change your mind, go back, and update again, without losing anything.

    python3 tests/handover.py OLD/build/handover NEW/build/handover SEEDS [MINUTES]

Each traveler is started in the old version and handed over seven times. Both
versions have to read the same facts out of every save, and each has to pick up
exactly what the other put down. Only made-up travelers in a temporary folder.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import tempfile

old, new = (str(Path(p).resolve()) for p in sys.argv[1:3])
seeds, minutes = int(sys.argv[3]), sys.argv[4] if len(sys.argv) > 4 else "8"


def run(program, folder, what, seed):
    r = subprocess.run([program, folder, what, str(seed), minutes], capture_output=True, text=True)
    assert r.returncode == 0, (Path(program).parts[-3], what, seed, r.returncode, r.stdout[-600:], r.stderr[-600:])
    return dict(line.split("\t", 1) for line in r.stdout.splitlines() if "\t" in line)


def person(seed):
    with tempfile.TemporaryDirectory() as folder:
        last = run(old, folder, "new", seed)["put down"]
        for turn, program in enumerate((new, old, new, old, new, old, new)):
            for reader in (old, new):
                assert run(reader, folder, "look", seed)["opened"] == last, (seed, turn, last)
            said = run(program, folder, "play", seed * 100 + turn)
            assert said["opened"] == last, (seed, turn, said, last)
            last = said["put down"]
        return last


with ThreadPoolExecutor(3) as pool:
    ends = list(pool.map(person, range(1, seeds + 1)))
for end in ends:
    print("  " + end)
print(f"PASS {len(ends)} travelers handed over {7 * len(ends)} times between two versions, nothing lost")
