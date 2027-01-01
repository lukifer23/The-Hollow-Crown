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
            f["drawable"] = (w,h)
            f["flat"] = sum(sorted(hist)[-3:])/count
            f["luma"] = sum(i*n for i,n in enumerate(hist))/count
            rows[area] = f
    if not rows:
        raise ValueError(f"No rooms in {directory}")
    return rows


def compare_pixels(directory, reference, rows, mode):
    """Compare matched arrival images, including the unlit interface."""
    changed = significant = protected = peak = 0
    altered = 0
    problems = []
    for area, row in rows.items():
        file = Path(row["route"]) / (row["label"] + ".png")
        with Image.open(directory/file) as after, Image.open(reference/file) as before:
            if after.size != before.size:
                raise ValueError(f"Capture dimensions changed in {file}")
            w, h = after.size
            current, old = after.convert("RGB"), before.convert("RGB")
            diff = ImageChops.difference(current, old)
            if mode == "lamps" and ImageChops.subtract(current, old).getbbox():
                problems.append(f"{file} gained brightness in a lamp obstruction test")
        red, green, blue = diff.split()
        strongest = ImageChops.lighter(red, ImageChops.lighter(green, blue))
        hist = strongest.histogram()
        count = w*h - hist[0]
        high = sum(hist[6:])
        border = strongest.crop((0, 0, w, h//5))
        spill = sum(border.histogram()[2:])
        changed += count
        significant += high
        protected += spill
        altered += count > 0
        peak = max(peak, strongest.getextrema()[1])
        if mode == "exact" and count:
            problems.append(f"{file} changed {count} pixels")
        if mode == "lamps" and area in (3, 19) and high==0:
            problems.append(f"{file} lost the shadows behind the furniture")
        if mode == "dust":
            if not row["windows"] and count:
                problems.append(f"{file} changed {count} pixels without a window projection")
            for hour, particles in row.get("windowDust", {}).items():
                shot = file.with_name(f"glass{area:03d}-{hour:02d}.png")
                with Image.open(directory/shot) as a, Image.open(reference/shot) as b:
                    change = ImageChops.difference(a.convert("RGB"), b.convert("RGB"))
                if bool(change.getbbox()) != (hour != 23):
                    problems.append(f"{shot} unexpected change with {particles} particles")
        if mode == "floor":
            # First arrivals face horizontally. This protects the health
            # bars and objective from an accidental full-frame change.
            if spill:
                problems.append(f"{file} changed {spill} pixels in the upper fifth")
            # Cottage boards, ceremonial marble and the Tide Caves have
            # an unobstructed patch of floor at these entry points.
            if area in (3, 19, 34, 48) and count < w*h*.001:
                problems.append(f"{file} lost the floor reflection")
    print(f"{altered}/{len(rows)} arrivals changed. {changed} pixels, {significant} by at least "
          f"6 levels. Upper fifth {protected} by at least 2. Peak channel delta {peak}.")
    if problems:
        raise ValueError("\n".join(problems))


CASEMENTS = (144, 145, 146, 147, 148, 149, 150, 152, 153, 154, 155, 156)


def sunlight(directory, rows, check_dust=False, areas=(34, 115, 122, 124, 128, 130)):
    # These rooms share no screenshot fixture. Compare the actual
    # renderer at different times in the same pose. The upper part of
    # the West Window includes the changing painted sky, so only count
    # sunlight reaching the writing desk and floor below that skyline.
    for area in areas:
        room = rows[area]
        if area in CASEMENTS:
            expected = 3 if area == 153 else 4
            if room.get("windows") != expected:
                raise ValueError(f"Expected {expected} projected windows in room {area}")
        if check_dust:
            counts = room.get("windowDust", {})
            if set(counts) != {9,12,16,23} or counts[23] or min(counts[h] for h in (9,12,16)) <= 0:
                raise ValueError(f"Check sunlit dust in room {area}, saw {counts}")
            print(f"Room {area} window particles by hour {counts}.")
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


def returns(directory, rows):
    # The Low and Balanced paths have no moving shadow. Require a real
    # time response in the room, away from the status band and prompts.
    for area in range(58,64):
        room = rows.get(area, {})
        if room.get("route")!="opendoors" or room.get("windows")!=1 or room.get("lamps",0)<2:
            raise ValueError(f"Missing household window or return light in room {area}")
        levels = {}
        for hour in (9,12,16,23):
            path = directory / room["route"] / f"door{area:03d}-{hour:02d}.png"
            with Image.open(path) as shot:
                w, h = shot.size
                if (w,h)!=room["drawable"]:
                    raise ValueError(f"Return size differs from entry in room {area}")
                middle = shot.crop((w//12,h//5,11*w//12,4*h//5)).convert("L")
                levels[hour] = ImageStat.Stat(middle).mean[0]
        print(f"Return {area} noon {levels[12]:.1f}, night {levels[23]:.1f}.")
        if levels[23]<25 or min(levels[h] for h in (9,12,16))<=levels[23]+4:
            raise ValueError(f"Check return daylight in room {area}")


def performance(rows):
    samples = [q for row in rows.values() for q in row["samples"] if q[2]>0]
    if not samples:
        return
    cpu, _, gpu, memory = zip(*samples)
    p95 = sorted(gpu)[ceil(.95*len(gpu))-1]
    print(f"{len(samples)} warm frames. CPU submission median {median(cpu):.3f} ms, "
          f"GPU median {median(gpu):.3f}, p95 {p95:.3f} ms, Metal peak {max(memory)/1024:.1f} MiB.")


def check(rows, quality, all_rooms, fields=False, lamps=False):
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
        if lamps or "wallBytes" in f:
            size = f.get("wallBytes",0)
            if not 0 < size <= 96*96 or size%256:
                why.append(f"invalid lamp volume, {size} bytes")
            if quality is not None and f.get("wallActive") != (size if quality>=2 else 0):
                why.append(f"unexpected lamp sampling at quality {quality}")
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
    volumes = [f["wallBytes"] for f in rows.values() if "wallBytes" in f]
    if volumes:
        active = sum(bool(f.get("wallActive")) for f in rows.values())
        print(f"Lamp volumes {len(volumes)}, {active} active. "
              f"Range {min(volumes)} to {max(volumes)} bytes, median {median(volumes):.0f}.")
    performance(rows)
    if issues:
        raise SystemExit("Interior checks failed\n" + "\n".join(issues))


if __name__ == "__main__":
    p=ArgumentParser(description=__doc__)
    p.add_argument("dir",type=Path)
    p.add_argument("--all",action="store_true")
    p.add_argument("--quality",type=int,choices=range(4))
    p.add_argument("--reference",type=Path)
    p.add_argument("--pixels",choices=("floor","dust","lamps","exact"),help="Isolate floor, window dust or lamp changes, or compare exact RGB.")
    p.add_argument("--fields",action="store_true",help="Require a validated geometry visibility field for every interior.")
    p.add_argument("--lamps",action="store_true",help="Require all eight lamp blocker layers for every interior.")
    p.add_argument("--sunlight",action="store_true",help="Compare REVIEW_SUNLIGHT captures at High or Ultra.")
    p.add_argument("--dust",action="store_true",help="Require daylight particles and a dark night in the six window checks.")
    p.add_argument("--returns",action="store_true",help="Check all six shop returns with REVIEW_HOUSES and REVIEW_SUNLIGHT.")
    p.add_argument("--casements",action="store_true",help="Check twelve additional rooms with REVIEW_CASEMENTS and REVIEW_SUNLIGHT enabled on High or Ultra.")
    args=p.parse_args()
    if args.pixels and not args.reference:
        p.error("--pixels needs a --reference directory")
    data=measure(args.dir)
    check(data,args.quality,args.all,args.fields,args.lamps or args.pixels=="lamps")
    if args.sunlight or args.dust or args.pixels=="dust":
        sunlight(args.dir, data, args.dust or args.pixels=="dust")
    if args.returns:
        returns(args.dir, data)
    if args.casements:
        sunlight(args.dir, data, True, CASEMENTS)
    if args.reference:
        before=measure(args.reference)
        if data.keys()!=before.keys() or any((v["route"],v["tick"],v["metrics"][:2])!=
                 (before[k]["route"],before[k]["tick"],before[k]["metrics"][:2]) for k,v in data.items()):
            raise ValueError("Routes, times or scene sizes differ")
        if args.pixels=="lamps" and any(r.get("floorBytes")!=before[a].get("floorBytes")
                                         for a,r in data.items()):
            raise ValueError("The lamp change altered the floor field dimensions")
        delta=[r["luma"]-before[a]["luma"] for a,r in data.items()]
        print(f"Median luma difference {median(delta):+.1f} / 255. Reference timings follow.")
        performance(before)
        if args.pixels:
            compare_pixels(args.dir,args.reference,data,args.pixels)
