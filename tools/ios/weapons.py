"""Check the final grip, arrow and spell geometry from real pilot commands."""
import csv
from collections import defaultdict
import math

BOW, STAFF, SWORD, MAUL = 22, 33, 11, 44
MOVES = ("clang", "parry", "arrow", "eaststring", "panReturn", "returnShot", "staff", "boltShot")


def point(row, prefix):
    return tuple(float(row[prefix + k]) for k in "xyz")


def projected(frame, value, local=False):
    # Aim and hand passes share the vertical field, but have different
    # origins, rotation and zoom. Report displacement in screen heights.
    if local:
        x, y, z = value
        zoom = 1.
    else:
        u, h, v = (a-b for a, b in zip(value, point(frame, "eye_")))
        yaw, pitch = float(frame["yaw"]), float(frame["pitch"])
        x = u*math.cos(yaw) - v*math.sin(yaw)
        forward = u*math.sin(yaw) + v*math.cos(yaw)
        y = forward*math.sin(pitch) + h*math.cos(pitch)
        z = forward*math.cos(pitch) - h*math.sin(pitch)
        zoom = float(frame["lens_scale"])
    if z <= 0:
        raise ValueError("Release behind the eye.")
    return x*.90665*zoom/z, y*.90665*zoom/z


def bell_motion(frames, eyes, check):
    # Canonical dimensions from humanoid.h and tools/smith.py. The
    # striking plate is tilted on its socket before quantization.
    miss = 0.
    swing = []
    for i, frame in enumerate(frames):
        check(int(frame["maul"])==1 and int(frame["grip_kind"])==MAUL,
              f"Expected the bell maul on frame {i}.")
        hand, rear = point(frame,"hand_"), point(frame,"support_")
        head, sole = point(frame,"point_"), point(frame,"skirt_")
        miss = max(miss,abs(math.dist(hand,rear)-.3125),abs(math.dist(hand,head)-.963),
                   abs(math.dist(rear,head)-1.2755),abs(math.dist(head,sole)-.311),
                   abs(math.dist(hand,sole)-math.hypot(.963,.311)))
        check(all(math.isfinite(x) for v in (hand,rear,head,sole) for x in v) and miss<.0001,
              f"Lost one of the hands or distorted the tool at {i}.")
        if int(frame["form"])==9 and int(frame["attack"]):
            swing.append(frame)
        if not eyes:
            check(float(frame["shoe_height"])>-.015, f"Bell through the court floor at {i}.")
    check(swing and all(int(f["contact"])==34 for f in swing), "Missing Great Toll.")
    by_age={int(age):f for f in swing if (age:=float(f["grip_age"])).is_integer()}
    check(all(t in by_age for t in (16,18,22,24,28,32,34,36,42,56)),
          "Need the lift, release window, contact, rebound and recovery.")
    for age in (16,18,22,24,28,32,34,36,42,56):
        f=by_age[age]
        check(int(f["azure"])==(age>=18) and int(f["note"])==(age>=24),
              f"Wrong release cue at age {age}.")
    impact=by_age[34]
    def y(t):
        return float(by_age[t]["skirt_y"])
    check(y(28)>y(32)>y(34) and y(34)<y(36) and y(42)<y(56),
          "Head does not fall, rebound and rise.")
    print(f"  Bell maul. Worst dimension error {miss*1000:.3f} mm.")
    if not eyes:
        wave=tuple(float(impact["bell_"+k]) for k in "xz")
        center=tuple(float(impact["skirt_"+k]) for k in "xz")
        gap=math.dist(wave,center)
        lift=float(impact["shoe_height"])
        check(abs(lift)<.015 and gap<.022, "Strike missed the ground or the simulation wave.")
        print(f"  Contact at tick {impact['tick']}. Shoe {lift*1000:+.2f} mm, wave gap {gap*1000:.2f} mm.")


def check_wake(shot):
    """Hostile and returned bolts have no staff or arrow shaft behind them."""
    tip = point(shot, "tip_")
    tail = point(shot, "tail_")
    here = point(shot, "")
    travel = math.hypot(here[0]-float(shot["origin_x"]), here[2]-float(shot["origin_z"]))
    length = min(.981, travel)
    expected = here[0]-length*float(shot["dx"]), here[1], here[2]-length*float(shot["dz"])
    if not (math.dist(tip, here) < .0001 and math.dist(tail, expected) < .0001):
        raise ValueError(f"Detached wake at tick {shot['tick']} from owner {shot['owner']}")
    return travel


def weapon_motion(path, frames, hz, move):
    def check(ok, detail):
        if not ok:
            raise ValueError(f"{move} at {hz} Hz. {detail}")

    with (path / "shots.csv").open() as stream:
        rows = list(csv.DictReader(stream))
    shots = defaultdict(dict)
    for row in rows:
        i, slot = int(row["frame"]), int(row["slot"])
        check(0 <= i < len(frames) and frames[i]["tick"] == row["tick"] and
              0 <= slot < 16 and slot not in shots[i], f"Invalid shot index at frame {i}.")
        shots[i][slot] = row
    eyes = int(frames[0]["first_person"])
    if move in ("clang", "panReturn"):
        check("maul" in frames[0] and "shoe_height" in frames[0],
              "Re-record with the two-hand maul trace.")
    contact = []
    releases = []
    reflected = []
    flight = []
    double = []
    tail_error = 0.
    error = 0.
    for i, frame in enumerate(frames):
        check(int(frame["first_person"]) == eyes, "Camera preference changed in the clip.")
        if int(frame["grip_kind"]):
            check(int(frame["grip_visor"]) == eyes, f"Grip in wrong camera space at {i}.")
        frame["weapons"] = (tuple(frame[k] for k in ("first_person", "grip_kind", "grip_guard", "grip_age",
                            "draw", "nocked", "blade", "reflection", "hit_foe", "hit_time")) +
                            point(frame, "hand_") + point(frame, "bow_") + point(frame, "point_") +
                            tuple(tuple(v for k, v in shot.items() if k != "frame")
                                  for shot in shots[i].values()))
        if move in ("clang", "panReturn"):
            frame["weapons"] += (tuple(frame[k] for k in ("maul","azure","note","shoe_height",
                                                          "bell_x","bell_z")) +
                                  point(frame,"support_") + point(frame,"skirt_"))
        if int(frame["nocked"]):
            length = math.dist(point(frame, "hand_"), point(frame, "point_"))
            check(int(frame["grip_kind"]) == BOW and .885 < length < .887,
                  f"Arrow length {length:.4f} at the string on frame {i}.")
        if int(frame["blade"]) and int(frame["struck"]) and int(frame["form"]) == 3:
            contact.append(frame)
        for slot, shot in shots[i].items():
            tip, tail = point(shot, "tip_"), point(shot, "tail_")
            here = point(shot, "")
            sim = point(shot, "sim_")
            if float(frame["phase"]) == 1:
                check(math.dist(sim, here) < .0001 and shot["sim_left"] == shot["left"],
                      f"Whole-tick position diverged on frame {i}.")
            if float(shot["left"]) <= 0:
                check(not int(shot["drawn"]), f"Expired projectile still on screen at {i}.")
                continue
            check(int(shot["drawn"]), f"Missing shot {slot} on frame {i}.")
            travel = math.hypot(here[0] - float(shot["origin_x"]), here[2] - float(shot["origin_z"]))
            turned = int(shot["reflected"])
            if turned or int(shot["owner"]) >= 0:
                check_wake(shot)
            bow = int(shot["weapon"]) == BOW and int(shot["owner"]) < 0
            if bow or turned:
                error = max(error, math.dist(tip, here))
                check(error < .0001, f"Visible tip left its flight path at {i}.")
            if bow:
                flight.append(shot)
                if travel < 1.01 and int(frame["nocked"]):
                    double.append(i)
                delta = tuple(u-v for u, v in zip(tip, tail))
                length = math.hypot(delta[0], delta[2])
                direction = (float(shot["dx"]), float(shot["gradient"]), float(shot["dz"]))
                check(math.dist(delta, tuple(length*x for x in direction)) < .0001,
                      f"Reversed or detached shaft on frame {i}.")
            if turned:
                check(int(shot["owner"]) < 0, "Reflected shot still belongs to the attacker.")
                reflected.append(shot)
                tail_error = max(tail_error, math.dist(tip, tail) - travel)
            if (int(shot["owner"]) < 0 and not turned and
                    (not i or slot not in shots[i-1] or float(shots[i-1][slot]["left"]) <= 0)):
                releases.append((frame, shot))

    lens = "first person" if eyes else "third person"
    if move == "clang":
        print(f"Great Toll at {hz} Hz, {lens}.")
        bell_motion(frames, eyes, check)
        return
    print(f"{move} at {hz} Hz, {lens}. {len(flight)} arrows in flight, "
          f"{len(reflected)} return samples. Worst tip error {1000*error:.3f} mm, "
          f"extra tail {1000*tail_error:.1f} mm, duplicate arrow frames {double}.")
    if move == "parry":
        check(contact and int(contact[0]["grip_kind"]) == SWORD and
              4.5 <= float(contact[0]["grip_age"]) <= (6 if hz == 30 else 5) and
              int(contact[0]["hit_time"]) > 0, "No visible riposte at impact.")
    elif move in ("arrow", "eaststring"):
        check(len(releases) == (1 if move == "eaststring" else 2) and flight,
              "Wrong number of bow releases.")
        check(any(int(f["nocked"]) for f in frames), "Missing nock.")
        for frame, shot in releases:
            check(bool(int(shot["charged"])) == (move == "eaststring"), "Wrong draw strength.")
            check(abs(float(frame["grip_age"]) - int(frame["contact"])) <= (1 if hz == 30 else .5),
                  "Release and contact do not coincide.")
        check(not double, f"A released arrow was still nocked at frames {double}.")
        # A 30 Hz recording can skip the exact release tick.
        if hz >= 60:
            gaps = []
            for f, shot in releases:
                previous = frames[int(f["frame"])-1]
                check(int(previous["nocked"]), "Arrow missing on the last draw frame.")
                before = projected(previous, point(previous, "point_"), eyes)
                after = projected(f, point(shot, "tip_"))
                gaps.append(math.dist(before, after))
            print(f"  Largest release gap {max(gaps):.2%} of display height")
            check(max(gaps) < .08, "Arrow jumps away from the bow on release.")
    elif move in ("returnShot", "panReturn"):
        pan = move == "panReturn"
        check(reflected and all(int(s["damage"]) == (24 if pan else 26) for s in reflected)
              and any(int(f["reflection"]) for f in frames), "Missing return or impact.")
        check(any(int(s["owner"]) >= 0 for s in rows), "Incoming shot missing.")
        check(any(int(f["grip_kind"]) == MAUL and int(f["maul"]) == 2 and
                  int(f["form"]) == 8 and int(f["attack"])
                  for f in frames) if pan else any(int(f["grip_guard"]) for f in frames),
              "No pan swing or guard during the deflection.")
        check(tail_error < .0001, "The return streak extends behind the reflection point.")
    elif move == "staff":
        check(not releases and any(int(f["grip_kind"]) == STAFF and
              12.5 <= float(f["grip_age"]) <= 14 and int(f["hit_time"]) > 0 for f in frames),
              "The close cast should hit the captain within its launch sweep.")
    elif move == "boltShot":
        check(all(int(f["page"]) == 2 for f in frames) and not int(frames[0]["attack"]),
              "Missing the last neutral play tick before the staff rises.")
        check(any(int(s["weapon"]) == STAFF for _, s in releases), "Missing cast.")
