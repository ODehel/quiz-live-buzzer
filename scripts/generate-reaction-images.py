#!/usr/bin/env python3
"""Génère les vingt images des réactions du personnage, des PNG de 300 × 300 px (US-FW-014 CA-11, décision #292).

Usage : python3 scripts/generate-reaction-images.py [dossier de sortie, par défaut data/]
Dépendance : scripts/requirements-generate-reaction-images.txt (resvg-py).

Une image par SVG de docs/mockups/avatars/, même nom (`ravi.png`, `ravi-f.png`…). Comme les sons système, `data/` est ignoré
par git et son contenu est gravé dans la partition `spiffs` de l'Advance (`pio run -d boards/advance -e esp32-advance -t uploadfs`) :
générer les sons ET les images avant, `uploadfs` remplace toute la partition.

Chaque image est le médaillon entier : fond blanc, coins arrondis de 32 px (transparents au-delà), personnage recadré comme
dans la maquette (`.medal img` de mockup.css : zoom de 1,35 centré à 50 % × 40 %).
"""
import glob
import os
import sys

import resvg_py

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AVATARS = os.path.join(ROOT, "docs", "mockups", "avatars")
MEDALLION_SIZE = 300
CORNER_RADIUS = 32
AVATAR_SIZE = 280  # côté du viewBox des SVG
ZOOM = 1.35
CENTER_X, CENTER_Y = 0.5, 0.4
AVATAR_VIEW_BOX = 'viewBox="0 0 280 280"'
AVATAR_DIMENSIONS = 'width="280" height="280"'


def medallion(avatar):
    """Le SVG du médaillon qui porte le SVG `avatar`."""
    if AVATAR_VIEW_BOX not in avatar or AVATAR_DIMENSIONS not in avatar:
        raise ValueError("SVG inattendu : viewBox ou dimensions différentes de 280 × 280")
    side = AVATAR_SIZE / ZOOM
    left = (AVATAR_SIZE - side) * CENTER_X
    top = (AVATAR_SIZE - side) * CENTER_Y
    cropped = avatar.replace(AVATAR_VIEW_BOX, 'viewBox="%.4f %.4f %.4f %.4f"' % (left, top, side, side), 1)
    cropped = cropped.replace(AVATAR_DIMENSIONS, 'width="%d" height="%d"' % (MEDALLION_SIZE, MEDALLION_SIZE), 1)
    shape = '<rect width="%d" height="%d" rx="%d"' % (MEDALLION_SIZE, MEDALLION_SIZE, CORNER_RADIUS)
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d"><defs><clipPath id="medallion">%s/></clipPath></defs>'
            '%s fill="#ffffff"/><g clip-path="url(#medallion)">%s</g></svg>') % (MEDALLION_SIZE, MEDALLION_SIZE, shape, shape, cropped)


def generate(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    for source in sorted(glob.glob(os.path.join(AVATARS, "*.svg"))):
        with open(source, encoding="utf-8") as f:
            png = resvg_py.svg_to_bytes(svg_string=medallion(f.read()), skip_system_fonts=True)
        path = os.path.join(out_dir, os.path.splitext(os.path.basename(source))[0] + ".png")
        with open(path, "wb") as f:
            f.write(bytes(png))
        paths.append(path)
    return paths


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "data")
    for path in generate(out_dir):
        print("%s : %d octets" % (path, os.path.getsize(path)))


if __name__ == "__main__":
    main()
