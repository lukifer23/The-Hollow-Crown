"""Follow every rig during the full Tekko playback."""
import re
import subprocess

from fresh import fresh


def symbols():
    output = subprocess.run(["nm", "--defined-only", "build/jerks"],
                            capture_output=True, text=True, check=True).stdout
    return {int(a, 16): name for a, kind, name in
            (line.split() for line in output.splitlines() if len(line.split()) == 3)
            if kind in "rRdD"}


# A hammer, a fistful of reins and a wave are all meant to be quick.
HANDS = {"fistLeft", "fistRight", "openPalm", "pointFinger"}


class Motion:
    def __init__(self, expected):
        fresh("build/jerks")
        self.expected = set(expected)
        self.done = set()
        self.models = symbols()
        self.followed = self.frames = 0
        self.leaps = {}

    def record(self, name, output, frames):
        if name not in self.expected or name in self.done:
            raise ValueError(f"Unexpected motion check for {name}")
        reports = re.findall(r"^jerks (\d+) ticks, (\d+) looks, (\d+) followed$", output, re.M)
        if len(reports) != 1 or not frames:
            raise ValueError(f"Missing or duplicate motion report for {name}")
        ticks, looks, followed = map(int, reports[0])
        if not ticks or followed > looks:
            raise ValueError(f"Invalid joint counts for {name}")
        for line in output.splitlines():
            if not line.startswith("jerk "):
                continue
            match = re.fullmatch(r"jerk 0x(\w+) looks \d+ jumps \d+ leaps (\d+) (.*)", line)
            if not match:
                raise ValueError(f"Malformed motion report for {name}")
            at, leapt, rest = match.groups()
            who = self.models[int(at, 16)]
            if int(leapt) and who not in HANDS:
                self.leaps.setdefault(who, []).append((int(leapt), name, rest))
        self.followed += followed
        self.frames += frames
        self.done.add(name)

    def finish(self):
        if self.expected != self.done:
            raise ValueError(f"Missing motion checks for {sorted(self.expected - self.done)}")
        if self.followed <= 5000:
            raise ValueError("Too few movements followed")
        for who, where in sorted(self.leaps.items()):
            print(f"FAIL {who} {sum(w[0] for w in where)} in {len(where)} journeys, {max(where)[1]} {max(where)[2]}")
        if self.leaps:
            raise AssertionError(f"{len(self.leaps)} creatures that jump about")
        print(f"PASS {self.followed} movements followed, 0 creatures that jump about "
              f"on {len(self.done)} journeys ({self.frames} frames)")
