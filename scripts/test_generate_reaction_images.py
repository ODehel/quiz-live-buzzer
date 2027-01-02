#!/usr/bin/env python3
"""Vérifie que scripts/generate-reaction-images.py produit les vingt PNG que le buzzer dessine.

Usage : python3 scripts/test_generate_reaction_images.py   (dépendances : requirements-generate-reaction-images.txt et requirements-compare-screens.txt)
"""
import importlib.util
import os
import tempfile
import unittest

from PIL import Image

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("generate_reaction_images", os.path.join(SCRIPTS, "generate-reaction-images.py"))
GEN = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(GEN)

# Les dix réactions (docs/mockups/avatars/README.md) : mêmes noms que dans lib/rendering/Reaction.h.
REACTIONS = {"ravi", "hilare", "amoureux", "malin", "taquin", "decu", "en-colere", "depite", "sonne", "endormi"}
WHITE = (255, 255, 255, 255)


class ReactionImagesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.TemporaryDirectory()
        cls.paths = GEN.generate(cls.dir.name)
        cls.images = {}
        for path in cls.paths:
            with Image.open(path) as image:
                cls.images[os.path.basename(path)] = image.convert("RGBA")

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def test_writes_one_png_per_reaction_and_character(self):
        expected = {name + suffix + ".png" for name in REACTIONS for suffix in ("", "-f")}
        self.assertEqual(expected, set(self.images))
        self.assertEqual(expected, set(os.listdir(self.dir.name)))

    def test_each_image_is_a_medallion_of_300_pixels(self):
        for name, image in self.images.items():
            self.assertEqual((300, 300), image.size, name)

    def test_the_corners_are_transparent_and_the_background_is_white(self):
        for name, image in self.images.items():
            for corner in ((0, 0), (299, 0), (0, 299), (299, 299)):
                self.assertEqual(0, image.getpixel(corner)[3], (name, corner))
            # Sur les bords, hors de l'arrondi de 32 px : le blanc du médaillon, au-dessus des épaules.
            for edge in ((0, 40), (299, 40), (40, 0), (259, 0)):
                self.assertEqual(WHITE, image.getpixel(edge), (name, edge))

    def test_the_character_is_cropped_like_the_mockup(self):
        # Zoom de 1,35 : les épaules touchent le bas du médaillon, ce que le SVG entier ne fait pas sur ses côtés.
        for name, image in self.images.items():
            self.assertNotEqual(WHITE, image.getpixel((150, 299)), name)
            self.assertNotEqual(WHITE, image.getpixel((150, 120)), name)

    def test_the_images_fit_beside_the_sounds_in_the_partition(self):
        self.assertLess(sum(os.path.getsize(path) for path in self.paths), 1024 * 1024)


if __name__ == "__main__":
    unittest.main()
