"""Cut a silent, side-by-side review from matching 60 Hz Metal recordings."""
import argparse
import csv
import json
import subprocess
from fractions import Fraction
from pathlib import Path


def probe(path):
    stream, = json.loads(subprocess.check_output([
        "ffprobe", "-loglevel", "error", "-show_entries",
        "stream=width,height,avg_frame_rate,nb_frames", "-select_streams", "v:0",
        "-of", "json", str(path)]))["streams"]
    return (stream["width"], stream["height"], Fraction(stream["avg_frame_rate"]),
            int(stream["nb_frames"]))


def take(folder, start, stop):
    path = Path(folder)
    with (path/"frames.csv").open() as source:
        rows = list(csv.DictReader(source))
    movie = path/"metal.mp4"
    width, height, rate, count = probe(movie)
    if rate != 60 or count != len(rows) or not rows:
        raise ValueError(f"Expected one 60 Hz video frame per sample in {path}")
    first = start-int(rows[0]["tick"])
    if first < 0 or stop < start or first+stop-start >= count:
        raise ValueError(f"Missing ticks {start} to {stop} in {path}")
    samples = rows[first:first+stop-start+1]
    for i, sample in enumerate(samples):
        if (int(sample["tick"]) != start+i or int(sample["frame"]) != first+i or
                float(sample["phase"]) != 1):
            raise ValueError(f"Skipped or interpolated frame at {start+i} in {path}")
    return movie, (width,height), first, samples


def pair(shots, output, width):
    # A change to the rig may affect the body, hands, hair, mesh or shadows.
    # Keep the same player, equipment, actions, camera and world samples.
    keys = ("tick phase page area pose x z eye_x eye_y eye_z yaw pitch lens_scale "
            "first_person tool form attack strike guard dodge mount precipitation").split()
    args = ["ffmpeg", "-nostdin", "-v", "error", "-n", "-filter_complex_threads", "2"]
    size = None
    filters = []
    total = 0
    for j, (old, new, start, stop) in enumerate(shots):
        start, stop = int(start), int(stop)
        pieces = [take(folder,start,stop) for folder in (old,new)]
        for a,b in zip(pieces[0][3],pieces[1][3]):
            difference = [k for k in keys if a[k] != b[k]]
            if difference:
                raise ValueError(f"Unmatched tick {a['tick']} in shot {j+1}, {difference}")
        count = stop-start+1
        for k, (movie, dimensions, first, _) in enumerate(pieces):
            if size is not None and size != dimensions:
                raise ValueError(f"Mixed frame sizes in shot {j+1}")
            size = dimensions
            args += ["-threads", "2", "-i", str(movie)]
            i = j*2+k
            filters.append(f"[{i}:v]trim=start_frame={first}:end_frame={first+count},"
                           f"setpts=PTS-STARTPTS[t{i}]")
        filters.append(f"[t{j*2}][t{j*2+1}]hstack=inputs=2[p{j}]")
        print(f"Shot {j+1}, ticks {start}–{stop}, {count} matched pairs")
        total += count
    if width is None:
        width = size[0]
    if width <= 0 or width > size[0] or width % 2:
        raise ValueError("Choose an even per-panel width at or below the capture resolution")
    filters.append("".join(f"[p{j}]" for j in range(len(shots))) +
                   f"concat=n={len(shots)}:v=1:a=0,settb=1/30,setpts=N,"
                   f"scale={2*width}:-2:flags=lanczos[out]")
    subprocess.run(args + ["-filter_complex", ";".join(filters), "-map", "[out]", "-an",
                    "-c:v", "libx264", "-crf", "20", "-preset", "medium", "-threads", "4",
                    "-pix_fmt", "yuv420p", "-r", "30", "-movflags", "+faststart", str(output)], check=True)
    w, _, fps, frames = probe(output)
    if (w, fps, frames) != (width*2, 30, total):
        raise ValueError(f"Wrong review dimensions, rate or duration in {output}")
    print(f"PASS {total} pairs at half speed in {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--width", type=int, help="pixels on each side")
    parser.add_argument("--shot", nargs=4, action="append", required=True,
                        metavar=("BEFORE", "AFTER", "FIRST_TICK", "LAST_TICK"))
    options = parser.parse_args()
    pair(options.shot, options.output, options.width)
