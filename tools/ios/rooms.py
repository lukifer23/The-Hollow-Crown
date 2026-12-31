#!/usr/bin/env python3
"""Check first playable indoor frames from replay.sh --interiors."""
from argparse import ArgumentParser
from collections import Counter
from pathlib import Path
from statistics import median
from math import ceil
from PIL import Image, ImageChops, ImageStat
from audit import frames


def measure(directory):
    rows = {}
    for path in sorted(directory.glob("*/frames.tsv")):
        for f in frames(path):
            area = f["area"]
            if f["label"] != f"room{area:03d}":
                continue
            if f["page"] != "PLAY" or area in rows:
                raise ValueError(f"invalid visit {f['route']} {f['tick']}")
            # Keep the HUD and notifications out of the visibility check.
            # A few bright pixels in the center of a black frame are still a cut.
            with Image.open(path.with_name(f["label"] + ".png")) as shot:
                w, h = shot.size
                crop = shot.crop((w//12, h*3//10, w*11//12, h*4//5))
                small = crop.convert("L").resize((128, 56), Image.Resampling.BOX)
                hist = small.histogram()
                # A grassy floor can dominate the histogram, particularly on Low.
                # Check contrast across the field rather than at just one point.
                tiles = [small.crop((x,y,x+16,y+14)).getextrema()
                         for y in range(0,56,14) for x in range(0,128,16)]
                f["detail"] = sum(hi-lo>20 for lo,hi in tiles)
            count = sum(hist)
            f["flat"] = sum(sorted(hist)[-3:])/count
            f["luma"] = sum(i*n for i,n in enumerate(hist))/count
            rows[area] = f
    if not rows:
        raise ValueError(f"No rooms in {directory}")
    return rows


def sunlight(directory, rows):
    # The six rooms share no screenshot fixture. Compare the actual
    # renderer at different times in the same pose. The upper part of
    # the West Window includes the changing painted sky, so only count
    # sunlight reaching the writing desk and floor below that skyline.
    for area in (34, 115, 122, 124, 128, 130):
        room = rows[area]
        views = {}
        for hour in (9, 12, 16, 23):
            path = directory / room["route"] / f"glass{area:03d}-{hour:02d}.png"
            with Image.open(path) as image:
                views[hour] = image.convert("L")
        w, h = views[12].size
        y = h * (4 if area == 124 else 2) // 10
        region = (0, y, w, h)
        sweep = ImageChops.difference(views[9], views[16]).crop(region)
        count = sum(sweep.histogram()[12:])
        day, night = (ImageStat.Stat(views[t].crop(region)).mean[0] for t in (12, 23))
        print(f"Room {area} moved light on {count} pixels. Noon {day:.1f}, night {night:.1f}.")
        if count < (h-y)*w*.001:
            raise ValueError(f"Sunlight does not travel across room {area}")
        if night < 25 or night >= day-4:
            raise ValueError(f"Check daytime and night visibility in room {area}")


def performance(rows):
    samples = [q for row in rows.values() for q in row["samples"] if q[2]>0]
    if not samples:
        return
    cpu, _, gpu, memory = zip(*samples)
    p95 = sorted(gpu)[ceil(.95*len(gpu))-1]
    print(f"{len(samples)} warm frames. CPU submission median {median(cpu):.3f} ms, "
          f"GPU median {median(gpu):.3f}, p95 {p95:.3f} ms, Metal peak {max(memory)/1024:.1f} MiB.")


def check(rows, quality, all_rooms, fields=False):
    if all_rooms and len(rows)!=122:
        raise ValueError(f"Expected 122 unique rooms, found {len(rows)}")
    issues = []
    for area, f in sorted(rows.items()):
        m = f["metrics"]
        why = []
        if fields or "floorBytes" in f:
            size = f.get("floorBytes",0)
            if not 0 < size <= 65536 or size%256:
                why.append(f"invalid visibility field, {size} bytes")
            if quality is not None and f.get("floorActive") != (size if quality else 0):
                why.append(f"unexpected visibility sampling at quality {quality}")
        if f["detail"]<16 or f["flat"]>.84 or f["luma"]<8 or f["luma"]>241:
            why.append(f"{f['detail']}/32 tiles, flat {f['flat']:.2f}, luma {f['luma']:.1f}")
        if quality is not None:
            expected = (0,0,1024,1536)[quality]
            if area in (2,3):
                # The cottage and inn use the sun at the actual door.
                if not m[7]:
                    expected = 0
            elif not f.get("textures") or not f.get("roof"):
                why.append("no room surface data")
            if m[7]!=expected or bool(m[8])!=bool(expected) or bool(m[9])!=bool(expected):
                why.append(f"shadow metrics {m[7:10]}, expected {expected}")
            if m[10]>2*quality or (all_rooms and quality and not m[10]):
                why.append(f"{m[10]} lights")
        if why:
            issues.append(f"{area} {f['route']} {f['tick']} " + ", ".join(why))
    print(f"{len(rows)} visits. Shadow sizes {dict(Counter(f['metrics'][7] for f in rows.values()))}. "
          f"Local lights {dict(Counter(f['metrics'][10] for f in rows.values()))}.")
    print(f"Rooms with registered arches {sum(bool(f.get('windows')) for f in rows.values())}, "
          f"with light sources {sum(bool(f.get('lamps')) for f in rows.values())}.")
    fields = [f["floorBytes"] for f in rows.values() if "floorBytes" in f]
    if fields:
        active = sum(bool(f.get("floorActive")) for f in rows.values())
        print(f"Visibility fields {len(fields)}, {active} active. "
              f"Range {min(fields)} to {max(fields)} bytes, median {median(fields):.0f}.")
    performance(rows)
    if issues:
        raise SystemExit("Interior checks failed\n" + "\n".join(issues))


if __name__ == "__main__":
    p=ArgumentParser(description=__doc__)
    p.add_argument("dir",type=Path)
    p.add_argument("--all",action="store_true")
    p.add_argument("--quality",type=int,choices=range(4))
    p.add_argument("--reference",type=Path)
    p.add_argument("--fields",action="store_true",help="Require a validated geometry visibility field for every interior.")
    p.add_argument("--sunlight",action="store_true",help="Compare REVIEW_SUNLIGHT captures at High or Ultra.")
    args=p.parse_args()
    data=measure(args.dir)
    check(data,args.quality,args.all,args.fields)
    if args.sunlight:
        sunlight(args.dir, data)
    if args.reference:
        before=measure(args.reference)
        if data.keys()!=before.keys() or any((v["route"],v["tick"],v["metrics"][:2])!=
                 (before[k]["route"],before[k]["tick"],before[k]["metrics"][:2]) for k,v in data.items()):
            raise ValueError("Routes, times or scene sizes differ")
        delta=[r["luma"]-before[a]["luma"] for a,r in data.items()]
        print(f"Median luma difference {median(delta):+.1f} / 255. Reference timings follow.")
        performance(before)
