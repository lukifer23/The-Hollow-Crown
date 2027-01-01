"""Check patrol motion on actual Metal frames of an earned encounter."""
import csv
import math
import sys
from pathlib import Path

from motion import compare
from weapons import projected
from wolf_motion import angle, point


def read(path):
    def rows(name):
        with (path / (name+".csv")).open() as stream:
            return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    frames, poses = rows("frames"), rows("signal")
    for n, p in enumerate(poses):
        if not all(map(math.isfinite, p.values())) or n != p["frame"] or frames[n]["tick"] != p["tick"]:
            raise ValueError(f"Missing, invalid or out of sequence pose {n} in {path}")
    return frames, poses


def rim(frame):
    center, x, y = [point(frame, part) for part in ("disk", "rimX", "rimY")]
    for i in range(10):
        a = i*math.tau/10
        at = [v+u*math.cos(a)+w*math.sin(a) for v,u,w in zip(center, x, y)]
        yield projected(frame, at, bool(frame["first_person"]))


def rim_gap(frame, point):
    ring = list(rim(frame))
    x, y = point
    gaps = []
    for (ax, ay), (bx, by) in zip(ring, ring[1:]+ring[:1]):
        dx, dy = bx-ax, by-ay
        t = min(1., max(0., ((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy)))
        gaps.append(math.hypot(x-ax-t*dx, y-ay-t*dy))
    return min(gaps)


def visor_guard(frames, strike, player):
    # Projection is measured in display heights. Neither the HUD marker
    # nor the outer tips of the temporary perfect-guard rays count.
    gap = rim_gap(player, projected(player, point(strike, "spark")))
    if gap > .012 or max(x for x, y in rim(player)) > .06:
        raise ValueError("Guard rim missed contact or covered the center too soon")
    for frame in frames:
        age = frame["tick"]-1052
        if frame["phase"] != 1 or age < 0 or age > 5:
            continue
        u = age/5
        expected = 1-u*u*(3-2*u)
        if abs(frame["disk_brace"]-expected) > .0001 or bool(frame["grip_guard"]) != (age < 5):
            raise ValueError(f"Shield popped during the counter at tick {int(frame['tick'])}")
    print(f"Shield rim to stopped spark at release, {gap:.2%} of screen height")


def mill(frames, poses, hz):
    live = [r for r in poses if not r["fading"]]
    if (len(frames) != hz * 276 // 60 or len(poses) != (hz * 249+59)//60 or
            len(live) != (hz * 215+59)//60 or min(r["faces"] for r in poses) < 3544 or
            any(r["id"] != 2 for r in poses)):
        raise ValueError("Missing Millstone imp, stride, parry or dissolve")
    if (any(r["coverage"] != 16 for r in live) or poses[-1]["coverage"] != 1 or
            any(a["coverage"] < b["coverage"] for a, b in zip(poses, poses[1:]))):
        raise ValueError("Incomplete or reversed defeat")
    if any(min(r["step0"], r["step1"]) or min(r["contact0"], r["contact1"]) < -.001 for r in live):
        raise ValueError("No supporting foot or a sole below the ground")
    peaks = {}
    for part, limit in (("root", .11), ("knee", .17), ("fist", .19), ("elbow", .19), ("shoot", .22)):
        peak = max(math.dist(point(a, part+i), point(b, part+i))
                   for i in ([""] if part == "root" else "01") for a, b in zip(live, live[1:]))*hz/60
        if peak > limit:
            raise ValueError(f"{part} jumped {peak:.3f} metres per tick")
        peaks[part] = peak
    plants = landings = 0
    for i in "01":
        step = "step"+i
        for a, b in zip(live, live[1:]):
            if not b[step] and not a[step]:
                plants += 1
                if any(point(a, k+i) != point(b, k+i) for k in ("toe", "heel")):
                    raise ValueError(f"Boot {i} slid at {b['tick']}")
            landings += bool(a[step]) and not b[step]
        if (max(r[step] for r in live) < .09 or
                max(abs(r["contact"+i]) for r in live if not r[step]) > .001):
            raise ValueError(f"Incomplete ground contact on side {i}")
        for root, bend, end, upper, lower in (("hip", "knee", "ankle", .346, .341),
                                              ("shoulder", "elbow", "fist", .498, .507)):
            angles = []
            for r in live:
                a, b, c = (point(r, k+i) for k in (root, bend, end))
                if abs(math.dist(a, b)-upper) > .0001 or abs(math.dist(b, c)-lower) > .0001:
                    raise ValueError(f"Stretched {bend}{i} at tick {r['tick']}")
                angles.append(angle(a, b, c))
            if (min(angles) < 40 or max(angles) > 160 or max(angles)-min(angles) < 45 or
                    max(abs(a-b) for a, b in zip(angles, angles[1:]))*hz/60 > 29):
                raise ValueError(f"Rigid, overextended or snapping {bend}{i}")
    if landings != 16 or plants < hz*3:
        raise ValueError(f"Lost a step or too little stance time, {landings}, {plants}")

    # The guard marker is two ticks after the attack actually resolves.
    whole = {r["tick"]: r for r in live if frames[int(r["frame"])]["phase"] == 1}
    strike = whole[1050]
    player = frames[int(strike["frame"])]
    visor = player['first_person']
    guard = player['grip_guard'] if visor else player['guard']
    if (whole[1048]["attacks"] or whole[1048]["wind"] != 2 or whole[1030]["lift"] < .99 or
            strike["attacks"] != 1 or strike["impact"] != 1 or strike["stun"] != 60 or
            guard < .88 or whole[1058]["stagger"] != 1):
        raise ValueError("Strike or guard missed its simulation window")
    # The visor draws its buckler in camera space. Use the world impact
    # and check a real shield hand only where the traveler is rendered.
    hand = point(strike, "spark") if visor else point(player, "left")
    if visor:
        visor_guard(frames, strike, player)
    elif math.dist(hand, point(strike, "spark")) > .22:
        raise ValueError("Stopped blow flashed away from the shield")
    if any(bool(r["spark_y"]) != (1050 <= r["tick"] <= 1070) for r in poses):
        raise ValueError("Stale or missing guard contact")
    for i in "01":
        x, y, z = (h-f for h, f in zip(hand, point(strike, "fist"+i)))
        a = strike["heading"]
        along = x*math.sin(a)+z*math.cos(a)
        across = x*math.cos(a)-z*math.sin(a)
        if not (.1 < along < (.26 if visor else .22) and abs(y) < .21 and abs(across) < .38):
            raise ValueError(f"Fist {i} passed the guard or missed the shield rim")
        if point(whole[1030], "fist"+i)[1]-hand[1] < .57:
            raise ValueError("Missing overhead warning")
    def spread(row):
        return math.dist(point(row, "fist0"), point(row, "fist1"))
    if spread(whole[1056])-spread(strike) < .61:
        raise ValueError("Missing rebound after perfect guard")
    print(f"{hz} Hz, {len(poses)} poses, {landings} landings, {plants} planted intervals, "
          f"peak knee travel {peaks['knee']:.3f} m per tick, guard at {int(strike['tick'])}")


def check(name, slow, normal, fast):
    if not compare(normal, fast, hz30=slow):
        raise ValueError("Metal images or gameplay changed at a matching tick")
    series = []
    for path, hz in zip((slow, normal, fast), (30, 60, 120)):
        frames, poses = read(path)
        {"parry": mill}[name](frames, poses, hz)
        for row in poses:
            del row["frame"]
        series.append(poses)
    a, b, c = series
    if a != b[::2] or b != c[1::2]:
        raise ValueError(f"{name} changed at a shared tick")
    print(f"PASS {name}, {len(a)+len(b)} matching poses")


if __name__ == "__main__":
    check(sys.argv[1], *(Path(arg) for arg in sys.argv[2:]))
