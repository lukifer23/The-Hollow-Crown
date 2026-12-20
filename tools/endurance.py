"""One continuous one-hour controller replay with per-circuit Linux process and cache samples."""
import csv
import math
import os
from pathlib import Path
import statistics
import subprocess
import tempfile

from tour import markers


def render(path, route, count):
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
    args = ["build/crown", "--hidden", "--bench", path, "--trace", route,
            "--frames", str(count), "--verify-endurance",
            "--width", os.environ.get("WIDTH", "480")]
    # Like ordinary play, do not synchronize every draw by default. Opt in
    # to measure GPU stalls separately from long-run memory behavior.
    if os.environ.get("SYNC_GPU", "0") == "1":
        args.append("--sync-gpu")
    if os.environ.get("CPU_LIST"):
        args = ["taskset", "-c", os.environ["CPU_LIST"], *args]
    if os.environ.get("VM_KIB"):
        args = ["prlimit", "--as=" + str(1024 * int(os.environ["VM_KIB"])), *args]
    samples = []
    with subprocess.Popen(args, env=env) as game:
        # Observe only this child. Match to the most recent flushed CSV line.
        # No /proc reads, extra system calls or trace parsing in the frame loop.
        statm = Path(f"/proc/{game.pid}/statm")
        while True:
            try:
                game.wait(timeout=.18)
                break
            except subprocess.TimeoutExpired:
                pass
            if not path.exists() or path.stat().st_size < 8192:
                continue
            try:
                resident = int(statm.read_text().split()[1]) * os.sysconf("SC_PAGE_SIZE") // 1024
            except (FileNotFoundError, ProcessLookupError, IndexError):
                continue
            if resident:
                with path.open("rb") as f:
                    f.seek(-1024, 2)
                    frame = int(f.read().split(b"\n")[-2].split(b",")[0])
                samples.append((frame, resident))
        if game.returncode:
            raise subprocess.CalledProcessError(game.returncode, args)
    return samples


def summarize(frames, live, lap):
    times = sorted(float(r["ms"]) for r in frames if r["phase"] == "play")
    transitions = sorted(float(r["ms"]) for r in frames if r["phase"] == "transition")
    added, dropped = (sum(int(r[k]) for r in frames) for k in ("cell_built", "cell_evicted"))
    current = [kib for frame, kib in live if int(frames[0]["frame"]) <= frame <= int(frames[-1]["frame"])]
    def peak(name):
        return max(int(r[name]) for r in frames)
    assert added > 100 and dropped >= 90 and peak("cache_cells") == 36
    assert peak("cell_built") == 1 and peak("cell_bytes") <= 384000 and peak("map_built") == 0
    assert all(int(r["cache_cells"]) <= 36 for r in frames)
    assert len({r["area"] for r in frames}) >= 2 and any(float(r["save_ms"]) > 0 for r in frames)
    assert len(times) > 8000 and len(transitions) >= 20
    def pct(seq, fraction):
        return seq[math.ceil(len(seq)*fraction)-1]
    return dict(lap=lap, frames=len(frames), play=len(times), median_ms=round(statistics.median(times), 4),
                p95_ms=pct(times, .95), p99_ms=pct(times, .99), max_ms=times[-1],
                transitions=len(transitions), transition_p95_ms=pct(transitions, .95),
                transition_max_ms=transitions[-1], saves=sum(float(r["save_ms"]) > 0 for r in frames),
                cells_in=added, cells_out=dropped, max_cached=peak("cache_cells"),
                max_waiting=peak("cell_pending"), terrain_kib=peak("hills_kib"),
                peak_kib=peak("rss_kib"), samples=len(current),
                live_median_kib=statistics.median(current) if current else "")


def main():
    root = Path(tempfile.mkdtemp(dir="build", prefix="endurance."))
    with tempfile.TemporaryDirectory(dir="build") as d:
        subprocess.run(["build/sanitize", d, "endurance"], check=True)
    with tempfile.TemporaryDirectory(dir="build") as d:
        subprocess.run(["build/adventure", d, "endurance", "route"], check=True)
        route = Path(d)/"route"
        with route.open() as raw:
            ticks = sum(1 for _ in raw)
        assert ticks % 2 == 0
        stop = [t for name, t in markers(Path(d)/"points.txt").items() if name.endswith("_end")]
        assert len(stop) == int(os.environ.get('LAPS','12')) and stop[-1] + 1 == ticks // 2
        live = render(root/"frames.csv", route, ticks // 2)
    summaries = []
    with (root/"frames.csv").open() as source:
        frames = []
        for index, row in enumerate(csv.DictReader(source)):
            assert int(row["frame"]) == index
            frames.append(row)
            if index in stop:
                summaries.append(summarize(frames, live, len(summaries)+1))
                frames = []
    assert not frames and len(summaries) == len(stop)
    assert sum(r["cells_in"] - r["cells_out"] for r in summaries) == 36
    assert all(lap["cells_in"] == lap["cells_out"] for lap in summaries[1:])
    with (root/"laps.csv").open("w") as out:
        writer = csv.DictWriter(out, fieldnames=list(summaries[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(summaries)
    print(f"PASS {ticks/3600:.1f} simulation minutes, {ticks//2} frames, {len(live)} RSS samples, {root}")
    print((root/"laps.csv").read_text(), end="")


if __name__ == "__main__":
    main()
