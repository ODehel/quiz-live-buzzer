#!/usr/bin/env python3
"""Compare les écrans rendus par tools/screen-render à leurs références, au pixel exact (décision #217)."""

import argparse
import os
import shutil
import sys

from PIL import Image, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

RED = (255, 0, 0)


def changed_pixels(render, reference):
    """Masque des pixels différents (255) ; les autres valent 0."""
    difference = ImageChops.difference(render, reference)
    changed = Image.new("L", difference.size, 0)
    for channel in difference.split():
        changed = ImageChops.lighter(changed, channel)
    return changed.point(lambda value: 255 if value else 0)


def write_differences(diffs, name, render_path, reference_path, dimmed, mask):
    """Écrit les différences (pixels différents en rouge sur la référence atténuée `dimmed`), le rendu et la référence."""
    os.makedirs(diffs, exist_ok=True)
    dimmed.paste(RED, mask=mask)
    dimmed.save(os.path.join(diffs, name + "-diff.png"))
    shutil.copyfile(render_path, os.path.join(diffs, name + "-render.png"))
    shutil.copyfile(reference_path, os.path.join(diffs, name + "-reference.png"))


def screen_names(folder):
    return {file_name[:-len(".png")] for file_name in os.listdir(folder) if file_name.endswith(".png")}


def paired_screens(renders, references):
    """Chaque écran des deux dossiers, trié : (nom, a un rendu, a une référence)."""
    rendered, referenced = screen_names(renders), screen_names(references)
    return [(name, name in rendered, name in referenced) for name in sorted(rendered | referenced)]


def compare_screen(name, renders, references, diffs):
    render_path, reference_path = os.path.join(renders, name + ".png"), os.path.join(references, name + ".png")
    try:
        with Image.open(render_path) as render, Image.open(reference_path) as reference:
            if render.size != reference.size:
                return f"{name} : taille {render.width}×{render.height}, la référence fait {reference.width}×{reference.height}"
            mask = changed_pixels(render.convert("RGBA"), reference.convert("RGBA"))
            dimmed = reference.convert("RGB").point(lambda value: value // 4)
    except OSError as error:
        return f"{name} : PNG illisible ({error})"
    count = mask.histogram()[255]
    if not count:
        return None
    if diffs is not None:
        write_differences(diffs, name, render_path, reference_path, dimmed, mask)
    return f"{name} : {count} pixel(s) différent(s)"


def compare(renders, references, diffs):
    problems = []
    for name, rendered, referenced in paired_screens(renders, references):
        if not rendered:
            problems.append(f"{name} : rendu manquant (la référence existe)")
        elif not referenced:
            problems.append(f"{name} : référence manquante (rendu en trop)")
        else:
            problem = compare_screen(name, renders, references, diffs)
            if problem:
                problems.append(problem)
    return problems


def update(renders, references):
    """Recopie chaque rendu différent de sa référence (ou sans référence) et supprime les références sans rendu."""
    changes = []
    for name, rendered, referenced in paired_screens(renders, references):
        reference_path = os.path.join(references, name + ".png")
        if not rendered:
            os.remove(reference_path)
            changes.append(f"{name} : référence supprimée")
        elif not referenced:
            shutil.copyfile(os.path.join(renders, name + ".png"), reference_path)
            changes.append(f"{name} : référence ajoutée")
        elif compare_screen(name, renders, references, None):
            shutil.copyfile(os.path.join(renders, name + ".png"), reference_path)
            changes.append(f"{name} : référence mise à jour")
    return changes


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("renders", help="dossier des PNG rendus par .pio/build/screen-render/program")
    parser.add_argument("--references", default=os.path.join(ROOT, "tools", "screen-render", "references"))
    parser.add_argument("--diffs", default="screens-diff", help="dossier écrit pour chaque écran différent (rendu, référence, différences)")
    parser.add_argument("--update", action="store_true", help="recopie les rendus dans les références (mise à jour volontaire)")
    args = parser.parse_args(argv)
    if not os.path.isdir(args.renders) or not screen_names(args.renders):
        print(f"aucun PNG rendu dans {args.renders} : rien n'est comparé ni mis à jour", file=sys.stderr)
        return 1
    if args.update:
        for change in update(args.renders, args.references):
            print(change)
        print(f"{len(screen_names(args.references))} référence(s) à jour")
        return 0
    problems = compare(args.renders, args.references, args.diffs)
    for problem in problems:
        print(problem, file=sys.stderr)
    if problems:
        print(f"{len(problems)} écran(s) en écart avec leur référence (dossier {args.diffs})", file=sys.stderr)
        return 1
    print(f"{len(screen_names(args.references))} écran(s) identique(s) à leur référence")
    return 0


if __name__ == "__main__":
    sys.exit(main())
