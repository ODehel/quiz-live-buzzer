#!/usr/bin/env python3
"""Vérifie que scripts/compare-screens.py compare les écrans rendus du buzzer à leurs références au pixel exact (décision #217).

Usage : python3 scripts/test_compare_screens.py   (dépendance : Pillow)
Les tests écrivent des PNG temporaires : le script prend ses dossiers en paramètre.
"""
import contextlib
import importlib.util
import io
import os
import tempfile
import unittest

from PIL import Image

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("compare_screens", os.path.join(SCRIPTS, "compare-screens.py"))
COMPARE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(COMPARE)

WHITE = (255, 255, 255)


class ScreensTestCase(unittest.TestCase):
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

    def run_main(self, *options):
        output = io.StringIO()
        with contextlib.redirect_stdout(output), contextlib.redirect_stderr(output):
            status = COMPARE.main([self.renders, "--references", self.references, "--diffs", self.diffs, *options])
        return status, output.getvalue()


class CompareScreensTest(ScreensTestCase):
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

    def test_an_empty_or_unreadable_png_fails_by_name_and_the_other_screens_are_still_compared(self):
        for content in [b"", b"not a png"]:
            with self.subTest(content=content):
                with open(os.path.join(self.renders, "init.png"), "wb") as f:
                    f.write(content)
                self.write_png(self.references, "init")
                self.write_png(self.renders, "podium", pixels=[((0, 0), (0, 0, 0))])
                self.write_png(self.references, "podium")
                problems = self.compare()
                self.assertEqual(2, len(problems), problems)
                self.assertTrue(problems[0].startswith("init : PNG illisible"), problems[0])
                self.assertEqual("podium : 1 pixel(s) différent(s)", problems[1])


class DifferencesTest(ScreensTestCase):
    def test_the_differing_pixels_are_red_on_the_dimmed_reference(self):
        self.write_png(self.renders, "init", pixels=[((3, 2), (0, 0, 0)), ((1, 1), (200, 100, 40))])
        self.write_png(self.references, "init", pixels=[((1, 1), (200, 100, 40)), ((5, 0), (0, 0, 0))])
        self.compare()
        with Image.open(os.path.join(self.diffs, "init-diff.png")) as diff:
            self.assertEqual((8, 4), diff.size)
            self.assertEqual((255, 0, 0), diff.getpixel((3, 2)))
            self.assertEqual((255, 0, 0), diff.getpixel((5, 0)))
            self.assertEqual((50, 25, 10), diff.getpixel((1, 1)))
            self.assertEqual((63, 63, 63), diff.getpixel((0, 0)))

    def test_the_render_and_the_reference_are_copied_beside_the_differences(self):
        render = self.write_png(self.renders, "init", pixels=[((3, 2), (0, 0, 0))])
        reference = self.write_png(self.references, "init")
        self.compare()
        for path, copy in [(render, "init-render.png"), (reference, "init-reference.png")]:
            with open(path, "rb") as original, open(os.path.join(self.diffs, copy), "rb") as copied:
                self.assertEqual(original.read(), copied.read(), copy)

    def test_nothing_is_written_for_a_screen_identical_to_its_reference(self):
        self.write_png(self.renders, "init")
        self.write_png(self.references, "init")
        self.write_png(self.renders, "podium", pixels=[((0, 0), (0, 0, 0))])
        self.write_png(self.references, "podium")
        self.compare()
        self.assertEqual(["podium-diff.png", "podium-reference.png", "podium-render.png"], sorted(os.listdir(self.diffs)))

    def test_no_differences_folder_is_created_when_every_screen_matches(self):
        self.write_png(self.renders, "init")
        self.write_png(self.references, "init")
        self.compare()
        self.assertFalse(os.path.exists(self.diffs))


class MainTest(ScreensTestCase):
    def test_matching_screens_exit_with_0_and_say_how_many_were_compared(self):
        self.write_png(self.renders, "init")
        self.write_png(self.references, "init")
        self.write_png(self.renders, "podium")
        self.write_png(self.references, "podium")
        status, output = self.run_main()
        self.assertEqual(0, status)
        self.assertIn("2 écran(s) identique(s) à leur référence", output)

    def test_a_difference_exits_with_1_and_prints_each_problem(self):
        self.write_png(self.renders, "init", pixels=[((0, 0), (0, 0, 0))])
        self.write_png(self.references, "init")
        self.write_png(self.references, "podium")
        status, output = self.run_main()
        self.assertEqual(1, status)
        self.assertIn("init : 1 pixel(s) différent(s)", output)
        self.assertIn("podium : rendu manquant (la référence existe)", output)


class UpdateTest(ScreensTestCase):
    def test_update_copies_every_render_over_its_reference_and_removes_the_references_without_render(self):
        changed = self.write_png(self.renders, "init", pixels=[((0, 0), (0, 0, 0))])
        added = self.write_png(self.renders, "podium")
        self.write_png(self.references, "init")
        self.write_png(self.references, "ranking")
        status, output = self.run_main("--update")
        self.assertEqual(0, status)
        self.assertEqual(["init.png", "podium.png"], sorted(os.listdir(self.references)))
        for path in [changed, added]:
            with open(path, "rb") as render, open(os.path.join(self.references, os.path.basename(path)), "rb") as reference:
                self.assertEqual(render.read(), reference.read())
        self.assertEqual([], self.compare())
        for line in ["init : référence mise à jour", "podium : référence ajoutée", "ranking : référence supprimée"]:
            self.assertIn(line, output)

    def test_update_leaves_an_identical_reference_untouched_and_silent(self):
        self.write_png(self.renders, "init")
        reference = self.write_png(self.references, "init")
        os.utime(reference, (0, 0))
        status, output = self.run_main("--update")
        self.assertEqual(0, status)
        self.assertEqual(0, os.stat(reference).st_mtime)
        self.assertNotIn("init", output)


class RendersFolderTest(ScreensTestCase):
    def test_a_missing_or_empty_renders_folder_fails_by_name_and_leaves_the_references_untouched(self):
        reference = self.write_png(self.references, "init")
        with open(os.path.join(self.renders, "notes.txt"), "w") as f:
            f.write("pas un PNG")
        for renders in [self.renders, os.path.join(self.dir.name, "absent")]:
            for options in [(), ("--update",)]:
                with self.subTest(renders=renders, options=options):
                    self.renders = renders
                    status, output = self.run_main(*options)
                    self.assertEqual(1, status)
                    self.assertIn(f"aucun PNG rendu dans {renders}", output)
                    self.assertEqual(["init.png"], os.listdir(self.references))
                    self.assertTrue(os.path.exists(reference))
                    self.assertFalse(os.path.exists(self.diffs))


if __name__ == "__main__":
    unittest.main()
