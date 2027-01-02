#!/usr/bin/env python3
"""Regression checks for measurement geometry and optional captured journeys."""
import unittest

from journey_report import reference_kib, table_layout


class CommandPages(unittest.TestCase):
    def test_west_yard(self):
        # First and last VM samples in the original 111,916-step cover recording.
        sizes = (172, 16384, 13664)
        self.assertEqual(reference_kib(98771, sizes), 16608)
        self.assertEqual(reference_kib(109483, sizes), 18400)

    def test_first_and_last_byte(self):
        # Check the last byte of each row against a separate page-index calculation.
        for step, ticks in ((132, 3264), (148, 75022), (172, 111916), (184, 8666), (152, 40192), (152, 89672)):
            for page in (4096, 16384):
                for first in (4, step, page):
                    sizes = step, page, first
                    self.assertEqual(reference_kib(0, sizes), 0)
                    for tick in (1, 2, page // step, page // step + 1, ticks):
                        last_byte = page - first + tick * step - 1
                        self.assertEqual(reference_kib(tick, sizes),
                                         (last_byte // page + 1) * (page // 1024))

    def test_layout_integrity(self):
        row = dict(step_bytes="132", page_bytes="16384", first_bytes="8136")
        self.assertIsNone(table_layout([{}], None, self.assertTrue))
        self.assertEqual(table_layout([row], None, self.assertTrue), (132, 16384, 8136))
        for change in (dict(step_bytes="148"), dict(first_bytes=None), dict(page_bytes="")):
            with self.assertRaises(AssertionError):
                table_layout([row, dict(row, **change)], None, self.assertTrue)
        with self.assertRaises(AssertionError):
            table_layout([row], (172, 16384, 13664), self.assertTrue)
        for sizes in ((0, 4096, 1), (132, 0, 1), (132, 3072, 1), (132, 4096, 4097)):
            with self.assertRaises(AssertionError):
                table_layout([{}], sizes, self.assertTrue)


def check_underdeep(path):
    """Apply one fault at a time to an actual recording, in memory only."""
    from profile import read_frames
    from journey_report import deep_groups

    frames = read_frames(path)

    def check(ok, message):
        if not ok:
            raise ValueError(message)

    expected = int(frames[-1]["journey_tick"])
    deep_groups(frames, expected, check)
    changes = ((75940, "deep_bits", "discoveries"), (78100, "page", "quiet pans"),
               (78700, "page", "lake"), (81800, "page", "low song"),
               (84827, "first_waker", "crystal"), (84840, "wakers_up", "crystal"),
               (84845, "snuffer_wind", "puffs"), (84890, "snuffer_puffs", "puffs"),
               (84933, "glow_left", "Glow"), (85170, "wakers_down", "crystal"),
               (87516, "dim_blots", "blots"), (87638, "dim_hp", "health"),
               (87690, "dim_splits", "phase"), (87732, "dim_lit", "light"),
               (87818, "deep_alive", "copies"), (87878, "dim_wave", "phase"),
               (87968, "xp", "reward"), (88018, "coins", "reward"),
               (89178, "dim_hp", "stale combat"), (89672, "health", "return to the mine"))
    for tick, field, error in changes:
        i = next(i for i, f in enumerate(frames) if f["journey_tick"] >= tick)
        if tick == expected:
            i = len(frames)-1
        original = frames[i]
        changed = {k: original[k] for k in original.columns}
        changed[field] += 1
        frames[i] = changed
        try:
            deep_groups(frames, expected, check)
        except ValueError as exc:
            if error not in str(exc):
                raise
        else:
            raise AssertionError(f"Accepted changed {field} at {tick}")
        finally:
            frames[i] = original
    print(f"PASS rejected {len(changes)} incorrect Underdeep samples.")


if __name__ == "__main__":
    import sys
    if len(sys.argv) == 3 and sys.argv[1] == "--underdeep":
        from pathlib import Path
        check_underdeep(Path(sys.argv[2]))
    else:
        unittest.main()
