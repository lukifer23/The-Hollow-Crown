"""The Big Dim hides twice. Check its actual draws and the selected health bar."""
import math
from pathlib import Path
import sys

from motion import compare
from unlit_motion import read


def review(path, hz, restart=False):
    frames = list(read(path / "frames.csv"))
    poses = [{} for _ in frames]
    masked = [0, 0]
    seen = [0, 0]
    restored = [0, 0]
    shown = 0
    dropped = set()
    for row in read(path / "unlit.csv"):
        n = int(row["frame"])
        actor, t = int(row["id"]), int(row["tick"])
        if (not 0 <= n < len(frames) or t != frames[n]["tick"] or
                actor not in (78,79,80) or actor in poses[n]):
            raise ValueError(f"Unexpected draw at {n} in {path}")
        if row["dropped"]:
            dropped.add(t)
        if row["health"] and row["focus"] != actor:
            raise ValueError(f"Displayed health for a different opponent at {t}")
        if row["announced"] != row["health"]:
            raise ValueError(f"Spoken health disagrees at {t}")
        poses[n][actor] = {k: v for k, v in row.items() if k not in ("frame", "dropped")}
        # During the second pause, switching to the nearest copy used to
        # show its one HP as a full bar. Preserve the Sunfall hit as well.
        if 87811 <= t < 87858 and row["health"]:
            if (actor != row["focus"] or actor != 80 or row["health"] != 25 or
                    row["live"] != 98 or row["impact"] != (33 if t < 87844 else 0)):
                raise ValueError(f"Wrong health, target or hit text at {row}")
            shown += 1
        if not row["faces"]:
            continue
        if row["split"] != (t >= 87684)+(t >= 87811):
            raise ValueError(f"Unexpected split at {t}")
        if row["wind"] and row["pose"] != row["state"]:
            raise ValueError(f"Lost attack at {t}")
        old = False
        for i, start in enumerate((87684, 87811)):
            if start <= t < start+96 and row["hp"] > 0:
                if not row["gather"] or row["pose"] != 2:
                    raise ValueError(f"Different posture in the pause at {row}")
                if row["back"] == 0:
                    yaw = math.atan2(row["x"]-row["at_x"],row["z"]-row["at_z"])
                    if abs(math.remainder(yaw-row["heading"], math.tau)) > .0001:
                        raise ValueError(f"Stale facing at {row}")
                if actor != 78:
                    seen[i] += 1
            if actor == 78 and start <= t < start+7:
                if row["lit"] or row["flash"] != 7-t+start or row["shown"]:
                    raise ValueError(f"Exposed the real one at {row}")
                masked[i] += 1
                old = True
            if actor == 78 and start+7 <= t < start+96 and row["shown"]:
                restored[i] += 1
        if not old and row["shown"] != row["flash"]:
            raise ValueError(f"Lost a fresh hit at {row}")
    wanted = {87687, 87762, 87814, 87903} if restart else set()
    if dropped != wanted:
        raise ValueError(f"Missing or unexpected pose resets at {dropped}")

    def samples(start, count):
        return sum(start <= f["tick"] < start + count for f in frames)

    expected = samples(87811, 47)
    if (shown != expected or shown < 23 or not all(seen) or
            masked != [samples(t, 7) for t in (87684, 87811)] or
            restored != [samples(t, 8) for t in (87758, 87899)]):
        raise ValueError(f"Missing evidence at {hz} Hz. {shown}/{expected} bars, "
                         f"copies {seen}, old hits {masked}, fresh hits {restored}")
    print(f"{hz} Hz. Verified {shown} bars. Copies {seen}, old hits {masked}, fresh hits {restored}.")
    return poses


def check(slow, normal, fast, restart):
    if not compare(normal, fast, hz30=slow):
        raise ValueError("The two splits changed with display cadence")
    a, b, c = [review(d, hz) for d, hz in zip((slow, normal, fast), (30, 60, 120))]
    if a != b[::2] or b != c[1::2]:
        raise ValueError("Different poses on matching frames")
    if review(restart, 60, True) != b:
        raise ValueError("A reset changed a pose, a flash or the health label")
    for name in ("raw.txt", "actors.csv", "shots.csv"):
        if (normal / name).read_bytes() != (restart / name).read_bytes():
            raise ValueError(f"A reset changed {name}")
    print(f"PASS both splits at three rates, {len(a)+len(b)} matching frames and four pose resets.")


if __name__ == "__main__":
    check(*(Path(arg) for arg in sys.argv[1:]))
