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
import subprocess
import tempfile
import time

from PIL import Image, ImageChops


ROOT = Path(__file__).resolve().parents[2]
SCENES = ("fieldpath", "poolpath", "snowpath", "harppath")
CHECK = ROOT / "build/ios-host/check"
FRAME = re.compile(r"entry-(\d+)-(\d+)-(\d+)\.png")
INTERRUPTED = re.compile(r"Interrupted entry (\d+) page (\d+) tick (\d+)")
COMMAND = re.compile(
    r"DFMetalGL: command (\d+) failed \(([^)]+)\) at (\d+x\d+), (\d+) passes, "
    r"(\d+) draws, (\d+) upload bytes")
COST = re.compile(r"DFMetalGL command \d+, (\d+) KiB at submission, (\d+) blits, "
                  r"frame (\d+) triangles, (\d+) shadow draws, (\d+) shadow triangles")
ENCODER = re.compile(r"encoder (.+?), state (\w+) \(")


def prepare(out):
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
        pilot = out / "pilot"
        pilot.mkdir()
        run("build/adventure", pilot, "dotsbook", "route")
        for name in SCENES:
            run("build/ios-host/visit", name, pilot / "route", out / f"verify-{name}", out / name)


def launch(out, name, depth, label, reference=False):
    folder = out / label
    folder.mkdir()
    card = folder / "visitor"
    shutil.copytree(out / name, card)
    env = dict(os.environ, DF_METAL_DIAGNOSTICS="1", DF_PROBE_INTERRUPTION="1", MTL_DEBUG_LAYER="1")
    if depth == "private":
        env["DF_PRIVATE_PRESENT_DEPTH"] = "1"
    else:
        env.pop("DF_PRIVATE_PRESENT_DEPTH", None)
    if reference:
        env["DF_STARTUP_REPORT"] = "1"
    else:
        env.pop("DF_STARTUP_REPORT", None)
    flag = "--entry-reference" if reference else "--entry"
    log = folder / "run.log"
    with log.open("wb") as f:
        result = subprocess.run([CHECK, card, folder, flag, name],
                                env=env, stdout=f, stderr=subprocess.STDOUT)
    lines = log.read_text()
    actual = re.search(r"presentation depth (tile|private)", lines)
    finished = re.search(r"^PASS entry, area (\d+), tick (\d+), (reference|trial)$", lines, re.M)
    role = "reference" if reference else "trial"
    ok = (result.returncode == 0 and finished and finished[3] == role and actual
          and int(finished[1]) == 88 + SCENES.index(name) and int(finished[2]) == 14
          and not COMMAND.search(lines) and (depth != "private" or actual[1] == "private"))
    if not ok:
        print(f"FAILED {label}, see {log}", flush=True)
    return dict(visit=label, scene=name, role=role,
                request=depth, actual=actual[1] if actual else "", code=result.returncode,
                launch_ok=bool(ok), command="", error="", size="", passes="", draws="",
                upload="", allocatedKiB="", blits="", triangles="", shadows="", shadowTriangles="",
                incomplete="", recovery="", frames=0, mismatch="", differentPixels="")


def snapshot(folder, reference):
    frames = {}
    for path in folder.glob("entry-*.png"):
        m = FRAME.fullmatch(path.name)
        if not m:
            raise ValueError(path)
        index, page, tick = map(int, m.groups())
        # Title, Continue, then fourteen ticks of the earned hollow visit.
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
        row["allocatedKiB"], row["blits"], row["triangles"], row["shadows"], row["shadowTriangles"] = m.groups()
    states = [f"{n} {s}" for n, s in ENCODER.findall(lines) if s != "completed"]
    row["incomplete"] = " / ".join(states)
    if row["launch_ok"]:
        images = snapshot(folder, row["role"] == "reference")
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
    row["differentPixels"] = pixels
    if pixels:
        row["mismatch"] = "image"


def reference_set(previous):
    """Only use the four complete clean captures. Never retrace a failed visit."""
    images = {}
    with (previous / "report.tsv").open(newline="") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            if row["role"] == "reference" and row["launch_ok"] == "True" and not row["mismatch"]:
                scene = row["scene"]
                if scene in images or scene not in SCENES:
                    raise ValueError(f"Invalid reference set at {previous}")
                images[scene] = snapshot(previous / row["visit"], True)
    if set(images) != set(SCENES):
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


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("rounds", type=int, help="one fresh process per hollow per round")
    p.add_argument("--gap-ms", type=int, default=0, help="quiet time before each trial")
    p.add_argument("--pair-depth", action="store_true", help="also run private presentation depth")
    p.add_argument("--baseline", type=Path, help="compare all reference frames to an earlier run directory")
    args = p.parse_args()
    if not 1 <= args.rounds <= 99 or not 0 <= args.gap_ms <= 60000:
        p.error("use 1 to 99 rounds and 0 to 60000 ms between processes")
    baseline = reference_set(args.baseline) if args.baseline else None
    os.chdir(ROOT)
    resource.setrlimit(resource.RLIMIT_CORE, (0, resource.getrlimit(resource.RLIMIT_CORE)[1]))
    Path("build").mkdir(exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="cold-entries.", dir="build"))
    print(out, flush=True)
    try:
        prepare(out)
    except subprocess.CalledProcessError as error:
        raise SystemExit(f"Preparation failed ({error.returncode}), see {out / 'prepare.log'}") from error
    with (out / "build.txt").open("w") as f:
        print(platform.mac_ver()[0], platform.machine(), args, file=f)
        print(subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(), file=f)
        for binary in (CHECK, CHECK.with_name("default.metallib")):
            print(binary.name, hashlib.sha256(binary.read_bytes()).hexdigest(), file=f)
    rows = []
    for i in range(args.rounds):
        offset = i % len(SCENES)
        for j, scene in enumerate(SCENES[offset:] + SCENES[:offset]):
            depths = ["default", "private"] if args.pair_depth else ["default"]
            # Rotation moves each location to the other parity next round.
            if j % 2:
                depths.reverse()
            for depth in depths:
                if args.gap_ms:
                    time.sleep(args.gap_ms / 1000)
                rows.append(launch(out, scene, depth, f"{i+1:02d}-{scene}-{depth}"))
    # Keep the readback runs after the trials. A failed reference is
    # still a failure, even if the next process supplies the images.
    for scene in SCENES:
        for attempt in (1, 2):
            rows.append(launch(out, scene, "default", f"reference-{scene}-{attempt}", True))
            if rows[-1]["launch_ok"]:
                break
    return report(out, rows, baseline)


if __name__ == "__main__":
    raise SystemExit(main())
