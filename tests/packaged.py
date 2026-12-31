"""Exercise the exact release recordings and launcher in a disposable sandbox.

There is no device connection. The only executable in place of the game checks
the trace, controller arguments and fresh measurement path, then exits. Paths
to the card, supervisor and temporary directory all point inside the sandbox.
"""
import hashlib
import os
from pathlib import Path
import subprocess
import tarfile
import tempfile

from rotation import check

APP = "hollow-crown-preview"
PACKAGE = Path("build/First-Light.tar.gz")
NAMES = ["adventure", "visor", *Path("tests/routes.txt").read_text().split()]


def put(path, body):
    path.write_text("#!/bin/sh\nset -eu\n" + body + "\n")
    path.chmod(0o755)


def exercise(root):
    stage = root / APP
    stage.mkdir()
    log = root / "arguments"
    temp = root / "memory"
    temp.mkdir()
    with tarfile.open(PACKAGE) as package:
        assert len(package.getmembers()) == len(set(package.getnames()))
        for part in package:
            path = Path(part.name)
            assert part.isfile() and path.parent == Path(APP)
            target = stage / path.name
            target.write_bytes(package.extractfile(part).read())
            target.chmod(part.mode)
    original = (stage / "SHA256SUMS").read_text().splitlines()
    manifest = {name: sha for sha, name in (line.split() for line in original)}
    assert len(original) == len(manifest)
    assert set(manifest) == {f.name for f in stage.iterdir()} - {"SHA256SUMS"}
    for name, sha in manifest.items():
        assert hashlib.sha256((stage / name).read_bytes()).hexdigest() == sha
    assert manifest["crown"] == hashlib.sha256(Path("build/arm/crown").read_bytes()).hexdigest()
    assert os.access(stage / "crown", os.X_OK)
    for name in ("replay.sh", "launch.sh"):
        target = stage / name
        assert target.read_bytes() == (Path("packaging") / name).read_bytes()
        text = target.read_text().replace("/tmp", str(temp)).replace("/home/player", str(root))
        target.write_text(text.replace("/usr/local/bin/appctl", str(root / "controller")))

    records = (stage / "journeys.list").read_text().splitlines()
    assert len(records) == len(NAMES)
    lines = {}
    for row in records:
        name, count, size, sha = row.split()
        trace = Path(f"build/{name}.txt").read_bytes()
        assert len(trace) == int(size) and hashlib.sha256(trace).hexdigest() == sha
        lines[name] = int(count)
        assert lines[name] == trace.count(b"\n") and lines[name] > 0 and not lines[name] % 2
    assert set(lines) == set(NAMES)
    put(root / "doas", 'exec "$@"')
    put(root / "controller", """
case "$1" in
    status)
        echo "appd: running"
        echo "launcher cgroup: populated"
        echo "application cgroup: $BUSY"
        ;;
    launch-application) echo "$2" >"$LOG";;
    *) exit 9;;
esac
""")
    put(root / "df", """
test "$1" = -Pk
echo 'Filesystem 1024-blocks Used Available Capacity Mounted'
free=$RAM
test "$2" != "$ROOT" || free=$CARD
echo "disk 1000000 20 $free 1% $2"
""")
    put(stage / "crown", """
test "$1" = --bench
test ! -e "$2"
test "$3" = --tekko
test "$4 $5" = "--width 640"
test "$7" = --trace && test -s "$8"
test "$9" = --frames && test "$((2 * ${10}))" = "$(wc -l < "$8")"
test "${11}" = --card-test && test "$#" = 11
echo "$6 ${10} $2" > "$LOG"
""")

    def run(name, code=0, busy=False, via="replay.sh", ram=200000, card=700000):
        log.unlink(missing_ok=True)
        env = dict(ROOT=str(root), LOG=str(log), RAM=str(ram), CARD=str(card),
                   PATH=f"{root}:/usr/bin:/bin", BUSY="populated" if busy else "empty")
        result = subprocess.run(["sh", stage / via, name], capture_output=True, env=env)
        assert result.returncode == code, (name, result.stdout, result.stderr)
        assert not list(temp.iterdir()), "Left a trace on the device"
        assert log.exists() == (code == 0), "Unexpected launch"
        return log.read_text().strip() if log.exists() else ""

    # Re-sign the local stub so the launcher can exercise its own checksum gate.
    run("verify", 1, via="launch.sh")
    with (stage / "SHA256SUMS").open("w") as out:
        for name in manifest:
            print(hashlib.sha256((stage / name).read_bytes()).hexdigest(), name, sep="  ", file=out)
    run("verify", 3, busy=True, via="launch.sh")
    for wrong in ("nosuchroute", "../adventure", "bad name", "a;echo"):
        run(wrong, 2, via="launch.sh")
        run(wrong, 2)
    routes = ("adventure", "visor", "peak", "crosswinds", "roost", "nightpost", "casebook",
              "midnight", "yard", "pockets", "thirdcup", "footlights", "millrace", "hammer",
              "thursday", "longtable", "tallrain", "sundrift", "trestle", "farstep", "buttonline", "pearleaf", "warmbrick", "pail", "duckling", "whistle", "hurdle", "portrait", "pennant", "scull", "beeline", "hinges", "plimsoll", "cloudcup", "shutters", "gatewatch", "lampglass", "nightride", "dinah", "turnglass", "turnbell", "knocker", "cushion", "innkeys", "wayside", "goodhands", "captainsround", "onelamp", "oldfriend")
    for route in routes:
        name = "verify" if route == "adventure" else route
        command = run(name, via="launch.sh")
        assert command.startswith(f"sh {stage}/replay.sh {route} >"), command
    run("adventure", 3, ram=8192)
    run("odyssey", 3, ram=70000, card=524288)
    # Exactly the reserve plus half the frame count is still too little.
    # A made-up fixed card size silently becomes a rejection as the journey grows.
    edge = 524288 + lines["odyssey"] // 4
    run("odyssey", 3, ram=70000, card=edge)
    for name in (*routes, "odyssey"):
        check_name = {"adventure": "story", "visor": "inscribe"}.get(name, name)
        result = run(name, ram=70000, card=edge + 1)
        location = root if name == "odyssey" else temp
        assert result.startswith(f"--verify-{check_name} {lines[name] // 2} {location}/crown-journey-")
    path = stage / "journeys.tar.xz"
    with path.open("r+b") as f:
        f.truncate(1024)
    run("peak", 2)
    print("PASS complete manifest, replay arguments, busy supervisor, bad names, space checks and damaged recording")


if __name__ == "__main__":
    check(NAMES, PACKAGE)
    with tempfile.TemporaryDirectory() as folder:
        exercise(Path(folder))
