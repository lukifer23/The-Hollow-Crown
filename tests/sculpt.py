"""A bad model must not leave half of a header for the next build."""
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from sculpt import Mesh, export

good = Mesh("pennant")
good.poly(0, 1, (0, 0, 0), (.5, .4, 0), (.1, .8, 0))
bad = Mesh("too_many_points")
for n in range(343):
    x = n * .003
    bad.poly(0, 1, (x, 0, 0), (x, 1, 0), (x, 1, 1))
with TemporaryDirectory() as root:
    original = Path.cwd()
    try:
        os.chdir(root)
        header = Path("build/coats.h")
        header.parent.mkdir()
        header.write_text("previous")
        try:
            export(header.name, [good, bad])
        except AssertionError as error:
            assert error.args[0][0] == bad.name
        else:
            raise AssertionError("oversize mesh accepted")
        assert header.read_text() == "previous"
        assert list(header.parent.iterdir()) == [header]
        export(header.name, [good])
        assert "MODEL(pennant)" in header.read_text()
        assert list(header.parent.iterdir()) == [header]
    finally:
        os.chdir(original)
print("PASS interrupted mesh compilation keeps the previous header and retries")
