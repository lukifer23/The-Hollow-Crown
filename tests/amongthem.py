"""Short motion studies from unmodified controller openings.

Run from the project root after trace. Only the copy gets extra neutral
frames, a second conversation with Nod, or time to read after Continue.
"""

import argparse
from pathlib import Path

from countvotes import A, input_frame, markers


def fork(source, name):
    route, marker, length = {
        "chiefEngineer": ("warmbrick", "chiefEngineer", 135),
        "quillAnswers": ("byhand", "quillAnswers", 98),
        "yaraAnswers": ("byhand", "yaraAnswers", 225),
        "nodPoints": ("byhand", "nodAnswers", 100),
        "orrinsNote": ("decorator", "longEnding", 125),
        "walkAway": ("byhand", "yaraAnswers", 60),
        "handsKept": ("byhand", "yaraAnswers", 30),
    }[name]
    ticks = (source / (route + ".txt")).read_bytes().splitlines(keepends=True)
    start = markers(source / (route + "-points.txt"))[marker]
    at = 2 * (start + 1)
    if len(ticks) % 2 or ticks[at:at + 2] != input_frame(A):
        raise ValueError(f"Expected A to close {marker}")
    if name == "orrinsNote":
        # Sit with the book, then read each page for 25 frames. The
        # chair and four page turns can start on either half of a frame.
        end = at
        while end and ticks[end - 1] == input_frame(0)[0]:
            end -= 1
        first = end - 9
        if first < 0 or ticks[first:end + 1] != input_frame(A) * 5:
            raise ValueError("Expected the chair and four page turns")
        keys = (input_frame(A) + input_frame(0) * 24) * 5
        rest = [input_frame(0)[0]] * (10 + first % 2)
        return b"".join(ticks[:first] + keys + rest), first // 2, length
    # Insert after the page opens, or just after dismissing it.
    if name in ("walkAway", "nodPoints", "handsKept"):
        at += 2
        start += 1
    if name == "nodPoints":
        # Same lamp, next question. Nod now directs us to the clerk.
        ticks[at:at] = input_frame(0) * 5 + input_frame(A)
        at += 12
        start += 6
    if name == "handsKept":
        # The recording saves, goes to the title and continues immediately.
        keys = (4096, 256, A, A)
        if ticks[at:at + 8] != [t for key in keys for t in input_frame(key)]:
            raise ValueError("Expected Start, Up, A and Continue")
        at += 8
        start += 4
    # End the excerpt on this view. Keep the ordinary input and markers intact.
    return b"".join(ticks[:at] + input_frame(0) * (length + 5)), start, length


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("new_folder", type=Path)
    args = parser.parse_args()
    args.new_folder.mkdir()
    for subject in ("chiefEngineer", "quillAnswers", "yaraAnswers", "nodPoints", "walkAway", "handsKept", "orrinsNote"):
        data, first, count = fork(Path("build"), subject)
        (args.new_folder / (subject + ".txt")).write_bytes(data)
        print(subject, first, count)
