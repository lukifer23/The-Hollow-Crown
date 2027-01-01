#!/usr/bin/env python3
"""Measure touch frames and Metal ink on matched, full-bleed flight replays."""
from pathlib import Path
import argparse
import subprocess

from audit import frames

flights = {
    "kite": ("wings", "profile", "hoop"),
    "crosswinds": ("onTopOfAllTheCloud", "nobodyToldTheGeese", "threadTheNeedle"),
    "nightpost": ("fiveSqualls", "overTheFerry", "underTheWing"),
}


def targets(frame, width, height):
    # Replay uses zero safe insets here. The 640 and 698-unit panels
    # occupy different parts of one surface. Use the same denominator.
    scale = min(width / 640, height / 480)
    boxes = []
    area = 0
    for x, y, w, h, *_ in frame["hits"]:
        if not (0 <= x < x+w <= frame.get("width", 640) and 0 <= y < y+h <= 480):
            raise ValueError(f"Offscreen flight target at {frame['label']}")
        for u, v, a, b in boxes:
            if x < u+a and u < x+w and y < v+b and v < y+h:
                raise ValueError(f"Overlapping flight targets at {frame['label']}")
        boxes.append((x, y, w, h))
        area += w*h
    return 100 * area * scale**2 / (width*height)


def ink(layer, clean, width, height):
    # Count a changed pixel once, however many layers or channels tinted
    # it. The centre two fifths in both axes includes the rider and saddle.
    mask = subprocess.check_output([
        "magick", layer, clean, "-compose", "difference", "-composite",
        "-separate", "-evaluate-sequence", "max", "-threshold", "0",
        "-depth", "8", "gray:-",
    ])
    if len(mask) != width * height:
        raise ValueError(f"Unexpected pixel count in {layer}")
    left, top = width*3//10, height*3//10
    centre = sum(mask.count(255, y*width+left, (y+1)*width-left) for y in range(top, height-top))
    return 100 * mask.count(255) / len(mask), centre


def report(before, after, clean):
    print("scene tick | targets % | changed pixels % | centre pixels  (before -> after)")
    for route, marks in flights.items():
        paths = [d / route for d in (before, after, clean)]
        records = [{f["label"]:f for f in frames(p/"frames.tsv") if f["label"] in marks}
                   for p in paths]
        for mark in marks:
            rows = [record[mark] for record in records]
            if len({(f["tick"], f["area"], f["page"], f["focus"], f["metrics"][:2])
                    for f in rows}) != 1:
                raise ValueError(f"Unmatched tick, scene or surface at {mark}")
            width, height = rows[0]["metrics"][:2]
            files = [p / f"{mark}.png" for p in paths]
            dims = subprocess.check_output(["magick", "identify", "-format", "%wx%h ", *files],
                                           text=True).split()
            if dims != [f"{width}x{height}"]*3:
                raise ValueError(f"Unmatched images at {mark}")
            a, b = [targets(f,width,height) for f in rows[:2]]
            (u, v), (x, y) = [ink(p,files[-1],width,height) for p in files[:2]]
            if min(u,x) <= 0 or max(u,x) >= 90:
                raise ValueError(f"Check the clean scene and quality settings at {mark}")
            print(f"{mark} {rows[0]['tick']} | {a:.2f} -> {b:.2f} | "
                  f"{u:.2f} -> {x:.2f} | {v} -> {y}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for label in ("before","after","clean"):
        parser.add_argument(label,type=Path)
    args = parser.parse_args()
    report(args.before, args.after, args.clean)
