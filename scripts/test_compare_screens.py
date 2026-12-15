#!/usr/bin/env python3
"""Vérifie que scripts/compare-screens.py compare les écrans rendus du buzzer à leurs références au pixel exact (décision #217).

Usage : python3 scripts/test_compare_screens.py   (dépendance : Pillow)
Les tests écrivent des PNG temporaires : le script prend ses dossiers en paramètre.
"""
import importlib.util
import os
import tempfile
import unittest

from PIL import Image

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("compare_screens", os.path.join(SCRIPTS, "compare-screens.py"))
COMPARE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(COMPARE)

WHITE = (255, 255, 255)


class CompareScreensTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.renders = self.folder("renders")
        self.references = self.folder("references")
        self.diffs = os.path.join(self.dir.name, "diffs")

    def folder(self, name):
        path = os.path.join(self.dir.name, name)
        os.makedirs(path)
        return path

    def write_png(self, folder, name, size=(8, 4), pixels=()):
        image = Image.new("RGB", size, WHITE)
        for position, color in pixels:
            image.putpixel(position, color)
        path = os.path.join(folder, name + ".png")
        image.save(path)
        return path

    def compare(self):
        return COMPARE.compare(self.renders, self.references, self.diffs)

    def test_a_render_identical_to_its_reference_passes(self):
        self.write_png(self.renders, "init")
        self.write_png(self.references, "init")
        self.assertEqual([], self.compare())

    def test_a_render_that_differs_by_one_pixel_fails_with_the_count(self):
        self.write_png(self.renders, "init", pixels=[((3, 2), (255, 255, 254))])
        self.write_png(self.references, "init")
        self.assertEqual(["init : 1 pixel(s) différent(s)"], self.compare())

    def test_every_differing_pixel_is_counted(self):
        self.write_png(self.renders, "ranking", pixels=[((0, 0), (0, 0, 0)), ((7, 3), (0, 0, 0)), ((4, 1), (0, 0, 0))])
        self.write_png(self.references, "ranking", pixels=[((7, 3), (0, 0, 0))])
        self.assertEqual(["ranking : 2 pixel(s) différent(s)"], self.compare())

    def test_a_reference_without_its_render_fails_by_name(self):
        self.write_png(self.renders, "init")
        self.write_png(self.references, "init")
        self.write_png(self.references, "podium")
        self.assertEqual(["podium : rendu manquant (la référence existe)"], self.compare())

    def test_a_render_without_its_reference_fails_by_name(self):
        self.write_png(self.renders, "init")
        self.write_png(self.renders, "podium")
        self.write_png(self.references, "init")
        self.assertEqual(["podium : référence manquante (rendu en trop)"], self.compare())

    def test_a_render_of_another_size_fails_with_both_sizes(self):
        for size in [(8, 5), (9, 4), (4, 2)]:
            with self.subTest(size=size):
                self.write_png(self.renders, "init", size=size)
                self.write_png(self.references, "init")
                self.assertEqual([f"init : taille {size[0]}×{size[1]}, la référence fait 8×4"], self.compare())


if __name__ == "__main__":
    unittest.main()
