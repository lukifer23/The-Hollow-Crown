"""Small failure cases for the shared presentation and the release schedule."""
from collections import Counter
import ast
import contextlib
import io
import json
import os
import re
from pathlib import Path
import subprocess
import tempfile
from unittest.mock import patch

from PIL import Image
import presentation
import scene_report
import save_compare
import field_report
import segment
import motion
import release
from viewplan import refused
import tour
import visibility
import weight


def test_stretches():
    points = "leave 27\ngate 60\nriver 83\nend 107\nhome 114"
    assert segment.spans(points, "leave", "gate+2", ["river:home"], 115) == {
        "leave": (27, 63), "river": (83, 115)}
    for extra in ["river", "river:unknown", "leave:gate", "../bad:gate",
                  "river:gate", "gate:river+-2", "end:home+1"]:
        refused(ValueError, segment.spans, points, "leave", "gate", [extra], 115)
    refused(ValueError, segment.spans, points + "\ngate 61", "leave", "gate", [], 115)
    refused(ValueError, segment.spans, points, "leave", "gate", ["end:home"] * 8, 115)


def test_field_pairs():
    # Timing is allowed to change. The clock, the rest of the cast, save
    # boundaries and every frame of play must still be accounted for.
    base = dict(frame="0", area="0", page="7")
    stage = dict(base, omit="all", moving_tris="8", clock="2", resident_kib="35000",
                 **{name + "_vertices": "3" for name in field_report.LAYERS})
    frame = dict(base, phase="play", party_tris="1", save_ms="3", ms="19", draw="5")
    save = dict(base, tick="1", durable="1")
    bare = dict(stage, omit="party", party_vertices="0", moving_tris="7", resident_kib="32000")
    cut = dict(frame, party_tris="0", draw="4", save_ms="2")
    ledger = {"full": {"": [stage], ".frames": [frame], ".saves": [save]},
              "bare": {"": [bare], ".frames": [cut], ".saves": [dict(save)]}}
    args = (["full", "bare"], 1, 0)
    with patch.object(field_report, "series", lambda path, kind: iter(ledger[path][kind])), \
            contextlib.redirect_stdout(io.StringIO()):
        field_report.compare(*args)
        for row, replacement in [(bare, dict(clock="3")), (bare, dict(wildlife_vertices="0")),
                                 (bare, dict(party_vertices="3")), (cut, dict(draw="nan")),
                                 (cut, dict(save_ms="0")), (ledger["bare"][".saves"][0], dict(durable="0")),
                                 (ledger["bare"], {".frames": []}), (ledger["bare"], {".saves": []})]:
            with patch.dict(row, replacement):
                refused(ValueError, field_report.compare, *args)


def test_save_reserve():
    # The journey macro counts itself. Additional independent fields or
    # array writers need their own space, even on a mostly empty map.
    source = Path("src/platform/save.c").read_text()
    writer = source.split("PROGRESS(WRITE)", 1)[1].split("if (b.i > BANK_BYTES", 1)[0]
    before, after = writer.split("#define WRITE_JOURNEY")
    body = before + after.split("#undef WRITE_JOURNEY", 1)[1]
    loops = re.findall(r"^        for \((.+)\)", body, re.M)
    assert len(loops) == 29, "check ARRAY_TAGS against the repeated writes"
    fixed = [int(n) for line in loops for n in re.findall(r"< (\d+);", line)]
    sizes = re.search(r"FIXED_ARRAY_TAGS = ([^,]+)", source)[1]
    assert fixed == list(map(int, sizes.split("+"))), "check fixed save arrays"
    singles = int(re.search(r"SINGLE_TAGS = (\d+)", source)[1])
    assert body.count("put(&b,") == 2 * (len(loops) + singles), "unbudgeted save field"
    for action in ("PAIR", "WRITE_JOURNEY", "READ_JOURNEY"):
        assert source.count("JOURNEY_WORDS(" + action + ")") == 1
    print("PASS save writer, single fields, arrays and journey words")


def test_saving_ticks():
    stats = save_compare.distribution([30, 50, 60, 100, 150, 200, 201])
    assert stats["over"] == (6, 5, 4, 3, 2, 1) and stats["p90"] is None
    stats = save_compare.distribution(range(1, 1001))
    assert (stats["median"], stats["p90"], stats["p95"], stats["p99"], stats["p999"]) == (
        500.5, 900, 950, 990, 999)
    with tempfile.TemporaryDirectory() as d:
        frames, saves = Path(d, "frames.csv"), Path(d, "saves.csv")

        def session(name, phase="transition", revision=2, duration=54, durable=1, area=0):
            frames.write_text("frame,phase,ms,save_ms,area,width,rss_kib,stream_ms,map_cpu_ms,upload_ms,stream_kib\n"
                              f"0,{phase},{duration},40,{area},480,52000,0,0,0,0\n")
            saves.write_text(",".join(save_compare.EVENT + [k + "_ms" for k in save_compare.STAGES]) +
                             "\n0,0,2,0,page,1,104,1,15,48,1,1,1,1,3,1,1,2\n"
                             f"0,1,2,0,page,{revision},128,{durable},25,31,1,1,1,1,9,1,1,2\n")
            return save_compare.Session(name, frames, saves)

        a, b = session("a"), session("b", duration=55)
        save_compare.match([a, b])
        assert a.times["total"] == [15, 25] and a.times["saving frame"] == [54]
        assert len(list(a.outliers())) == 2
        refused(ValueError, session, "failed", "transition", 2, 54, 0)
        for changed in (session("copy"), session("c", revision=3, duration=56),
                        session("d", phase="menu", duration=57), session("e", area=9, duration=58)):
            refused(ValueError, save_compare.match, [a, changed])


def test_scene_pairs():
    report = scene_report
    row = dict.fromkeys(report.TIMES + report.COUNTS + report.CONTEXT, "1")
    row.update(frame="0", phase="play", area="0", ms="31", save_ms="0", rss_kib="42000")
    samples = [[row, dict(row, frame="1", phase="menu"), dict(row, frame="2")] for _ in range(2)]
    out = io.StringIO()
    with patch.object(report, "rows", lambda i: iter(samples[i])), contextlib.redirect_stdout(out):
        report.compare([0, 1], 3, 0)
        assert "streak 2 0 0 1" in out.getvalue()
        refused(ValueError, report.compare, [0, 1], 4, 0)
        refused(ValueError, report.compare, [0, 1], 3, 9)
        for key in ("minute", "rain", "area", "site_tris", "width", "source_page"):
            samples[1][1] = dict(samples[0][1], **{key: "3"})
            refused(ValueError, report.compare, [0, 1], 3, 0)
        samples[1][1] = dict(samples[0][1], walker_ms="nan")
        refused(ValueError, report.compare, [0, 1], 3, 0)
        samples[1].pop()
        refused(ValueError, report.compare, [0, 1], 3, 0)
    print("PASS matched scene timings, hidden differences and interrupted traces")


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
        return subprocess.CompletedProcess(args, 0, "jerks 2 ticks, 6000 looks, 5999 followed\n")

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
        with patch.object(visibility, "markers", return_value=points):
            assert visibility.review_views(["lane/roof"]) == {"lane/roof": points["roof"]}
            for bad in (["lane/bend"], ["wrong/roof"], ["lane/roof", "lane/roof"], ["lane"]):
                refused(ValueError, visibility.review_views, bad)
            with patch.dict(visibility.views, {"lane": ()}):
                assert visibility.review_views(["lane/bend"]) == {"lane/bend": points["bend"]}
        full = mock(patch.object(visibility, "capture", return_value={"roof": frame}))
        suite = presentation.Presentation()
        directory = Path(mock(tempfile.TemporaryDirectory()))
        for invalid in ("lane/../bend", "lane/", "other/bend", "lane/roof lane/roof"):
            refused(ValueError, presentation.Presentation().keep_shots, invalid, directory)
        suite.keep_shots("lane/bend lane/roof", directory)
        samples, writes = [], []
        args = dict(route=str(path), index="build/lane-points.txt", verify=True)
        result = suite.capture(["bend"], **args, metrics=lambda rows: samples.extend(rows),
                               save_times=lambda _, log: writes.append(log.read_text()))
        suite.finish()
        for name in ("bend", "roof"):
            with Image.open(directory / f"lane-{name}.png") as saved:
                assert saved.tobytes() == frame.tobytes() and saved.size == frame.size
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
        with patch.object(motion, "fresh"), patch.object(motion, "symbols", return_value={}):
            paired = presentation.Presentation(joints=True)
            samples.clear()
            writes.clear()
            checked.clear()
            for width in (320, 400, 640):
                refused(ValueError, lambda: paired.capture(["roof"], width=width, **args))
            assert not checked
            images = paired.capture(["bend"], width=480, **args, metrics=lambda rows: samples.extend(rows),
                                    save_times=lambda _, log: writes.append(log.read_text()))
            paired.finish()
            assert len(checked) == 1
            cmd = checked[0]
            assert cmd[0] == "build/jerks" and cmd.count("--snap") == 2
            assert cmd[cmd.index("--width") + 1] == "480"
            assert images.keys() == {"bend"} and len(samples) == 2 and writes == ["durable"]
            assert paired.motion.frames == 2 and paired.motion.followed == 5999
            assert paired.shared == 6 and paired.done == {"lane": 2}
            refused(ValueError, lambda: paired.capture(["roof"], **args))
            # No gallery at all. The same motion, visibility and budget
            # checks are still mandatory for every other route.
            silent = presentation.Presentation(joints=True)
            silent.finish()
            assert len(checked) == 2 and checked[1].count("--snap") == 1
            assert silent.done == {"lane": 2} and silent.motion.done == {"lane"}
            assert silent.shared == 4 and limit.call_count == full.call_count == 3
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


def test_motion():
    roster = presentation.roster()
    assert "odyssey" in roster and set(roster) == {"adventure", "visor", *Path("tests/routes.txt").read_text().split()}
    report = "jerks 7 ticks, 7000 looks, 6800 followed\n"
    warning = "jerk 0x123 looks 4 jumps 2 leaps 1 worst 1.7 tick 2\n"
    with patch.object(motion, "fresh"), patch.object(motion, "symbols", return_value={0x123:"stag"}):
        run = motion.Motion({"road"})
        refused(ValueError, run.finish)
        refused(ValueError, run.record, "road", "", 7)
        refused(ValueError, run.record, "road", report*2, 7)
        refused(ValueError, run.record, "other", report, 7)
        refused(ValueError, run.record, "road", report+"jerk missing totals", 7)
        run.record("road", report + warning, 7)
        refused(ValueError, run.record, "road", report, 7)
        with contextlib.redirect_stdout(io.StringIO()):
            refused(AssertionError, run.finish)
    print(f"PASS shared Tekko motion across {len(roster)} routes, missed and repeated reports rejected")


def test_schedule():
    fixed = Counter(["python3 tests/words.py", "bash tools/trace.sh", "bash tools/package.sh", "python3 tests/packaged.py",
                     "bash tests/run.sh build/sanitize",
                     "build/flicker --board", "build/flicker --geometry", "python3 tests/backfaces.py", "qemu-arm-static a"])
    old = fixed + Counter(["bash tests/run.sh build/adventure", "python3 tests/jerks.py", "python3 tests/graphics.py", "python3 tests/weight.py",
                           "bash tests/replays.sh --visibility", "python3 tests/nosy.py",
                           "python3 tests/battered.py", "python3 tests/battered.py 25"])
    new = fixed + Counter(["bash tests/run.sh --recorded build/adventure", "python3 tests/graphics.py --tekko", "python3 tests/nosy.py 20 1 83",
                           "python3 tests/battered.py 25 83 --with-default"])
    release.compare(old, new, 83)
    for standalone in ("python3 tests/battered.py", "python3 tests/battered.py 25 83"):
        extra = Counter([standalone])
        refused(ValueError, release.compare, old + extra, new + extra, 83)
    words = Counter(["python3 tests/words.py"])
    refused(ValueError, release.compare, old - words, new - words, 83)
    refused(ValueError, release.compare, old + words, new + words, 83)
    for step in new:
        refused(ValueError, release.compare, old, new + Counter([step]), 83)
        refused(ValueError, release.compare, old, new - Counter([step]), 83)
    refused(ValueError, release.compare, old, new, 81)
    for command in ("bash tests/run.sh build/adventure", "python3 tests/jerks.py --remaining", "python3 tests/graphics.py --presets",
                    "python3 tests/weight.py --extra", "python3 tests/same.py", "bash tests/replays.sh"):
        extra = Counter([command])
        refused(ValueError, release.compare, old + extra, new + extra, 83)
    combined = Counter(["build/flicker"])
    refused(ValueError, release.compare, old + combined, new + combined, 83)
    for command in ("build/flicker --board", "build/flicker --geometry", "python3 tests/backfaces.py"):
        part = Counter([command])
        refused(ValueError, release.compare, old - part, new - part, 83)
    for duplicate in ("python3 tests/jerks.py", "build/soundcheck", "build/headroom-san --bounds",
                      "python3 -c 'check()'", "SDL_VIDEODRIVER=offscreen build/crown --proof-book"):
        doubled = Counter({duplicate: 2})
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
\t@echo 'bad route' && echo 'FAIL check94' && seq 1 20 && exit 19
"""
        env = {k: v for k, v in os.environ.items() if k not in ("MAKEFLAGS", "MAKEFILES", "MFLAGS")}
        result = subprocess.run(["make", "-sf", "-", "-kj2", "ok", "fail"], cwd=root,
                                input=body, env=dict(env, CROWN_CHECK_START="0"), capture_output=True, text=True)
        assert result.returncode and "FAIL fail (19)" in result.stdout + result.stderr, result
        assert "bad route\nFAIL check94" in result.stderr, result
        assert (root / "evidence/fail.log").read_text().endswith("20\n")
        assert (root / "evidence/ok.log").read_text() == "two wordsdone\n"
        rows = (root / "evidence/ok.jsonl").read_text().splitlines()
        assert len(rows) == 2 and all(json.loads(r)[1] == 0 for r in rows)
        first, second = map(json.loads, rows)
        assert 0 <= first[3] <= second[3]
    print("PASS release plan rejects duplicate, missing or mismatched commands and propagates failures")


def test_package_inputs():
    # The archive in build/ might predate the current executable. A staging
    # mistake must fail before recording, with the missing source named.
    script = Path("tools/package.sh").resolve()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        inputs = ["THIRD_PARTY.md", "packaging/FONT-LICENSE",
                  "packaging/launch.sh", "packaging/replay.sh"]
        for name in [*inputs, "build/First-Light.tar.gz"]:
            path = root / name
            path.parent.mkdir(exist_ok=True)
            path.write_text("present")
        def check():
            return subprocess.run(["bash", script, "--check-inputs"], cwd=root,
                                  capture_output=True, text=True)
        assert check().returncode == 0
        for name in inputs:
            path = root / name
            path.unlink()
            for state in ("missing", "empty"):
                if state == "empty":
                    path.touch()
                result = check()
                assert result.returncode and name in result.stderr, (state, result)
            path.write_text("present")
        assert check().returncode == 0
        assert (root / "build/First-Light.tar.gz").read_text() == "present"
    print("PASS incomplete package inputs rejected before assembly")


def test_queue():
    # Identical make commands can still produce a much longer critical
    # path. Inspect the evaluated graph, without building any prerequisites.
    def edges(goal, cwd=None):
        env = {k: v for k, v in os.environ.items()
               if k not in ("MAKEFLAGS", "MAKEFILES", "MFLAGS", "CROWN_EVIDENCE")}
        result = subprocess.run(["make", "--no-print-directory", "-qp", goal], cwd=cwd,
                                env=dict(env, LC_ALL="C"), text=True, capture_output=True)
        # Query mode returns 1 for an out-of-date target.
        assert result.returncode in (0, 1), result.stderr
        assert ".DEFAULT_GOAL := tekko" in result.stdout
        found = {}
        for line in result.stdout.splitlines():
            target, mark, rest = line.partition(":")
            if mark and target in ("check-release", "check-package", "check-arm-capacity", "matrix-inputs", "emulate", "check-arm-audio",
                                   "check-sanitized", "check-nosy", "check-battered", "check-mash", "check-lives", "check-lastfirst", "check-peace",
                                   "package", "check-native", "check-reading", "check-flashes", "check-pictures", "check-words", "check-folio",
                                   "check-faces", "check-board", "check-geometry", "check-fullwidth", "check-scribe", "check-core") and "=" not in rest:
                found[target] = rest.split()
        return found

    group, solo = edges("check-release"), edges("emulate")
    queue = group["check-release"]
    gate = queue.index(".WAIT")
    first = queue[gate+1:gate+5]
    assert set(first) == {"emulate", "check-pictures", "check-flashes", "package"}
    assert queue[gate+5:gate+7] == ["check-faces", "check-package"]
    # A late start for the ARM save matrix can strand a single
    # emulator at the end of a full rebuild. Keep it near the front.
    assert queue[gate+7] == "check-arm-capacity"
    critical = ["build/arm-regions", "matrix-inputs", "build/arm-pages",
                "build/arm-headroom", "build/arm-save-matrix"]
    assert group["check-arm-capacity"] == solo["check-arm-capacity"] == critical
    assert group["matrix-inputs"] == solo["matrix-inputs"] == ["trace"]
    for edge in critical:
        assert queue.count(edge) == 1 and queue.index(edge) < gate
    assert queue.index("check-battered") < queue.index("check-sanitized")
    for stage in ("check-reading", "check-native"):
        assert queue.count(stage) == 1 and queue.index(stage) < gate
        assert group[stage] == (["trace", "build/ledger"] if stage == "check-native" else ["trace"])
    screen = ["check-words", "check-folio", "check-board", "check-native", "check-reading"]
    # All expensive consumers wait for the *same* early results, even
    # when make keeps going after an error. Direct checks stay independent.
    consumers = ("emulate", "check-pictures", "check-flashes", "check-sanitized",
                 "check-nosy", "check-battered", "check-mash", "check-lives", "check-lastfirst", "check-peace")
    for item in consumers:
        boundary = group[item].index("|")
        assert group[item][boundary + 1:] == screen
        for stage in screen:
            assert group[item].count(stage) == queue.count(stage) == 1 and stage not in solo[item]
        group[item] = group[item][:boundary]
    assert queue.count("check-package") == 1
    assert queue.count("check-pictures") == 1 and not {"check-jerks", "check-presets"} & set(queue)
    assert set(group["check-pictures"]) == {"desktop", "trace", "build/fullview", "build/jerks"}
    assert group["check-arm-audio"] == ["build/arm-soundcheck"]
    assert group["check-battered"] == solo["check-battered"] == ["build/battered", "trace"]
    inputs = {item for target in first + ["check-faces", "check-arm-audio", "check-arm-capacity"] for item in group[target]}
    if Path("build/san/tests/battered.o").is_file():
        inputs.add("build/battered")
    assert queue[0] == "check-words" and group["check-words"] == []
    assert queue[1] == "check-folio" and set(group["check-folio"]) == {"build/fieldink.bin", "build/width.h"}
    assert queue[2] == "check-board" and group["check-board"] == ["build/flicker"]
    assert queue.count("check-geometry") == 1 and queue.index("check-geometry") > gate
    assert group["check-geometry"] == ["build/flicker", "build/backs"]
    assert sorted(queue[3:gate]) == sorted(inputs | {"check-native", "check-reading"}), (queue[:gate], inputs)
    assert set(group["check-fullwidth"]) == {"desktop", "trace"}
    assert set(group["check-scribe"]) == {"desktop", "trace", "build/scribe", "build/scribe-threads"}
    assert set(group["check-faces"]) == {"desktop", "build/sights", "trace"}
    # Each is still part of a standalone test run but can fail independently
    # of the core suite in a release.
    for target in ("check-reading", "check-words", "check-folio", "check-faces", "check-board", "check-geometry", "check-fullwidth", "check-scribe"):
        assert target in solo["check-core"] and target not in group["check-core"]
        assert queue.count(target) == 1
    independent = ["check-arm-audio", "check-arm-capacity"]
    for check in independent:
        assert queue.count(check) == 1 and check not in group["emulate"]
    assert "build/arm-soundcheck" not in group["emulate"]
    assert sorted(group["emulate"] + independent) == sorted(solo["emulate"])
    assert group["check-package"] == ["package"] and solo["check-package"] == []
    # Exercise -k too. Give the real release graph a logging shell
    # instead of the game, SDK or archive. Any failed early check should
    # leave no expensive replay running and no green release.
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        (folder / "release.mk").write_bytes(Path("tests/release.mk").read_bytes())
        (folder / "Makefile").write_text("""SHELL := python3
.SHELLFLAGS = fake.py $@ -c
.DEFAULT_GOAL := tekko
include release.mk
.DEFAULT: ; @:
trace emulate check-flashes check-nosy check-battered check-mash check-lives check-lastfirst check-peace check-package package: ; @:
""")
        (folder / "fake.py").write_text("""import os, sys
target = sys.argv[1]
print(target, os.getenv("JOBS", "-"))
sys.exit(21 if target == os.getenv("REJECT") else 0)
""")
        env = {k: v for k, v in os.environ.items()
               if k not in ("MAKEFLAGS", "MAKEFILES", "MFLAGS", "CROWN_EVIDENCE")}
        # A cold checkout does not wait for the entire sanitizer build.
        # After a source change the object may exist but its link is stale.
        cold = edges("check-release", folder)["check-release"]
        cached = folder / "build/san/tests/battered.o"
        cached.parent.mkdir(parents=True)
        cached.touch()
        warm = edges("check-release", folder)["check-release"]
        assert "build/battered" not in cold
        split = cold.index(".WAIT")
        assert warm == cold[:split] + ["build/battered"] + cold[split:]
        for reject in screen + [""]:
            result = subprocess.run(["make", "-ks", "check-release"], cwd=folder,
                                    env=dict(env, REJECT=reject), capture_output=True, text=True)
            assert bool(result.returncode) == bool(reject), result
            counts = Counter(row.split()[0] for row in result.stdout.splitlines())
            # Folio runs three distinct commands, unless its first one failed.
            expected = dict.fromkeys(screen + ["trace", "check-faces"], 1)
            if reject != "check-folio":
                expected["check-folio"] = 3
            assert all(counts[name] == expected[name] for name in expected), counts
            assert "check-native 3" in result.stdout.splitlines()
            assert all(counts[name] == int(not reject) for name in consumers), counts
    print("PASS early language, folio, board, reading and native matrix, independent geometry, greetings and ARM checks, archive built before inspection")


def test_early_warning():
    with tempfile.TemporaryDirectory() as folder:
        log = Path(folder, "fixture.log")
        warning = io.StringIO()
        with log.open("ab") as output, contextlib.redirect_stderr(warning):
            status = release.gameplay("echo before; echo FAIL check74 >&2; echo after; exit 123",
                                      output, "check-native")
        assert status == 123 and log.read_bytes() == b"before\nFAIL check74\nafter\n"
        assert "check-native reported FAIL check74" in warning.getvalue()
    print("PASS named fixture failures, complete log and original exit status")


def test_motion_warning():
    with tempfile.TemporaryDirectory() as folder:
        warning = io.StringIO()
        # The reporter can read the marker while the remaining routes run.
        command = "echo FAIL eightdoors; echo '546 pixels at 447 310, frame 8401'; echo done; exit 1"
        with contextlib.redirect_stderr(warning):
            assert release.recipe(folder, "check-flashes", "-c", command) == 1
        assert "check-flashes reported FAIL eightdoors" in warning.getvalue()
        assert Path(folder, "check-flashes.log").read_text().splitlines() == [
            "FAIL eightdoors", "546 pixels at 447 310, frame 8401", "done"]
        receipt, = Path(folder, "check-flashes.jsonl").read_text().splitlines()
        assert json.loads(receipt)[:2] == [command, 1]


def test_runners():
    commands = ["bash tests/run.sh --recorded build/adventure", "bash tests/run.sh build/sanitize",
                "bash tests/run.sh qemu-arm-static -L root build/arm-test",
                "qemu-arm-static -L root build/arm-headroom --bounds",
                "qemu-arm-static -L root build/arm-regions", "qemu-arm-static -L root build/arm-pages",
                "qemu-arm-static -L root build/arm-soundcheck"]
    for program in ("build/save-matrix", "build/save-matrix-san", "qemu-arm-static -L root build/arm-save-matrix"):
        commands.append(f"python3 tests/save_matrix.py {program} build/a.txt build/b.txt")
    plan = Counter(commands)
    release.check_runners(plan)
    for bad in ("bash tests/run.sh --separate qemu-arm-static -L root build/arm-test",
                "qemu-arm-static -L another build/arm-headroom --bounds",
                "python3 tests/branches.py build/branch-proof"):
        refused(ValueError, release.check_runners, plan + Counter([bad]))
    for change in ("", " build/a.txt", " build/b.txt build/b.txt", " build/b.txt build/c.txt"):
        bad = commands[-1].split(" build/a.txt")[0] + change
        refused(ValueError, release.check_runners, Counter([*commands[:-1], bad]))
    print("PASS one ARM run per program, same distinct save routes on three builds")


def test_matrix():
    """A byte prefix can end halfway through a command. Only complete lines count."""
    import save_matrix as matrix
    line = b'0 0 0 0 0 0\n'
    common = line * 1024
    logs = dict(a=common, b=common + b'0 0 1 0 0 0\n' + line,
                c=common + b'0 0 1 0 0 0\n' + line * 3,
                d=common + b'0 0 2 0 0 0\n' + line)
    plan = matrix.schedule(logs, False)
    assert list(matrix.batches(plan)) == [list(logs)]
    assert list(matrix.batches(matrix.schedule(logs, True))) == [[k] for k in logs]
    for special in ("warmbrick", "odyssey"):
        assert [special] in list(matrix.batches(matrix.schedule(dict(logs, **{special: common}), False)))
    names = list(logs)
    stores = dict(matrix.leaves(Path("."), names, plan))
    assert len(stores) == len(set(stores.values())) == len(names)
    report = ("Opening b 1024\nOpening c 1026\nOpening d 1024\n"
              "PASS a: 1024 ticks,\nPASS b: 1026 ticks,\nPASS c: 1028 ticks,\nPASS d: 1026 ticks,\n")
    matrix.verify(report, names, plan)
    for bad in (report.replace("d 1024", "d 1025"), report.replace("a:", "b:"),
                report.replace("a: 1024", "a: 1022"), report + report, report.split("\n", 1)[1]):
        try:
            matrix.verify(bad, names, plan)
        except ValueError:
            continue
        raise AssertionError("Accepted incomplete or different save coverage")
    print("PASS save openings, branch ownership, length and individual receipts")


def test_branches():
    """A branch needs one exact result per declared member, including the root."""
    with tempfile.TemporaryDirectory(prefix="signed branches ") as folder:
        root = Path(folder)
        (root / "tools").mkdir()
        (root / "tests").mkdir()
        (root / "tools/replays.sh").write_bytes(Path("tools/replays.sh").read_bytes())
        (root / "tests/routes.txt").write_text("river\nmill\nbaker\nloft\n")
        (root / "tests/migration.py").write_text("print('checked old saves')\n")
        (root / "driver").write_text("""set -eu
echo "$2" >> visits
if [[ $2 == groups ]]; then
    echo 1
    echo branch river river
    echo branch river mill
    case "$FAULT" in
        repeat) echo branch river mill ;;
        unknown) echo branch river keeper ;;
        orphan) echo branch baker loft ;;
    esac
fi
if [[ $2 == branch-river ]]; then
    echo 'PASS river flags=0 coins=2 XP=3'
    case "$FAULT" in
        short) exit 0 ;;
        twice) echo 'PASS river flags=0 coins=2 XP=3' ;;
        other) echo 'PASS baker flags=0 coins=2 XP=3' ;;
        child) echo 'FAIL branch at mill' ;;
    esac
    echo 'PASS mill flags=a coins=4 XP=6'
    if [[ $FAULT == late ]]; then exit 13; fi
    exit 0
fi
echo "PASS $2 flags=0 coins=0 XP=0"
""")
        for fault in ("", "separate", "short", "twice", "other", "child", "late", "repeat", "unknown", "orphan"):
            (root / "visits").write_text("")
            direct = fault == "separate"
            args = ["--separate"] if direct else []
            result = subprocess.run(
                ["bash", Path("tests/run.sh").resolve(), *args, "bash", "driver"], cwd=root,
                env=dict(os.environ, JOBS="1", FAULT=fault), text=True, capture_output=True)
            assert bool(result.returncode) == bool(fault and not direct), (fault, result)
            if fault in ("repeat", "unknown", "orphan"):
                assert "Invalid branch" in result.stderr or "Unknown parent" in result.stderr
                continue
            jobs = ["river", "mill"] if direct else ["branch-river"]
            assert (root / "visits").read_text().split() == [
                "start", "finish", "groups", "check0", *jobs, "baker", "loft", "twoRivers", "flagarch"]
            assert "checked old saves" in result.stdout
            assert ("PASS 7 routes and checks" in result.stdout) == (not result.returncode)
    print("PASS separate and joined journeys, every receipt, late failures and invalid trees")


def test_independent_failures():
    """One bad fixture cannot lose a migration or make the group pass."""
    with tempfile.TemporaryDirectory(prefix="route group ") as folder:
        root = Path(folder)
        (root / "tools").mkdir()
        (root / "tests").mkdir()
        (root / "tools/replays.sh").write_bytes(Path("tools/replays.sh").read_bytes())
        (root / "tests/routes.txt").write_text("downriver\n")
        (root / "driver").write_text("""set -eu
echo "$2" >> visits
if [[ "$2" == groups ]]; then echo 2; echo first 1; fi
if [[ "$2" == check0 ]]; then
    case "$BAD_CHECK" in
        1) exit 11 ;;
        2) exit 0 ;;
        3) echo "PASS check1 flags=0 coins=0 XP=0" ;;
        4) echo "PASS check0 flags=0 coins=0 XP=0" ;;
        5) echo "FAIL other" ;;
    esac
fi
echo "PASS $2 flags=0 coins=0 XP=0"
""")
        (root / "tests/migration.py").write_text("""import os, sys
expected = ['--separate'] if os.environ['BAD_CHECK'] == '5' else []
assert sys.argv[1:] == expected + ['bash', 'driver']
with open('visits', 'a') as f:
    print('migration', file=f)
sys.exit(int(os.environ['BAD_MIGRATION']))
""")
        for fixture, migration in ((0, 0), (1, 0), (0, 1), (1, 1), (2, 0), (3, 0), (4, 0), (5, 0)):
            (root / "visits").write_text("")
            # A direct run must include direct migration probes even
            # when the gameplay runner reports a failure.
            direct = ["--separate"] if fixture == 5 else []
            result = subprocess.run(
                ["bash", Path("tests/run.sh").resolve(), *direct, "bash", "driver"], cwd=root,
                env=dict(os.environ, JOBS="1", BAD_CHECK=str(fixture), BAD_MIGRATION=str(migration)),
                text=True, capture_output=True)
            assert bool(result.returncode) == bool(fixture or migration), result
            assert ("FAIL check0" in result.stdout) == bool(fixture)
            assert ("Migration finished in " in result.stdout) == (not migration)
            assert (root / "visits").read_text().split() == [
                "start", "finish", "groups", "check1", "check0", "downriver",
                "twoRivers", "flagarch", "migration"]
        # Same fixtures, including independent joint failures, when
        # migration is allowed to overlap. Every visit exactly once.
        for fixture, migration in ((0, 0), (0, 1), (1, 0), (5, 1)):
            (root / "visits").write_text("")
            direct = ["--separate"] if fixture == 5 else []
            result = subprocess.run(
                ["bash", Path("tests/run.sh").resolve(), *direct, "bash", "driver"], cwd=root,
                env=dict(os.environ, JOBS="2", BAD_CHECK=str(fixture), BAD_MIGRATION=str(migration)),
                text=True, capture_output=True)
            assert bool(result.returncode) == bool(fixture or migration), result
            assert ("FAIL check0" in result.stdout) == bool(fixture)
            assert ("FAIL migration" in result.stdout) == bool(migration)
            assert ("routes and checks in" in result.stdout) == (not fixture and not migration)
            assert ("Migration finished in " in result.stdout) == (not migration)
            assert sorted((root / "visits").read_text().split()) == sorted([
                "start", "finish", "groups", "check1", "check0", "downriver",
                "twoRivers", "flagarch", "migration"])
        # xargs treats zero as unlimited parallelism.
        bad = subprocess.run(["bash", Path("tests/run.sh").resolve(), "bash", "driver"], cwd=root,
                             env=dict(os.environ, JOBS="0"), text=True, capture_output=True)
        assert bad.returncode == 2 and "Invalid worker count" in bad.stderr
        # Native recordings can replace only their own route producers.
        # A stale binary or roster, a different runner and a repeated
        # high-priority fixture must all fail closed.
        program = root / "build/adventure"
        program.parent.mkdir()
        program.write_text("#!/bin/bash\n" + (root / "driver").read_text())
        program.chmod(0o700)
        stamp = root / "build/.recordings.sha256"
        recipe = ["tools/" + name for name in ("trace.sh", "replays.sh", "visor.py", "views.py", "tour.py")]
        for name in recipe:
            (root / name).write_bytes(Path(name).read_bytes())
        traces = ["build/" + name + ".txt" for name in
                  ("adventure", "points", "downriver", "downriver-points", "visor", "visor-points")]
        traces.insert(2, "build/visits.tsv")
        traces.insert(3, "build/spoken.tsv")
        for name in traces:
            (root / name).write_text("one fixture\n")
        (root / "tests/migration.py").write_text("""import sys
assert sys.argv[1:] == ['build/adventure']
with open('visits','a') as f:
    print('migration', file=f)
""")

        def recorded(binary="build/adventure", fails=True, renew=False):
            (root / "visits").write_text("")
            if renew:
                stamp.write_bytes(subprocess.check_output(
                    ["sha256sum", "build/adventure", "tests/routes.txt", *recipe, *traces], cwd=root))
            outcome = subprocess.run(
                ["bash", Path("tests/run.sh").resolve(), "--recorded", binary], cwd=root,
                env=dict(os.environ, JOBS="1", BAD_CHECK="0"), text=True, capture_output=True)
            assert bool(outcome.returncode) == fails, outcome
            return (root / "visits").read_text().splitlines()

        assert not recorded()
        assert recorded(renew=True, fails=False) == ["groups", "check1", "check0", "twoRivers", "flagarch", "migration"]
        assert not recorded("build/sanitize")
        # An independent request cannot rely on a successful trace earlier
        # in the day or silently regenerate the files it was asked to verify.
        good = stamp.read_bytes()
        stamp.write_bytes(b"".join(good.splitlines(keepends=True)[:2]))
        assert not recorded()
        stamp.write_bytes(good)
        for name in ("tools/visor.py", "build/downriver.txt", "build/visor-points.txt",
                     "build/visits.tsv", "build/spoken.tsv"):
            path = root / name
            original = path.read_bytes()
            path.write_bytes(b"changed")
            assert not recorded() and path.read_bytes() == b"changed"
            path.unlink()
            assert not recorded() and not path.exists()
            path.write_bytes(original)
        trace = root / "build/downriver.txt"
        trace.unlink()
        trace.symlink_to("adventure.txt")
        assert not recorded()
        trace.unlink()
        trace.write_text("one fixture\n")
        (root / "tests/routes.txt").write_text("downriver\nupstream\n")
        assert not recorded()
        (root / "tests/routes.txt").write_text("downriver\n")
        program.write_text(program.read_text().replace("echo first 1", "echo first 1; echo first 1"))
        assert not recorded()
        assert recorded(renew=True) == ["groups"]
    print("PASS full producer and recording identity, named completions, fixture order and independent migration failures")


def test_picture_names():
    # The gallery is a single script. A later still or local palette at
    # module scope used to hide a function needed by a different journey.
    path = Path(__file__).with_name("graphics.py")
    helpers = {}
    for stmt in ast.parse(path.read_text(), str(path)).body:
        if isinstance(stmt, ast.FunctionDef):
            helpers[stmt.name] = stmt.lineno
        elif isinstance(stmt, ast.Assign):
            for target in stmt.targets:
                for name in ast.walk(target):
                    if (isinstance(name, ast.Name) and isinstance(name.ctx, ast.Store)
                            and name.id in helpers):
                        raise AssertionError(f"{path.name}:{name.lineno} hides {name.id} from line {helpers[name.id]}")


if __name__ == "__main__":
    test_picture_names()
    test_save_reserve()
    test_package_inputs()
    test_queue()
    test_independent_failures()
    test_branches()
    test_runners()
    test_matrix()
    test_early_warning()
    test_motion_warning()
    test_frames()
    test_scene_pairs()
    test_saving_ticks()
    test_stretches()
    test_field_pairs()
    test_share()
    test_motion()
    test_schedule()
