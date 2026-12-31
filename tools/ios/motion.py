#!/usr/bin/env python3
"""Compare raw Metal frames at common ticks of a 60 and 120 Hz replay."""
import argparse
import csv
import math
from pathlib import Path


JOINTS = ("left", "right", "head")
POSITIONS = tuple(f"{name}_{axis}" for name in JOINTS for axis in "xyz")
PERFORMANCE = ("character","tool","form","attack","strike","guard","fold","tension",
               "recover","dodge","facing","aim","contact","stride","air","struck",
               "arrows","charged","through") + POSITIONS


def combat_performance(frames, move):
    """Measure the final, skinned wrists and neck, including every 120 Hz half-step."""
    if any(key not in frames[0] for key in PERFORMANCE):
        raise ValueError("Missing combat trace. Regenerate both recordings.")
    if len(frames)<4 or any(row["character"]!="1" for row in frames):
        raise ValueError(f"Expected the traveller on every frame of {move}.")
    joints = [tuple(tuple(float(row[name+"_"+axis]) for axis in "xyz") for name in JOINTS)
              for row in frames]
    if not all(math.isfinite(c) for pose in joints for xyz in pose for c in xyz):
        raise ValueError(f"Invalid joint coordinates during {move}.")
    step = max(math.dist(a,b) for prev,now in zip(joints,joints[1:]) for a,b in zip(prev,now))
    deviation = max(math.dist(b,[(u+v)*.5 for u,v in zip(a,c)])
                    for i in range(2,len(joints)-1,2) for a,b,c in zip(*joints[i-1:i+2]))
    print(f"{move} at 120 Hz, peak joint step {1000*step:.1f} mm, "
          f"midpoint deviation {1000*deviation:.1f} mm")
    if step>.19 or deviation>.065:
        raise ValueError(f"A wrist or the neck jumps during {move}.")
    ticks = frames[1::2]
    contacts = [r for r in ticks if int(r["attack"]) and float(r["strike"])==int(r["contact"])]
    if not contacts or any(abs(math.remainder(float(r["facing"])-float(r["aim"]),math.tau))>.0001
                           for r in contacts):
        raise ValueError(f"Character and target direction must agree on contact during {move}.")
    if move=="parry":
        if (max(float(r["guard"]) for r in ticks)<.99 or not int(contacts[0]["struck"]) or
                int(contacts[0]["contact"])!=5):
            raise ValueError("Expected a full guard followed by a connecting counter.")
    else:
        launches = [now for prev,now in zip(ticks,ticks[1:]) if int(now["arrows"])>int(prev["arrows"])]
        if len(launches)!=(1 if move=="eaststring" else 2) or launches!=contacts:
            raise ValueError(f"Arrows must leave the string on each release during {move}.")
        if any(bool(int(r["charged"]))!=(move=="eaststring") for r in launches):
            raise ValueError(f"Unexpected bow charge during {move}.")
        if move=="lunge" and max(int(r["dodge"]) for r in ticks)<15:
            raise ValueError("Expected a dodge ahead of the bow draw.")


def read(path, samples, continuous, combat=None):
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
    if combat and samples==2:
        combat_performance(frames,combat)
    return size,frames[samples-1::samples]


def compare(slow,fast,continuous=False,footsteps=False,crossing=False,combat=None):
    size,a = read(slow,1,continuous)
    other,b = read(fast,2,continuous,combat)
    if size!=other or len(a)!=len(b) or a[0]["tick"]!=b[0]["tick"]:
        raise ValueError("Different dimensions or simulation ticks.")
    checks = ("page","area","pose","x","z","eye_x","eye_y","eye_z","yaw","pitch",
              "triangles","plants","shadow_triangles","uploads","raw")
    if combat or "character" in a[0] or "character" in b[0]:
        if any(key not in a[0] or key not in b[0] for key in PERFORMANCE):
            raise ValueError("Incomplete joint trace. Regenerate both recordings.")
        checks += PERFORMANCE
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
    parser.add_argument("--combat",choices=("parry","lunge","arrow","eaststring"),
                        help="Check joint motion and contact against the replayed combat move.")
    parser.add_argument("--continuous",action="store_true",
                        help="Reject repeats or camera steps above 0.32 metres per tick on continuous moves.")
    args = parser.parse_args()
    try:
        raise SystemExit(0 if compare(args.hz60,args.hz120,args.continuous,args.footsteps,args.crossing,args.combat) else 1)
    except (ValueError, OSError, StopIteration) as error:
        parser.error(str(error) or "Missing dimensions in raw.txt.")
