#!/usr/bin/env python3
"""Compare raw Metal frames at common ticks of a 60 and 120 Hz replay."""
import argparse
import csv
import math
from pathlib import Path


def read(path, samples, continuous):
    with (path/"frames.csv").open() as fp:
        frames = list(csv.DictReader(fp))
    records = (path/"raw.txt").read_text().splitlines()
    size = next(line for line in records if line.startswith("#dimensions"))
    hashes = [line.rsplit(",",1)[-1].strip() for line in records if line and line[0]!="#"]
    if not frames or len(frames)%samples or len(hashes)!=len(frames):
        raise ValueError(f"Missing frames in {path}.")
    start = int(frames[0]["tick"])
    duplicates = 0
    furthest = 0
    for i,(frame,digest) in enumerate(zip(frames,hashes)):
        if (int(frame["frame"])!=i or int(frame["tick"])!=start+i//samples or
                float(frame["phase"])!=(1+i%samples)/samples):
            raise ValueError(f"Unexpected sample {i} in {path}.")
        frame["raw"] = digest
        if i%samples==samples-1:
            frame["uploads"] = sum(int(f["cell_loads"]) for f in frames[i-samples+1:i+1])
            if frame["uploads"]>1:
                raise ValueError(f"Multiple terrain uploads on tick {frame['tick']} in {path}.")
        if i:
            if frame["changed_pixels"]=="0":
                duplicates += 1
            step = math.sqrt(sum((float(frame[k])-float(frames[i-1][k]))**2
                                 for k in ("eye_x","eye_y","eye_z")))
            if not math.isfinite(step):
                raise ValueError(f"Invalid camera coordinates at frame {i}.")
            furthest = max(furthest,step)
    print(f"{len(frames)} frames, {duplicates} adjacent RGB repeats at {60*samples} Hz, "
          f"maximum camera step {furthest:.4f} m")
    if continuous and (duplicates or furthest*samples>.32):
        raise ValueError(f"Repeated frame or camera jump at {60*samples} Hz.")
    return size,frames[samples-1::samples]


def compare(slow,fast,continuous=False,footsteps=False,crossing=False):
    size,a = read(slow,1,continuous)
    other,b = read(fast,2,continuous)
    if size!=other or len(a)!=len(b) or a[0]["tick"]!=b[0]["tick"]:
        raise ValueError("Different dimensions or simulation ticks.")
    checks = ("page","area","pose","x","z","eye_x","eye_y","eye_z","yaw","pitch",
              "triangles","plants","shadow_triangles","uploads","raw")
    for key in ("impressions","scuffs"):
        if key in a[0] or key in b[0] or footsteps:
            if key not in a[0] or key not in b[0]:
                raise ValueError(f"No {key} counts. Regenerate both recordings.")
            checks += (key,)
        if footsteps and sum(int(row[key])>0 for row in a)<10:
            raise ValueError(f"Too few frames with {key} to check walking effects.")
    for key in ("crossing_triangles","crossing_faces"):
        if key in a[0] or key in b[0] or crossing:
            if key not in a[0] or key not in b[0]:
                raise ValueError(f"No {key} counts. Regenerate both recordings.")
            checks += (key,)
        if crossing and sum(int(row[key])>0 for row in a)<10:
            raise ValueError(f"Too few frames with {key} to check the foreground mask.")
    if "crossing_faces" in checks and any(
            int(row["crossing_faces"]) and not int(row["crossing_triangles"]) for row in a+b):
        raise ValueError("A face uses an ordered mask without a matching body.")
    differences = 0
    for left,right in zip(a,b):
        fields = [f for f in checks if left[f]!=right[f]]
        if fields:
            differences += 1
            if differences<=5:
                print(f"Tick {left['tick']} differs in {', '.join(fields)}")
    print(f"{len(a)-differences} of {len(a)} common ticks match in state, camera and raw BGRA")
    return not differences


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("hz60",type=Path)
    parser.add_argument("hz120",type=Path)
    parser.add_argument("--footsteps",action="store_true",
                        help="Require active foot particles and projected ground marks at both rates.")
    parser.add_argument("--crossing",action="store_true",
                        help="Require both faces and geometry to cross the camera sightline.")
    parser.add_argument("--continuous",action="store_true",
                        help="Reject repeats or camera steps above 0.32 metres per tick on continuous moves.")
    args = parser.parse_args()
    try:
        raise SystemExit(0 if compare(args.hz60,args.hz120,args.continuous,args.footsteps,args.crossing) else 1)
    except (ValueError, OSError, StopIteration) as error:
        parser.error(str(error) or "Missing dimensions in raw.txt.")
