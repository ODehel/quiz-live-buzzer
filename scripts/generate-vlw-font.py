#!/usr/bin/env python3
"""Génère une police VLW lissée (niveaux de gris) pour `lgfx::LGFX_Device::loadFont(const uint8_t*)`.

Usage : python3 scripts/generate-vlw-font.py <police.ttf> <taille en px> <nom> <sortie.h>
Dépendance : pip install freetype-py

Jeu de glyphes de US-FW-008 CA-11, le même que le GFXfont de `generate-gfx-font.py` : 233 glyphes, U+0020 à U+00FF
(Latin-1) plus Œ, œ, –, —, ’, “, ”, … et € (`EXTRA_CODES`). Comme dans le GFXfont, un code de Latin-1 absent de la
police (les contrôles U+007F à U+009F) reçoit le glyphe de `?`. Ÿ (U+0178) est absent : le GFXfont n'a pas ce glyphe
et `GlyphFilter` le remplace par `?` avant le dessin. Tout autre code n'a pas de glyphe : LovyanGFX le dessine
comme un blanc.

Les avances, la ligne de base et la hauteur de ligne sont celles du GFXfont de `generate-gfx-font.py` : le texte
se mesure (`GfxFontMetrics`) et se pose donc au même endroit. Le VLW garde la hauteur de ligne `maxAscent +
maxDescent` que LovyanGFX calcule à la lecture : l'en-tête reçoit l'enveloppe du GFXfont (monochrome) et les
bitmaps lissés qui la dépassent d'un pixel sont rognés, sinon la ligne de base se décalerait.

Format (Processing, lu par `VLWfont::loadFont`) : six entiers de 32 bits gros-boutiens (nombre de glyphes, version
11, taille, 0, montée, descente), puis par glyphe, triés par code, sept entiers (code, hauteur, largeur, avance,
dY au-dessus de la ligne de base, dX depuis le curseur, 0), puis les bitmaps de 8 bits d'alpha, glyphe après glyphe.
La sortie est déterministe : même police, même taille, même fichier.
"""
import importlib.util
import os
import struct
import sys

import freetype

LATIN_1 = range(0x20, 0x100)
FILL_CODE = ord("?")


def glyph_codes(gfx):
    """Les codes du jeu, triés : Latin-1 puis `EXTRA_CODES` du GFXfont (tous au-delà de U+00FF)."""
    return sorted(set(LATIN_1) | set(gfx.EXTRA_CODES))


VLW_VERSION = 11


def load_gfx_generator():
    """Le générateur GFXfont, dont on reprend avances et enveloppe (son nom de fichier contient un tiret)."""
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "generate-gfx-font.py")
    spec = importlib.util.spec_from_file_location("generate_gfx_font", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def gfx_reference(gfx, ttf, size):
    """Retourne ({code: avance du GFXfont}, montée, descente, yAdvance) : l'enveloppe est celle que
    `GFXfont::getDefaultMetric` calcule sur tous les glyphes de la police."""
    _bitmaps, glyphs, y_advance = gfx.generate(ttf, size, "Unused")
    codes = list(range(gfx.FIRST, gfx.LAST + 1)) + gfx.EXTRA_CODES
    advances = {code: glyph[3] for code, glyph in zip(codes, glyphs)}
    ascent = max([0] + [-glyph[5] for glyph in glyphs])
    descent = max([0] + [glyph[2] + glyph[5] for glyph in glyphs])
    return advances, ascent, descent, y_advance


def read_glyph(face, code, ascent, descent):
    """Retourne (largeur, hauteur, dX, dY, alpha) du glyphe lissé, rogné à l'enveloppe (montée, descente)."""
    face.load_char(chr(code), freetype.FT_LOAD_RENDER)
    slot = face.glyph
    bitmap = slot.bitmap
    width, rows, top = bitmap.width, bitmap.rows, slot.bitmap_top
    alpha = [bitmap.buffer[y * bitmap.pitch + x] for y in range(rows) for x in range(width)]
    cut_top = max(0, top - ascent)
    cut_bottom = max(0, (rows - top) - descent)
    if cut_top + cut_bottom >= rows:
        return 0, 0, slot.bitmap_left, top, []
    alpha = alpha[cut_top * width : (rows - cut_bottom) * width]
    return width, rows - cut_top - cut_bottom, slot.bitmap_left, top - cut_top, alpha


def generate(ttf, size):
    """Retourne (glyphes, montée, descente, yAdvance) ; un glyphe est (code, largeur, hauteur, avance, dY, dX, alpha)."""
    advances, ascent, descent, y_advance = gfx_reference(load_gfx_generator(), ttf, size)
    face = freetype.Face(ttf)
    face.set_pixel_sizes(0, size)
    glyphs = []
    gfx = load_gfx_generator()
    for code in glyph_codes(gfx):
        # Latin-1 absent de la police : le glyphe de `?`, comme le GFXfont ; hors Latin-1, une absence est une erreur.
        if face.get_char_index(code) == 0 and code in gfx.EXTRA_CODES:
            raise SystemExit("La police ne contient pas U+%04X" % code)
        source = code if face.get_char_index(code) != 0 else FILL_CODE
        width, height, left, top, alpha = read_glyph(face, source, ascent, descent)
        glyphs.append((code, width, height, advances[code], top, left, alpha))
    return glyphs, ascent, descent, y_advance


def encode(glyphs, ascent, descent, y_advance):
    data = struct.pack(">6i", len(glyphs), VLW_VERSION, y_advance, 0, ascent, descent)
    for code, width, height, advance, top, left, _alpha in glyphs:
        data += struct.pack(">7i", code, height, width, advance, top, left, 0)
    for glyph in glyphs:
        data += bytes(glyph[6])
    return data


def to_header(data, name, ttf, size):
    lines = [
        "// Généré par scripts/generate-vlw-font.py : ne pas modifier à la main.",
        "// Police : %s, %d px, VLW lissé (8 bits d'alpha), 233 glyphes : Latin-1, Œ, œ, –, —, ’, “, ”, …, €. Licence : SIL OFL 1.1 (voir OFL.txt)." % (ttf, size),
        "#ifndef %s_H" % name.upper(),
        "#define %s_H" % name.upper(),
        "",
        "#include <LovyanGFX.hpp>",
        "",
        "static const uint8_t %s[] PROGMEM = {" % name,
    ]
    for i in range(0, len(data), 16):
        lines.append("    " + ", ".join("0x%02X" % b for b in data[i : i + 16]) + ",")
    lines += ["};", "", "#endif", ""]
    return "\n".join(lines)


def main(argv):
    if len(argv) != 5:
        sys.stderr.write(__doc__)
        return 2
    ttf, size, name, output = argv[1], int(argv[2]), argv[3], argv[4]
    glyphs, ascent, descent, y_advance = generate(ttf, size)
    data = encode(glyphs, ascent, descent, y_advance)
    with open(output, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(to_header(data, name, ttf.replace("\\", "/").split("/")[-1], size))
    print("%s : %d octets, %d glyphes, montée %d, descente %d" % (name, len(data), len(glyphs), ascent, descent))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
