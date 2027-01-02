#!/usr/bin/env python3
"""Compare cold Metal launches with the same earned title and entrance frames."""

import argparse
import csv
import hashlib
import os
from pathlib import Path
import platform
import re
import resource
import shutil
import statistics
import subprocess
import tempfile
import time

from PIL import Image, ImageChops


ROOT = Path(__file__).resolve().parents[2]
HOLLOWS = {"fieldpath": 88, "poolpath": 89, "snowpath": 90, "harppath": 91}
# A different traveler changes the title's clothes, elapsed time and text.
# Check the actual area here as well as the target and party in the game.
TRAVELERS = {"rime": 10, "hop": 117, "nightpost": 118, "friends": 0}
VILLAGE = {"keeper": 0, "Stew": 59, "Crumb": 59, "Cuckoo": 63}
ROUTES = {"rime": "kite", "hop": "wings", "nightpost": "nightpost",
          "keeper": "start", "Stew": "opendoors", "Crumb": "opendoors", "Cuckoo": "opendoors"}
CHECK = ROOT / "build/ios-host/check"
FRAME = re.compile(r"entry-(\d+)-(\d+)-(\d+)\.png")
INTERRUPTED = re.compile(r"Interrupted entry (\d+) page (\d+) tick (\d+)")
COMMAND = re.compile(
    r"DFMetalGL: command (\d+) failed \(([^)]+)\) at (\d+x\d+), (\d+) passes, "
    r"(\d+) draws, (\d+) upload bytes")
COST = re.compile(r"DFMetalGL command \d+, (\d+) KiB at submission, (\d+) blits, "
                  r"frame (\d+) triangles, (\d+) shadow draws, (\d+) shadow triangles, (\d+) staged texture bytes")
ENCODER = re.compile(r"encoder (.+?), state (\w+) \(")


def prepare(out, scenes):
    """Regenerate the host before copying any of the disposable travelers."""
    with (out / "prepare.log").open("wb") as log:
        def run(*args):
            subprocess.run(args, check=True, stdout=log, stderr=subprocess.STDOUT)

        run("bash", "-ec", """
            source tools/ios/env.sh
            source tools/ios/xcode-env.sh
            tools/ios/gen-assets.sh
            "$MAKE_BIN" -j4 -f tools/ios/host.mk CFLAGS=-ffp-contract=off \\
              headless build/ios-host/visit build/ios-host/check
        """)
        for name in scenes:
            if name == "friends":
                (out / name).mkdir()
                run("build/adventure", out / name, name)
                continue
            route = ROUTES.get(name, "dotsbook")
            pilot = out / f"pilot-{route}"
            if not pilot.exists():
                pilot.mkdir()
                run("build/adventure", pilot, route, "route")
            run("build/ios-host/visit", name, pilot / "route", out / f"verify-{name}", out / name)


def launch(out, name, depth, label, reference=False, profile=False, interrupt=None, after=None):
    folder = out / label
    folder.mkdir()
    card = folder / "visitor"
    shutil.copytree(out / name, card)
    env = dict(os.environ, DF_METAL_DIAGNOSTICS="1", DF_PROBE_INTERRUPTION="1", MTL_DEBUG_LAYER="1")
    if interrupt:
        env["DF_BEFORE_TITLE"] = interrupt
    else:
        env.pop("DF_BEFORE_TITLE", None)
    if after:
        env["DF_RELOAD_ENTRY"] = str(after)
    else:
        env.pop("DF_RELOAD_ENTRY", None)
    if depth == "private":
        env["DF_PRIVATE_PRESENT_DEPTH"] = "1"
    else:
        env.pop("DF_PRIVATE_PRESENT_DEPTH", None)
    if reference or profile:
        env["DF_STARTUP_REPORT"] = "1"
    else:
        env.pop("DF_STARTUP_REPORT", None)
    flag = "--entry-reference" if reference else "--entry"
    log = folder / "run.log"
    with log.open("wb") as f:
        start = time.time_ns()
        result = subprocess.run([CHECK, card, folder, flag, name],
                                env=env, stdout=f, stderr=subprocess.STDOUT)
        finish = time.time_ns()
    lines = log.read_text()
    actual = re.search(r"presentation depth (tile|private)", lines)
    finished = re.search(r"^PASS entry, area (\d+), tick (\d+), (reference|trial)$", lines, re.M)
    role = "reference" if reference else "trial"
    ok = (result.returncode == 0 and finished and finished[3] == role and actual
          and (not interrupt or f"PASS cold {interrupt} before the first display callback" in lines)
          and (not after or f"PASS rebuild after entry {after}\n" in lines)
          and int(finished[1]) == (HOLLOWS | TRAVELERS | VILLAGE)[name] and int(finished[2]) == 14
          and not COMMAND.search(lines) and (depth != "private" or actual[1] == "private"))
    if not ok:
        print(f"FAILED {label}, see {log}", flush=True)
    return dict(visit=label, scene=name, role=role, start_ns=start, end_ns=finish, interrupt=interrupt or "",
                after=after or "", pending="", refillPixels="", request=depth, actual=actual[1] if actual else "", code=result.returncode,
                launch_ok=bool(ok), command="", error="", size="", passes="", draws="",
                upload="", allocatedKiB="", blits="", triangles="", shadows="", shadowTriangles="", staged="",
                incomplete="", recovery="", frames=0, mismatch="", differentPixels="")


def snapshot(folder, reference):
    frames = {}
    for path in folder.glob("entry-*.png"):
        m = FRAME.fullmatch(path.name)
        if not m:
            raise ValueError(path)
        index, page, tick = map(int, m.groups())
        # Title, Continue, then fourteen ticks of the earned visit.
        if (page, tick) != ((0, 0) if index == 0 else (2, index - 1)):
            raise ValueError(f"Unexpected state in {path}")
        if index in frames:
            raise ValueError(f"Duplicate frame {index} in {folder}")
        frames[index] = (page, tick, path)
    if set(frames) != (set(range(16)) if reference else {15}):
        raise ValueError(f"Missing or extra snapshots at {folder}")
    return frames


def difference(a, b):
    with Image.open(a) as first, Image.open(b) as second:
        if first.size != (640, 480) or second.size != first.size:
            raise ValueError(f"Unexpected image size in {a} or {b}")
        diff = ImageChops.difference(first.convert("RGB"), second.convert("RGB"))
        if not diff.getbbox():
            return 0
        r, g, b = diff.split()
        mask = ImageChops.lighter(ImageChops.lighter(r, g), b)
        return mask.width * mask.height - mask.histogram()[0]


def evaluate(folder, row, expected):
    lines = (folder / "run.log").read_text()
    if m := COMMAND.search(lines):
        row["command"], row["error"], row["size"], row["passes"], row["draws"], row["upload"] = m.groups()
    if m := COST.search(lines):
        (row["allocatedKiB"], row["blits"], row["triangles"], row["shadows"],
         row["shadowTriangles"], row["staged"]) = m.groups()
    states = [f"{n} {s}" for n, s in ENCODER.findall(lines) if s != "completed"]
    row["incomplete"] = " / ".join(states)
    if row["launch_ok"]:
        images = snapshot(folder, row["role"] == "reference" or bool(row["interrupt"]))
    else:
        # A match proves the reconstruction, never the failed launch.
        recovered = list(folder.glob("recovered-*.png"))
        key = INTERRUPTED.search(lines)
        if not key or len(recovered) != 1 or "Recovered interrupted frame" not in lines:
            row["recovery"] = "missing"
            return
        index, page, tick = map(int, key.groups())
        images = {index: (page, tick, recovered[0])}
        row["recovery"] = f"frame {index} tick {tick}"
    if not expected:
        row["mismatch"] = "no reference"
        return
    pixels = 0
    for index, (page, tick, path) in images.items():
        if index not in expected or (page, tick) != expected[index][:2]:
            row["mismatch"] = "state"
            return
        pixels += difference(path, expected[index][2])
        row["frames"] += 1
    if row["launch_ok"] and row["after"]:
        index = row["after"]
        detail = re.search(r"^Reentry (\d+) tick (\d+) pending (\d+),", lines, re.M)
        if not detail or (int(detail[1]), int(detail[2])) != (index, expected[index][1]):
            row["mismatch"] = "entry state"
            return
        row["pending"] = int(detail[3])
        arrival, resident, rebuilt = (folder / f"{name}.png" for name in ("arrival", "resident", "rebuilt"))
        pixels += difference(arrival, expected[index][2])
        row["refillPixels"] = difference(arrival, resident)
        if not row["pending"]:
            pixels += row["refillPixels"]
        pixels += difference(resident, rebuilt)
        row["frames"] += 2
    row["differentPixels"] = pixels
    if pixels:
        row["mismatch"] = "image"


def reference_set(previous, scenes):
    """Only use the four complete clean captures. Never retrace a failed visit."""
    images = {}
    with (previous / "report.tsv").open(newline="") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            if row["role"] == "reference" and row["launch_ok"] == "True" and not row["mismatch"]:
                scene = row["scene"]
                if scene in images or scene not in scenes:
                    raise ValueError(f"Invalid reference set at {previous}")
                images[scene] = snapshot(previous / row["visit"], True)
    if set(images) != set(scenes):
        raise ValueError(f"Incomplete reference set at {previous}")
    return images


def report(out, rows, baseline):
    clean = {}
    for row in rows:
        if row["launch_ok"] and row["role"] == "reference":
            clean[row["scene"]] = snapshot(out / row["visit"], True)
    for row in rows:
        # Trials and interrupted visits always compare with the current
        # executable. Cross-build checks use the clean 16-frame series.
        if row["launch_ok"] and row["role"] == "reference":
            if not baseline:
                row["frames"] = len(clean[row["scene"]])
                continue
            expected = baseline[row["scene"]]
        else:
            expected = clean.get(row["scene"])
        evaluate(out / row["visit"], row, expected)
    with (out / "report.tsv").open("w", newline="") as f:
        writer = csv.DictWriter(f, rows[0], delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)
    for role in ("trial", "reference"):
        group = [r for r in rows if r["role"] == role]
        failed = [r for r in group if not r["launch_ok"]]
        matched = sum(r["differentPixels"] == 0 for r in failed)
        print(f"{role}: {len(group)} launches, {len(failed)} failed, {matched} recovered images matched")
    mismatches = sum(bool(r["mismatch"]) for r in rows)
    print(f"{mismatches} state, image or missing reference errors")
    return int(mismatches != 0 or any(not r["launch_ok"] for r in rows))


SAMPLE = re.compile(
    r"^Startup sample (\w+) ([\d.]+) ms, (\d+) KiB Metal, (\d+) KiB resident, "
    r"(\d+) KiB footprint, (\d+) KiB peak resident$", re.M)


STAGES = ("paint", "terrain", "ready", "title")


def startup_report(out, rows):
    """Keep the failed launches in report.tsv. Only time matching trials."""
    samples = []
    for row in rows:
        if row["role"] != "trial" or not row["launch_ok"] or row["mismatch"]:
            continue
        lines = (out / row["visit"] / "run.log").read_text()
        points = SAMPLE.findall(lines)
        if tuple(p[0] for p in points) != STAGES:
            raise ValueError(f"Missing or repeated launch sample for {row['visit']}")
        for stage, ms, allocated, resident, footprint, peak in points:
            samples.append(dict(visit=row["visit"], stage=stage, ms=float(ms), metal_KiB=int(allocated),
                                rss_KiB=int(resident), footprint_KiB=int(footprint), peak_rss_KiB=int(peak)))
    if not samples:
        raise ValueError("No comparable startup samples")
    with (out / "startup.tsv").open("w", newline="") as f:
        writer = csv.DictWriter(f, samples[0], delimiter="\t")
        writer.writeheader()
        writer.writerows(samples)
    for stage in STAGES:
        group = [s for s in samples if s["stage"] == stage]
        med = {key: statistics.median(s[key] for s in group) for key in tuple(samples[0])[2:]}
        print(f"{stage}, {len(group)} trials, medians {med['ms']:.3f} ms, {med['metal_KiB']:g} KiB Metal, "
              f"{med['footprint_KiB']:g} KiB footprint, {med['peak_rss_KiB']:g} KiB peak RSS")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("rounds", type=int, help="one fresh process per visit per round")
    visits = p.add_mutually_exclusive_group()
    visits.add_argument("--travelers", action="store_true", help="use the three flights and Friends instead of hollows")
    visits.add_argument("--village", action="store_true", help="use Orrin, the stew, Crumb and Cuckoo")
    p.add_argument("--gap-ms", type=int, default=0, help="quiet time before each trial")
    variant = p.add_mutually_exclusive_group()
    variant.add_argument("--profile-start", action="store_true", help="measure startup memory and time in trials")
    variant.add_argument("--before-title", choices=["pause", "rebuild"],
                         help="interrupt before the first frame and compare the full 16-frame series")
    variant.add_argument("--after-entry", type=int, nargs="+", choices=range(1, 16), metavar="FRAME",
                         help="rebuild after each specified play frame (1 to 15) in separate trials")
    p.add_argument("--pair-depth", action="store_true", help="also run private presentation depth")
    p.add_argument("--baseline", type=Path, help="compare all reference frames to an earlier run directory")
    args = p.parse_args()
    if not 1 <= args.rounds <= 99 or not 0 <= args.gap_ms <= 60000:
        p.error("use 1 to 99 rounds and 0 to 60000 ms between processes")
    if args.after_entry and len(set(args.after_entry)) != len(args.after_entry):
        p.error("list each play frame once per round")
    scenes = tuple(TRAVELERS if args.travelers else VILLAGE if args.village else HOLLOWS)
    baseline = reference_set(args.baseline, scenes) if args.baseline else None
    os.chdir(ROOT)
    resource.setrlimit(resource.RLIMIT_CORE, (0, resource.getrlimit(resource.RLIMIT_CORE)[1]))
    Path("build").mkdir(exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="cold-entries.", dir="build"))
    print(out, flush=True)
    try:
        prepare(out, scenes)
    except subprocess.CalledProcessError as error:
        raise SystemExit(f"Preparation failed ({error.returncode}), see {out / 'prepare.log'}") from error
    with (out / "build.txt").open("w") as f:
        print(platform.mac_ver()[0], platform.machine(), args, file=f)
        print(subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(), file=f)
        for binary in (CHECK, CHECK.with_name("default.metallib")):
            print(binary.name, hashlib.sha256(binary.read_bytes()).hexdigest(), file=f)
    rows = []
    for i in range(args.rounds):
        offset = i % len(scenes)
        for j, scene in enumerate(scenes[offset:] + scenes[:offset]):
            depths = ["default", "private"] if args.pair_depth else ["default"]
            # Rotation moves each location to the other parity next round.
            if j % 2:
                depths.reverse()
            for depth in depths:
                for after in args.after_entry or [None]:
                    if args.gap_ms:
                        time.sleep(args.gap_ms / 1000)
                    label = f"{i+1:02d}-{scene}-{depth}"
                    if after:
                        label += f"-frame-{after:02d}"
                    rows.append(launch(out, scene, depth, label, profile=args.profile_start,
                                       interrupt=args.before_title, after=after))
    # Keep the readback runs after the trials. A failed reference is
    # still a failure, even if the next process supplies the images.
    for scene in scenes:
        for attempt in (1, 2):
            rows.append(launch(out, scene, "default", f"reference-{scene}-{attempt}", True))
            if rows[-1]["launch_ok"]:
                break
    status = report(out, rows, baseline)
    if args.profile_start:
        startup_report(out, rows)
    return status


if __name__ == "__main__":
    raise SystemExit(main())
