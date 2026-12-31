"""Run the whole release once under build.sh's lock, retaining per-target evidence."""
from collections import Counter, deque
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import time


def gameplay(command, output, target):
    # The gameplay matrices and flash sweep deliberately keep
    # running after a failure. Surface the short name now, so the fix
    # can be tried while the other checks are still gathering evidence.
    with subprocess.Popen(["/bin/sh", "-c", command], stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as job:
        for row in job.stdout:
            output.write(row)
            # Flash diagnostics follow the route name, often many minutes
            # before the sweep ends. Make those frame numbers readable too.
            if target == "check-flashes" or row.startswith(b"FAIL "):
                output.flush()
            if row.startswith(b"FAIL "):
                print(f"{target} reported {row.decode(errors='replace').rstrip()} "
                      f"in {output.name}. Other checks continue.", file=sys.stderr, flush=True)
        return job.wait()


def recipe(folder, target, flag, command):
    """Make calls this as a shell only for the measured test targets."""
    assert flag == "-c"
    log = Path(folder, target + ".log")
    start = time.monotonic()
    offset = start - float(os.environ.get("CROWN_CHECK_START", start))
    if not log.exists():
        print(f"Starting {target} at +{offset:.1f}s", flush=True)
    with log.open("ab") as output:
        before = output.tell()
        if target == "check-flashes" or command.startswith("bash tests/run.sh "):
            code = gameplay(command, output, target)
        else:
            code = subprocess.call(["/bin/sh", "-c", command], stdout=output, stderr=subprocess.STDOUT)
    elapsed = time.monotonic() - start
    with log.with_suffix(".jsonl").open("a") as output:
        print(json.dumps([command, code, elapsed, offset]), file=output)
    if code:
        print(f"FAIL {target} ({code}) in {log}", file=sys.stderr)
        # The last several hundred lines after one bad fixture may all
        # say PASS. Show its diagnosis, including the failed route name.
        context = deque(maxlen=12)
        with log.open("rb") as stream:
            stream.seek(before)
            for row in stream:
                context.append(row)
                if row.startswith(b"FAIL "):
                    break
        print(b"".join(context).decode(errors="replace"), end="", file=sys.stderr)
    return code if code >= 0 else 128 - code


def plan(*targets):
    # Account for every recipe, even on an already-built checkout.
    dry = subprocess.check_output(["make", "--no-print-directory", "-Bn", *targets], text=True)
    return Counter(line.strip() for line in dry.splitlines() if line.strip())


def measured(command):
    # Standalone asset generators such as build/backs are prerequisites,
    # and the embedded check of the ARM game runs only on relink.
    if command.startswith("build/"):
        return not command.startswith("build/backs ")
    return command.startswith(("python3 tests/", "bash tests/", "bash tools/trace.sh",
                               "bash tools/package.sh", "qemu-arm-static ", "python3 -c ",
                               "python3 tools/readalong.py --check", "SDL_VIDEODRIVER=",
                               "python3 tools/embedded.py build/arm-soundcheck",
                               "python3 tools/embedded.py build/crown "))


def compare(standalone, together, seed):
    """Substitute one Tekko render with joint observation and explicit seeds."""
    words = "python3 tests/words.py"
    if standalone[words] != 1 or together[words] != 1:
        raise ValueError("Expected the story vocabulary check exactly once in each plan")
    expected = standalone.copy()
    for command in ("bash tests/run.sh build/adventure", "python3 tests/graphics.py", "python3 tests/weight.py", "python3 tests/jerks.py",
                    "bash tests/replays.sh --visibility", "python3 tests/nosy.py",
                    "python3 tests/battered.py", "python3 tests/battered.py 25"):
        if expected.pop(command, 0) != 1:
            raise ValueError(f"Expected one standalone {command}")
    expected.update(["bash tests/run.sh --recorded build/adventure", "python3 tests/graphics.py --tekko",
                     f"python3 tests/nosy.py 20 1 {seed}", f"python3 tests/battered.py 25 {seed} --with-default"])
    if [cmd for cmd in together if cmd.startswith("python3 tests/battered.py")] != [
            f"python3 tests/battered.py 25 {seed} --with-default"]:
        raise ValueError("The two save tests must share one clean replay")
    # Comparing plans alone would miss a stray pass added to both.
    for command in together:
        if command.startswith(("python3 tests/jerks.py", "python3 tests/weight.py",
                               "bash tests/replays.sh", "python3 tests/same.py")) or (
                command.startswith("python3 tests/graphics.py") and
                command != "python3 tests/graphics.py --tekko"):
            raise ValueError(f"Unshared second presentation pass: {command}")
    if "build/flicker" in together:
        raise ValueError("Combined flicker check repeats both board and geometry checks")
    repeated = {c: n for c, n in together.items()
                if n > 1 and measured(c)}
    if repeated:
        raise ValueError(f"Repeated release checks {repeated}")
    if expected != together:
        raise ValueError(f"Release commands differ. Missing {expected - together}, extra {together - expected}")
    for command in ("bash tools/trace.sh", "bash tools/package.sh", "python3 tests/packaged.py",
                    "build/flicker --board", "build/flicker --geometry", "python3 tests/backfaces.py",
                    "bash tests/run.sh --recorded build/adventure", "bash tests/run.sh build/sanitize",
                    "python3 tests/graphics.py --tekko"):
        if together[command] != 1:
            raise ValueError(f"Expected one {command}")


def check_runners(plan):
    """Catch equivalent extra invocations even if both make plans changed."""
    programs = Counter()
    matrices = {}
    for command in plan.elements():
        if not any(k in command for k in ("qemu-arm", "tests/run.sh", "tests/branches.py",
                                           "tests/save_matrix.py", "build/arm-save-matrix")):
            continue
        args = shlex.split(command)
        driver = args[:2] == ["bash", "tests/run.sh"]
        matrix = args[:2] == ["python3", "tests/save_matrix.py"]
        if not (driver or matrix or args[0] in ("qemu-arm-static", "qemu-arm")):
            if args[:2] == ["python3", "tests/branches.py"]:
                raise ValueError("Compare direct routes separately from the release")
            continue
        if "--separate" in args or "--compare" in args:
            raise ValueError("Independent comparison inside the release")
        executables = [a for a in args if a.startswith("build/") and not a.endswith(".txt")]
        if len(executables) != 1:
            raise ValueError(f"Ambiguous test program in {command}")
        program, = executables
        programs[program] += 1
        arm = args[2 if driver or matrix else 0] == "qemu-arm-static"
        if arm != program.startswith("build/arm-"):
            raise ValueError(f"Wrong runner for {program}")
        if matrix:
            routes = args[args.index(program) + 1:]
            if not routes or len(set(routes)) != len(routes):
                raise ValueError("Empty or duplicated save route")
            matrices[program] = set(routes)
    if programs != Counter("build/" + name for name in (
            "adventure", "sanitize", "arm-test", "arm-soundcheck", "arm-pages",
            "arm-headroom", "arm-regions", "save-matrix", "save-matrix-san", "arm-save-matrix")):
        raise ValueError(f"Expected a single pass per test program, got {programs}")
    if (set(matrices) != {"build/save-matrix", "build/save-matrix-san", "build/arm-save-matrix"}
            or not all(items == matrices["build/save-matrix"] for items in matrices.values())):
        raise ValueError("Save matrix routes differ by platform")


def run():
    if any(k in os.environ for k in ("CROWN_ALL_DRAWS", "CROWN_FLASH_WITNESS", "LOOK")):
        raise ValueError("Use custom review modes only for standalone checks")
    start = time.monotonic()
    seed = int(os.environ.get("CHECK_SEED", "2"))
    if not 2 <= seed <= 2147483647:
        raise ValueError("Use CHECK_SEED from 2 to 2147483647. The short save test already uses seed 1.")
    if not __debug__ or os.environ.get("PYTHONOPTIMIZE"):
        raise ValueError("Release tests require Python assertions")
    os.environ.update(CHECK_SEED=str(seed), PYTHONUNBUFFERED="1", LP_NUM_THREADS="1", LOOK="60")
    separate = plan("desktop", "test", "emulate", "check-map", "check-presentation", "check-jerks",
                    "check-flashes", "check-nosy", "check-mash", "check-lives", "check-lastfirst", "check-peace", "check-battered", "package", "check-package")
    scheduled = plan("check-release")
    compare(separate, scheduled, seed)
    check_runners(scheduled)
    required = Counter({cmd: n for cmd, n in scheduled.items() if measured(cmd)})
    subprocess.run([sys.executable, "tests/firstbuild.py"], check=True)
    print("PASS Tekko release, one trace producer and one normal picture and motion pass", flush=True)
    if sys.argv[1:] == ["--plan"]:
        return 0
    folder = Path("build") / Path(tempfile.mkdtemp(prefix="checks.", dir="build")).name
    print(f"Release checks, seed {seed}. Live logs in {folder}", flush=True)
    result = subprocess.call(["make", "-sk", "-j4", "check-release"],
                             env=dict(os.environ, CROWN_EVIDENCE=str(folder), CROWN_CHECK_START=str(start)))
    records, launched = {}, {}
    ran = Counter()
    for path in folder.glob("*.jsonl"):
        rows = [json.loads(row) for row in path.read_text().splitlines()]
        records[path.stem] = sum(row[2] for row in rows)
        launched[path.stem] = rows[0][3]
        ran.update(row[0] for row in rows)
        if any(row[1] for row in rows):
            result = result or 1
    missing = required - ran
    if missing or ran - scheduled:
        print(f"FAIL execution differs from plan. Missing {missing}, extra {ran - scheduled}")
        result = result or 1
    elapsed = time.monotonic() - start
    for step in sorted(records, key=records.get, reverse=True):
        print(f"{step:<22} {records[step]:8.1f}s   started at +{launched[step]:.1f}s")
    print(f"{'FAIL' if result else 'PASS'} release wall time {elapsed:.1f}s")
    (folder / "summary.json").write_text(json.dumps(dict(seed=seed, exit=result, seconds=elapsed,
                                                         targets=records, first_start=launched), indent=2) + "\n")
    return result


if __name__ == "__main__":
    sys.exit(recipe(*sys.argv[1:]) if len(sys.argv) == 5 else run())
