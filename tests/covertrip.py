"""Continue a real outdoor save immediately, mid-upload and after reading."""
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from tour import markers


def check(root):
    # Replay to an actual return to title. The generator also checks both
    # banks at the end of the journey against the uninterrupted version.
    trace = Path("build/footlights.txt").resolve()
    marker = markers("build/footlights-points.txt")["aHelmetByTheLake"]
    result = subprocess.run([Path("build/segment").resolve(), trace, "footlights", str(marker)],
                            cwd=root, check=True, stdout=subprocess.PIPE)
    start, frames, offset = map(int, result.stdout.splitlines()[-1].split())
    assert 0 < start <= marker and frames > 1
    opening = trace.read_bytes()[offset:].splitlines(keepends=True)[:2]
    assert len(opening) == 2
    banks = {f.name: f.read_bytes() for f in (root / "seed").iterdir()}
    assert len(banks) >= 2
    previous = None
    total = None
    for hold in (0, 15, 60):
        commands = root / "commands.txt"
        commands.write_bytes(b"0 0 0 0 0 0\n" * (hold * 2) + b"".join(opening))
        bench, shot = root / f"{hold}.csv", root / f"{hold}.bmp"
        subprocess.run(["build/crown", "--hidden", "--width", "480", "--bench", bench,
                        "--seed", root / "seed", "--trace", commands, "--frames", str(hold + 1),
                        "--snap", str(hold), shot], check=True,
                       env=dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy"))
        with bench.open() as f:
            rows = list(csv.DictReader(f))
        assert len(rows) == hold + 1
        for i, row in enumerate(rows[:-1]):
            assert row["page"] == "0" and row["render_area"] == "0"
            assert 0 <= int(row["vertex_bytes"]) <= (0 if i < 5 else 128 * 1024)
            assert 0 <= int(row["gate_pieces"]) <= 6 and row["gate_fallback"] == "0"
        last = rows[-1]
        assert last["page"] == "2" and last["area"] == last["render_area"] == "31"
        assert sum(int(r["map_built"]) for r in rows) == 1 and last["gate_pending"] == "0"
        assert all(not int(r[k]) for r in rows for k in
                   ("gate_cancel", "map_evicted", "paint_bytes", "district_allocs"))
        assert not any(float(r["save_ms"]) for r in rows)
        sent = sum(int(r["vertex_bytes"]) for r in rows)
        left = int(last["vertex_bytes"])
        if not hold:
            total = sent
            assert left == total > 0
        elif hold == 15:
            assert 0 < left < total
        else:
            assert not left and last["map_hit"] == "1" and last["gate_fallback"] == "0"
        assert total == sent
        picture = shot.read_bytes()
        assert previous is None or picture == previous
        previous = picture
        assert banks == {f.name: f.read_bytes() for f in (root / "seed").iterdir()}
        print("PASS Bellbough after", hold, "cover frames,", left, "bytes left, same view and banks")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir="build") as folder:
        check(Path(folder))
