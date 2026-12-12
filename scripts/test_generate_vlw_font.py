#!/usr/bin/env python3
"""Vérifie que scripts/generate-vlw-font.py produit un VLW que LovyanGFX 1.3.0 lit comme le GFXfont actuel.

Usage : OSWALD_TTF=<Oswald-Regular.ttf> python3 scripts/test_generate_vlw_font.py
Sans OSWALD_TTF (la police n'est pas versionnée : voir src/fonts/README.md), les tests sont ignorés ; la CI la télécharge
au commit épinglé (décision #176) et refuse tout test ignoré.

`read_vlw` refait la lecture de `lgfx::VLWfont::loadFont` (lib LovyanGFX 1.3.0, `lgfx_fonts.cpp`) : en-tête de six
entiers de 32 bits gros-boutiens, puis 28 octets par glyphe, puis les bitmaps de 8 bits d'alpha.
"""
import importlib.util
import os
import struct
import unittest

TTF = os.environ.get("OSWALD_TTF")
SCRIPTS = os.path.dirname(os.path.abspath(__file__))
SIZES = [30, 38, 48]


def load_script(file_name):
    spec = importlib.util.spec_from_file_location(file_name.replace("-", "_")[:-3], os.path.join(SCRIPTS, file_name))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def read_vlw(data):
    """Retourne (glyphes, hauteur de ligne, ligne de base) comme `VLWfont::loadFont`.

    Chaque glyphe est (code, hauteur, largeur, avance, dY, dX, alpha)."""
    count, _version, font_size, _unused, ascent, descent = struct.unpack(">6i", data[:24])
    max_ascent = abs(ascent)
    max_descent = abs(descent)
    glyphs = []
    bitmap_start = 24 + count * 28
    for i in range(count):
        code, height, width, advance, top, left, _pad = struct.unpack(">7i", data[24 + i * 28 : 52 + i * 28])
        glyphs.append((code, height, width, advance, top, left, None))
        if code > 0xFF or (0x20 < code < 0xA0 and code != 0x7F):
            max_ascent = max(max_ascent, top)
            max_descent = max(max_descent, height - top)
    with_alpha = []
    offset = bitmap_start
    for code, height, width, advance, top, left, _ in glyphs:
        with_alpha.append((code, height, width, advance, top, left, data[offset : offset + width * height]))
        offset += width * height
    assert offset == len(data), "des octets restent après le dernier bitmap"
    return with_alpha, max_ascent + max_descent, max_ascent


@unittest.skipUnless(TTF, "OSWALD_TTF absent")
class GenerateVlwFontTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.vlw = load_script("generate-vlw-font.py")
        cls.gfx = load_script("generate-gfx-font.py")

    def render(self, size):
        glyphs, ascent, descent, y_advance = self.vlw.generate(TTF, size)
        return self.vlw.encode(glyphs, ascent, descent, y_advance)

    def gfx_glyphs(self, size):
        """Les glyphes du GFXfont par code : (offset, largeur, hauteur, avance, xOffset, yOffset)."""
        _bitmaps, glyphs, _y_advance = self.gfx.generate(TTF, size, "Unused")
        codes = list(range(self.gfx.FIRST, self.gfx.LAST + 1)) + self.gfx.EXTRA_CODES
        return dict(zip(codes, glyphs))

    def test_the_glyph_set_is_the_whole_gfx_font_except_the_missing_y_diaeresis_in_code_order(self):
        # US-FW-008 CA-11 : Latin-1 plus Œ œ – — ’ “ ” … € ; Ÿ (U+0178) n'est pas dans le GFXfont.
        glyphs, _height, _baseline = read_vlw(self.render(30))
        codes = [g[0] for g in glyphs]
        expected = set(range(0x20, 0x100)) | {ord(c) for c in "Œœ–—’“”…€"}
        self.assertEqual(len(codes), 233)
        self.assertEqual(codes, sorted(expected))

    def test_every_advance_is_the_one_of_the_gfx_font(self):
        for size in SIZES:
            gfx = self.gfx_glyphs(size)
            for code, _h, _w, advance, _top, _left, _alpha in read_vlw(self.render(size))[0]:
                self.assertEqual(advance, gfx[code][3], "U+%04X à %d px" % (code, size))

    def test_line_height_and_baseline_are_those_of_the_gfx_font(self):
        for size in SIZES:
            gfx = self.gfx_glyphs(size)
            above = max(0, max(-g[5] for g in gfx.values()))
            below = max(0, max(g[2] + g[5] for g in gfx.values()))
            _glyphs, height, baseline = read_vlw(self.render(size))[0:3]
            self.assertEqual((height, baseline), (above + below, above), "%d px" % size)

    def test_the_bitmaps_are_8_bit_alpha_with_ink(self):
        glyphs, _height, _baseline = read_vlw(self.render(38))
        letter = next(g for g in glyphs if g[0] == ord("O"))
        self.assertGreater(letter[1] * letter[2], 0)
        self.assertTrue(any(0 < a < 255 for a in letter[6]), "aucun niveau de gris : rendu non lissé")

    def test_the_output_is_deterministic(self):
        self.assertEqual(self.render(30), self.render(30))

    def test_the_header_declares_a_progmem_array_named_after_the_font(self):
        text = self.vlw.to_header(b"\x00\x01", "OswaldRegular30Vlw", "Oswald-Regular.ttf", 30)
        self.assertIn("static const uint8_t OswaldRegular30Vlw[] PROGMEM = {", text)
        self.assertIn("0x00, 0x01,", text)


if __name__ == "__main__":
    unittest.main()
