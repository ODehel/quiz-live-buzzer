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


def compare(renders, references, diffs):
    problems = []
    for file_name in sorted(os.listdir(references)):
        name = file_name[:-len(".png")]
        with Image.open(os.path.join(renders, file_name)) as render, Image.open(os.path.join(references, file_name)) as reference:
            count = count_different_pixels(render.convert("RGBA"), reference.convert("RGBA"))
        if count:
            problems.append(f"{name} : {count} pixel(s) différent(s)")
    return problems
