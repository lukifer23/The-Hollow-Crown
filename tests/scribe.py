"""Saving while the game goes on. The stalled card, the plug and whole journeys.

A kill ends the process between any two system calls. It isn't a power cut. What
the kernel had already been given still reaches the disk, so this says nothing
about a sync that lied.
"""
import os
import random
import subprocess
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
QUIET = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
ROUTES = {"adventure": "story", "homestead": "homestead", "saltdoors": "saltdoors"}


def hand(binary):
    with tempfile.TemporaryDirectory() as d:
        r = subprocess.run([ROOT / binary, d], capture_output=True, text=True, timeout=300)
    assert r.returncode == 0 and "ThreadSanitizer" not in r.stderr, f"{binary}\n{r.stderr[-3000:]}"
    return f"{binary}: {r.stdout.strip().removeprefix('PASS ')}"


def plug(seed, kills=40):
    dice = random.Random(seed)
    told = 0
    with tempfile.TemporaryDirectory() as d:
        for k in range(kills):
            p = subprocess.Popen([ROOT / "build/scribe", d, "write"], stdout=subprocess.PIPE, text=True)
            time.sleep(dice.uniform(.02, .12))
            assert p.poll() is None, "It stopped by itself"
            p.kill()
            heard = [int(n) for n in p.communicate()[0].split("\n")[:-1]]
            r = subprocess.run([ROOT / "build/scribe", d, "read"], capture_output=True, text=True, check=True)
            left = int(r.stdout)
            said = heard[-1] if heard else told
            # The page it was on may have got there without anybody hearing
            fine = (left - said) % 9000 <= 1 if said else left in (-1, 1)
            assert fine, f"kill {k}: told {said}, found {left}"
            told = max(left, 0)
    return f"40 pulled plugs with seed {seed}, nothing lost that was called saved"


def journey(name):
    trace = ROOT / f"build/{name}.txt"
    frames = str(len(trace.read_text().splitlines()) // 2)
    with tempfile.TemporaryDirectory() as d:
        r = subprocess.run([ROOT / "build/crown", "--hidden", "--width", "480", "--bench", f"{d}/f.csv", "--trace", trace,
                            "--frames", frames, f"--verify-{ROUTES[name]}", "--background-saves"],
                           cwd=ROOT, env=QUIET, capture_output=True, text=True, timeout=600)
    assert r.returncode == 0 and "Verified" in r.stdout + r.stderr, f"{name}\n{(r.stdout + r.stderr)[-2000:]}"
    return f"{name} ends in the same place with its saves in the background"


if __name__ == "__main__":
    with ThreadPoolExecutor(3) as pool:
        jobs = [pool.submit(journey, n) for n in ROUTES]
        jobs += [pool.submit(hand, b) for b in ("build/scribe", "build/scribe-threads")]
        jobs += [pool.submit(plug, s) for s in (1, 2, 3)]
        for j in jobs:
            print("PASS", j.result(), flush=True)
