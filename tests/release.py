"""Run the whole release once under build.sh's lock, retaining per-target evidence."""
from collections import Counter
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def recipe(folder, target, flag, command):
    """Make calls this as a shell only for the measured test targets."""
    assert flag == "-c"
    log = Path(folder, target + ".log")
    if not log.exists():
        print(f"Starting {target}", flush=True)
    start = time.monotonic()
    with log.open("ab") as output:
        code = subprocess.call(["/bin/sh", "-c", command], stdout=output, stderr=subprocess.STDOUT)
    elapsed = time.monotonic() - start
    with log.with_suffix(".jsonl").open("a") as output:
        print(json.dumps([command, code, elapsed]), file=output)
    if code:
        print(f"FAIL {target} ({code}) in {log}", file=sys.stderr)
        subprocess.run(["tail", "-n", "12", log], stderr=sys.stderr)
    return code if code >= 0 else 128 - code


def plan(*targets):
    # Account for every recipe, even on an already-built checkout.
    dry = subprocess.check_output(["make", "--no-print-directory", "-Bn", *targets], text=True)
    return Counter(line.strip() for line in dry.splitlines() if line.strip())


def compare(standalone, together, seed):
    """The only differences allowed are the shared rendering and explicit seeds."""
    expected = standalone.copy()
    for command in ("python3 tests/graphics.py", "python3 tests/weight.py",
                    "bash tests/replays.sh --visibility", "python3 tests/nosy.py",
                    "python3 tests/battered.py 25"):
        if expected.pop(command, 0) != 1:
            raise ValueError(f"Expected one standalone {command}")
    expected.update(["python3 tests/graphics.py --presentation",
                     f"python3 tests/nosy.py 20 1 {seed}", f"python3 tests/battered.py 25 {seed}"])
    repeated = {c: n for c, n in together.items()
                if n > 1 and c.startswith(("bash tests/", "python3 tests/", "qemu-arm-static "))}
    if repeated:
        raise ValueError(f"Repeated release checks {repeated}")
    if expected != together:
        raise ValueError(f"Release commands differ. Missing {expected - together}, extra {together - expected}")
    for command in ("bash tools/trace.sh", "bash tools/package.sh", "python3 tests/packaged.py",
                    "bash tests/run.sh build/adventure", "bash tests/run.sh build/sanitize",
                    "python3 tests/graphics.py --presentation"):
        if together[command] != 1:
            raise ValueError(f"Expected one {command}")


def run():
    start = time.monotonic()
    seed = int(os.environ.get("CHECK_SEED", "2"))
    if not 2 <= seed <= 2147483647:
        raise ValueError("Use CHECK_SEED from 2 to 2147483647. The short save test already uses seed 1.")
    if not __debug__ or os.environ.get("PYTHONOPTIMIZE"):
        raise ValueError("Release tests require Python assertions")
    os.environ.update(CHECK_SEED=str(seed), PYTHONUNBUFFERED="1", LP_NUM_THREADS="1", LOOK="60")
    separate = plan("desktop", "test", "emulate", "check-map", "check-presentation", "check-jerks",
                    "check-flashes", "check-nosy", "check-mash", "check-battered", "package", "check-package")
    scheduled = plan("check-release")
    compare(separate, scheduled, seed)
    required = Counter({cmd: n for cmd, n in scheduled.items()
                        if cmd.startswith(("python3 tests/", "bash tests/", "bash tools/trace.sh",
                                           "bash tools/package.sh", "qemu-arm-static "))})
    print("PASS release plan covers the standalone checks with a single trace producer", flush=True)
    if sys.argv[1:] == ["--plan"]:
        return 0
    folder = Path("build") / Path(tempfile.mkdtemp(prefix="checks.", dir="build")).name
    print(f"Release checks, seed {seed}. Live logs in {folder}", flush=True)
    result = subprocess.call(["make", "-sk", "-j4", "check-release"],
                             env=dict(os.environ, CROWN_EVIDENCE=str(folder)))
    records = {}
    ran = Counter()
    for path in folder.glob("*.jsonl"):
        rows = [json.loads(row) for row in path.read_text().splitlines()]
        records[path.stem] = sum(row[2] for row in rows)
        ran.update(row[0] for row in rows)
        if any(row[1] for row in rows):
            result = result or 1
    if not result:
        missing = required - ran
        if missing or ran - scheduled:
            print(f"FAIL execution differs from plan. Missing {missing}, extra {ran - scheduled}")
            result = 1
    elapsed = time.monotonic() - start
    for step in sorted(records, key=records.get, reverse=True):
        print(f"{step:<22} {records[step]:8.1f}s")
    print(f"{'FAIL' if result else 'PASS'} release wall time {elapsed:.1f}s")
    (folder / "summary.json").write_text(json.dumps(dict(seed=seed, exit=result, seconds=elapsed,
                                                         targets=records), indent=2) + "\n")
    return result


if __name__ == "__main__":
    sys.exit(recipe(*sys.argv[1:]) if len(sys.argv) == 5 else run())
