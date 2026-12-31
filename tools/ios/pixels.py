#!/usr/bin/env python3
"""Compare full-resolution pixels from matched Metal replay directories."""
import argparse
from pathlib import Path
from PIL import Image
from audit import frames


def pictures(directory):
    result = {}
    for path in directory.glob("*/frames.tsv"):
        for row in frames(path):
            name = row["label"]
            image = path.parent / (name + ".png")
            if not image.is_file():
                continue
            key = (path.parent.name, name)
            if key in result:
                raise ValueError(f"Repeated picture label {key}")
            result[key] = (row["tick"], row["area"], row["page"], row["metrics"][:2], image)
    if not result:
        raise ValueError(f"No named replay captures under {directory}")
    return result


def differences(a, b):
    with Image.open(a) as first, Image.open(b) as second:
        if first.size != second.size or first.mode != second.mode or first.mode not in ("RGB", "RGBA"):
            raise ValueError(f"Image format mismatch for {a} and {b}")
        width, height = first.size
        channels = len(first.getbands())
        row = width * channels
        before, after = memoryview(first.tobytes()), memoryview(second.tobytes())
    changed = peak = total = 0
    if before != after:
        for y in range(height):
            left = y * row
            if before[left:left+row] == after[left:left+row]:
                continue
            for start in range(left, left + row, channels):
                pixel = max(abs(before[i]-after[i]) for i in range(start, start+3))
                changed += int(pixel > 0)
                peak = max(peak, pixel)
                total += pixel
    return width*height, changed, peak, total


def compare(options):
    old, new = pictures(options.reference), pictures(options.candidate)
    if old.keys() != new.keys():
        raise ValueError(f"Unmatched pictures {old.keys() ^ new.keys()}")
    count = pixels = largest = 0
    passed = True
    for key in sorted(old):
        if old[key][:-1] != new[key][:-1]:
            raise ValueError(f"Different tick, area, page or render dimensions for {key}")
        size, changed, peak, total = differences(old[key][-1], new[key][-1])
        count += changed
        pixels += size
        largest = max(largest, peak)
        print(f"{'/'.join(key):30} {changed:8} of {size} changed   peak {peak:3}   mean {total/size:.7f}")
        if options.max_changed is not None and changed > options.max_changed:
            passed = False
        if options.max_error is not None and peak > options.max_error:
            passed = False
    print(f"{len(old)} matching views, {count} changed pixels of {pixels}, maximum channel difference {largest}")
    return passed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--max-changed", type=int, help="fail above this number of changed pixels in any one view")
    parser.add_argument("--max-error", type=int, help="fail above this absolute channel difference from 0 to 255")
    args = parser.parse_args()
    if args.max_changed is not None and args.max_changed < 0:
        parser.error("--max-changed must be non-negative")
    if args.max_error is not None and not 0 <= args.max_error <= 255:
        parser.error("--max-error must be between 0 and 255")
    raise SystemExit(0 if compare(args) else 1)
