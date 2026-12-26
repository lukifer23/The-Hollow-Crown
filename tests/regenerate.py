"""A relinked survey can agree exactly without rebuilding paint on every make."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import subprocess
import tempfile


def exercise(root):
    driver = root / "survey.sh"
    shutil.copyfile("tools/survey.sh", driver)
    generator = root / "probe"
    counter = root / "visits"
    product = root / "map"
    receipt = root / "map.receipt"
    generator.write_text("""#!/bin/bash
set -eu
printf '+' >> visits
printf 'map of %s\\n' "$1"
test "$1" != abort
""")
    generator.chmod(0o755)

    def run(area="vale", fails=False):
        call = subprocess.run(["bash", driver, product, generator, area], cwd=root,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        assert bool(call.returncode) == fails, call.stderr

    run()
    initial = product.stat().st_mtime_ns
    run()
    assert counter.read_bytes() == b"+"
    for file in (driver, generator):
        with file.open("a") as stream:
            stream.write("# new build\n")
        run()
        run()
    assert counter.read_bytes() == b"+++" and product.stat().st_mtime_ns == initial
    saved = receipt.read_bytes()
    run("abort", True)
    assert saved == receipt.read_bytes() and product.read_bytes() == b"map of vale\n"
    run("march")
    assert product.read_bytes() == b"map of march\n"
    receipt.write_bytes(saved)
    run()
    assert product.read_bytes() == b"map of vale\n"
    product.unlink()
    run()
    product.write_bytes(b"incomplete")
    run()
    assert product.read_bytes() == b"map of vale\n"
    assert counter.read_bytes() == b"+" * 8
    receipt.unlink()
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(run, ("ridge", "ridge")))
    assert product.read_bytes() == b"map of ridge\n"
    before = counter.stat().st_size
    run("ridge")
    assert before == counter.stat().st_size
    assert list(root.glob("map.*")) == [receipt]


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temp:
        exercise(Path(temp))
    print("PASS unchanged output and mtime, edits, changed arguments, interrupted generation and parallel survey")
