"""Small failure cases for the shared presentation and the release schedule."""
from collections import Counter
import contextlib
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile
from unittest.mock import patch

from PIL import Image
import presentation
import release
from viewplan import refused
import tour
import visibility
import weight


def test_frames():
    with tempfile.TemporaryDirectory() as folder:
        file = Path(folder, "trace")
        for raw in (b"", b"a\n", b"a\nb", b"a\nb\nc\n", b"a\nb\nextra"):
            file.write_bytes(raw)
            refused(ValueError, presentation.count_frames, file, 1)
            refused(ValueError, tour.replay, (), {}, 480, "must-not-start", file, True)
        file.write_bytes(b"a\nb\n")
        presentation.count_frames(file, 1)
        refused(ValueError, presentation.count_frames, file, 2)
    with patch.dict(visibility.views, {"absent": []}):
        refused(ValueError, presentation.roster)
    with patch.object(weight, "routes", [Path("build/missing.txt")]):
        refused(ValueError, presentation.roster)
    print("PASS missing routes, partial recordings and incomplete presentation logs refused")


def test_share():
    frame = Image.new("RGB", (2, 2))
    points = {"bend": 0, "roof": 1}
    path = Path("build/lane.txt")
    checked = []

    def fake(args, **kwargs):
        checked.append(args)
        assert args[args.index("--trace") + 1] == str(path)
        assert args[args.index("--frames") + 1] == "2"
        assert "--verify-lane" in args
        Path(args[args.index("--bench")+1]).write_text("area\n12\n14\n")
        if "--save-times" in args:
            Path(args[args.index("--save-times")+1]).write_text("durable")
        for file in args:
            if file.endswith(".bmp"):
                frame.save(file)

    with contextlib.ExitStack() as stack:
        mock = stack.enter_context
        mock(contextlib.redirect_stdout(io.StringIO()))
        mock(patch.object(presentation, "fresh"))
        mock(patch.object(presentation, "roster", return_value=["lane"]))
        mock(patch.object(tour, "markers", return_value=points))
        mock(patch.object(Path, "read_bytes", return_value=b"a\nb\nc\nd\n"))
        mock(patch.object(subprocess, "run", side_effect=fake))
        mock(patch.object(weight, "routes", [path]))
        limit = mock(patch.object(weight, "overweight", return_value=False))
        mock(patch.dict(visibility.views, {"lane": ["roof"]}, clear=True))
        full = mock(patch.object(visibility, "capture", return_value={"roof": frame}))
        suite = presentation.Presentation()
        samples, writes = [], []
        args = dict(route=str(path), index="build/lane-points.txt", verify=True)
        result = suite.capture(["bend"], **args, metrics=lambda rows: samples.extend(rows),
                               save_times=lambda _, log: writes.append(log.read_text()))
        suite.finish()
        assert len(checked) == 1 and checked[0].count("--snap") == 2
        assert result.keys() == {"bend"} and suite.done == {"lane": 2} and suite.shared == 4
        assert samples == [{"area": "12"}, {"area": "14"}] and writes == ["durable"]
        full.assert_called_once_with(["roof"], binary="build/fullview", route=str(path), index=args["index"])
        limit.assert_called_once()
        refused(ValueError, suite.play, "lane")
        with patch.object(tour, "capture") as separate:
            suite.capture(width=320, **args)
            suite.capture(width=640, **args)
            suite.capture(binary="other", **args)
            suite.capture(index="other", verify=True, route=str(path))
            suite.capture(["bend"], route=str(path), index=args["index"])
            assert separate.call_count == 5
        with patch.object(tour, "replay", return_value={}):
            refused(ValueError, presentation.Presentation().play, "lane")
        limit.return_value = True
        refused(AssertionError, presentation.Presentation().play, "lane")
        limit.return_value = False
        full.return_value = {}
        refused(ValueError, presentation.Presentation().play, "lane")
        full.return_value = {"roof": Image.new("RGB", (2, 2), "red")}
        refused(AssertionError, presentation.Presentation().play, "lane")
    print("PASS one replay, separate widths and reference, all metrics, save, budget and image assertions")


def test_schedule():
    fixed = Counter(["bash tools/trace.sh", "bash tools/package.sh", "python3 tests/packaged.py",
                     "bash tests/run.sh build/adventure", "bash tests/run.sh build/sanitize",
                     "qemu-arm-static a", "python3 tests/jerks.py"])
    old = fixed + Counter(["python3 tests/graphics.py", "python3 tests/weight.py",
                           "bash tests/replays.sh --visibility", "python3 tests/nosy.py",
                           "python3 tests/battered.py 25"])
    new = fixed + Counter(["python3 tests/graphics.py --presentation", "python3 tests/nosy.py 20 1 83",
                           "python3 tests/battered.py 25 83"])
    release.compare(old, new, 83)
    for step in new:
        refused(ValueError, release.compare, old, new + Counter([step]), 83)
        refused(ValueError, release.compare, old, new - Counter([step]), 83)
    refused(ValueError, release.compare, old, new, 81)
    doubled = Counter(["python3 tests/jerks.py"])
    refused(ValueError, release.compare, old + doubled, new + doubled, 83)
    # Only the timing shell crosses into this directory. No game, checkout,
    # package or real build scripts are available to the synthetic recipes.
    with tempfile.TemporaryDirectory(prefix="release tests ") as folder:
        root = Path(folder)
        (root / "evidence").mkdir()
        (root / "driver.py").write_bytes(Path(release.__file__).read_bytes())
        body = """ok fail: private SHELL := python3
ok fail: private .SHELLFLAGS = driver.py evidence $@ -c
ok:
\t@printf '%s' 'two words'
\t@echo done
fail:
\t@exit 19
"""
        env = {k: v for k, v in os.environ.items() if k not in ("MAKEFLAGS", "MAKEFILES", "MFLAGS")}
        result = subprocess.run(["make", "-sf", "-", "-kj2", "ok", "fail"], cwd=root,
                                input=body, env=env, capture_output=True, text=True)
        assert result.returncode and "FAIL fail (19)" in result.stdout + result.stderr, result
        assert (root / "evidence/ok.log").read_text() == "two wordsdone\n"
        rows = (root / "evidence/ok.jsonl").read_text().splitlines()
        assert len(rows) == 2 and all(json.loads(r)[1] == 0 for r in rows)
    print("PASS release plan rejects duplicate, missing or mismatched commands and propagates failures")


if __name__ == "__main__":
    test_frames()
    test_share()
    test_schedule()
