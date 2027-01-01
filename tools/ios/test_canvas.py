#!/usr/bin/env python3
"""Check the actual linked register and reject stale or ambiguous review evidence."""
import csv
from io import StringIO
import os
from pathlib import Path
import tempfile
import unittest

import canvas


class TestCanvas(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        os.chdir(canvas.ROOT)
        cls.items = canvas.catalog()
        cls.arrivals = canvas.REFERENCE.read_text().splitlines()
        cls.header = canvas.REVIEWS.read_text().splitlines()[0]
        cls.sample = "foe/2\tMillstone imp\tanimation contact\treviewed\tdocs/ios/gallery/millstone-parry.mp4\tParry"

    def read(self, *rows, arrivals=None):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            path = directory / "evidence.tsv"
            path.write_text("\n".join((self.header, *rows)) + "\n")
            reference = directory / "entrances.tsv"
            reference.write_text("\n".join(self.arrivals if arrivals is None else arrivals) + "\n")
            return canvas.reviews(self.items, path, reference)

    def test_single_subject(self):
        evidence = self.read(self.sample)
        out = canvas.render(self.items, evidence)
        expanded = {r["id"]: r for r in csv.DictReader(StringIO(out), delimiter="\t")}
        self.assertEqual(len(expanded), len(self.items))
        self.assertEqual(len(expanded["foe/2"]), 20)
        self.assertIn("species/2", expanded["foe/2"]["context"])
        self.assertEqual(expanded["foe/2"]["contact"], "reviewed")
        self.assertEqual(expanded["foe/2"]["movement"], "inventoried")
        self.assertEqual(expanded["species/2"]["contact"], "inventoried")
        self.assertEqual(expanded["foe/3"]["contact"], "inventoried")
        self.assertEqual(expanded["area/0"]["visibility"], "sampled")
        self.assertEqual(expanded["area/0"]["model"], "inventoried")
        self.assertEqual(expanded["site/0"]["visibility"], "inventoried")
        self.assertEqual(canvas.select(self.items, evidence, "foe/2", None), ["foe/2"])
        self.assertNotIn("foe/2", canvas.select(self.items, evidence, "foe/", "animation"))
        self.assertIn("foe/20", canvas.select(self.items, evidence, "foe/", "animation"))

    def test_review_integrity(self):
        for old, new in (("foe/2", "foe/3"), ("foe/2", "orphan/999"), ("contact", "contacts"),
                         ("contact", "animation"), ("reviewed", "finished"), ("parry.mp4", "missing.mp4"),
                         ("Parry", "")):
            with self.subTest(new=new), self.assertRaises(ValueError):
                self.read(self.sample.replace(old, new))
        with self.assertRaises(ValueError):
            self.read(self.sample, self.sample.replace("animation contact", "contact"))

    def test_arrival_integrity(self):
        for data in (self.arrivals[:-1], self.arrivals + self.arrivals[1:2],
                     [s.replace("Hearthvale", "Wrong view") for s in self.arrivals]):
            with self.assertRaises(ValueError):
                self.read(arrivals=data)


if __name__ == "__main__":
    unittest.main()
