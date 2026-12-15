#!/usr/bin/env python3
"""Compare les écrans rendus par tools/screen-render à leurs références, au pixel exact (décision #217)."""

import os

from PIL import Image, ImageChops


def count_different_pixels(render, reference):
    difference = ImageChops.difference(render, reference)
    changed = Image.new("L", difference.size, 0)
    for channel in difference.split():
        changed = ImageChops.lighter(changed, channel)
    return difference.size[0] * difference.size[1] - changed.histogram()[0]


def screen_names(folder):
    return {file_name[:-len(".png")] for file_name in os.listdir(folder) if file_name.endswith(".png")}


def compare(renders, references, diffs):
    problems = []
    rendered, referenced = screen_names(renders), screen_names(references)
    for name in sorted(rendered | referenced):
        if name not in rendered:
            problems.append(f"{name} : rendu manquant (la référence existe)")
            continue
        if name not in referenced:
            problems.append(f"{name} : référence manquante (rendu en trop)")
            continue
        file_name = name + ".png"
        with Image.open(os.path.join(renders, file_name)) as render, Image.open(os.path.join(references, file_name)) as reference:
            if render.size != reference.size:
                problems.append(f"{name} : taille {render.width}×{render.height}, la référence fait {reference.width}×{reference.height}")
                continue
            count = count_different_pixels(render.convert("RGBA"), reference.convert("RGBA"))
        if count:
            problems.append(f"{name} : {count} pixel(s) différent(s)")
    return problems
