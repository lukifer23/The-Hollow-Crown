#!/usr/bin/env python3
"""Regression checks for measurement geometry, independent of device timings."""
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
        for step, ticks in ((132, 3264), (148, 75022), (172, 111916), (184, 8666), (152, 40192)):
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


if __name__ == "__main__":
    unittest.main()
