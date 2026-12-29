"""The combined check must request exactly the same frames as visibility.py."""
import contextlib
import io
from pathlib import Path
import tempfile
from unittest.mock import patch

from PIL import Image

import visibility


def refused(error, func, *args):
    try:
        func(*args)
    except error:
        return
    raise AssertionError(f"{func.__name__} should have raised {error.__name__}")


def test_plan():
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        routes = Path("tests/routes.txt").read_text().split()
        refused(ValueError, visibility.plan, tmp, [])
        # As in replays.sh, the opening and the derived visor recording
        # bracket the named routes. The opening has its own marker file.
        refused(ValueError, visibility.plan, tmp, routes)
        visibility.plan(tmp, ["adventure", *routes, "visor"])
        assert {p.stem for p in tmp.glob("*.views")} == visibility.views.keys()
        total = saved = 0
        for route, selected in visibility.views.items():
            points = visibility.markers(visibility.paths(route)[1])
            names = selected or list(points)
            args = (tmp / f"{route}.views").read_text().splitlines()
            assert len(args) == 3 * len(names)
            for i, name in enumerate(names):
                n = points[name]
                assert args[3*i:3*i+3] == ["--snap", str(n), str(tmp / f"{route}-{n}-{name}.bmp")]
            saved += 1 + max(points[name] for name in names)
            total += len(names)
    print(f"PASS {total} views in {len(visibility.views)} journeys share {saved} drawn frames")


def test_comparison():
    # A missing file, a single differing pixel or a changed index must fail.
    frame = Image.new("RGB", (640, 480))
    with tempfile.TemporaryDirectory() as folder, patch.object(visibility, "markers", return_value={"roof": 23}), \
            patch.object(visibility, "capture", return_value={"roof": frame}) as render:
        tmp = Path(folder)
        target = tmp / "lane-23-roof.bmp"
        frame.save(target)
        with contextlib.redirect_stdout(io.StringIO()):
            visibility.check("lane", ["roof"], tmp)
        render.assert_called_once_with(["roof"], binary="build/fullview", route="build/lane.txt", index="build/lane-points.txt")
        bad = frame.copy()
        bad.putpixel((10, 20), (0, 0, 1))
        bad.save(target)
        refused(AssertionError, visibility.check, "lane", ["roof"], tmp)
        target.rename(tmp / "lane-24-roof.bmp")
        refused(FileNotFoundError, visibility.check, "lane", ["roof"], tmp)
    print("PASS new full submission required, missing or differing frame refused")


if __name__ == "__main__":
    test_plan()
    test_comparison()
