#!/usr/bin/env python3
"""Relit les QR des écrans rendus par tools/screen-render et exige la chaîne attendue, octet pour octet, dans la version attendue (US-FW-022 CA-6)."""

import argparse
import os
import sys

import zxingcpp
from PIL import Image

# Les écrans de configuration de tools/screen-render/main.cpp et le QR que chacun doit porter : (chaîne, version) ou None (aucun QR). Donnée de spec, écrite ici et non relue dans le code
# qui dessine : sinon une chaîne changée des deux côtés passerait (même principe que overflow-check, décision #222). Versions : table de US-FW-022 (niveau de correction bas).
CONFIGURATION_SCREENS = {
    # CA-12 : `WIFI:T:WPA;S:BuzzOLive-XXXX;P:<12 caractères a-z 2-9>;;`, 44 octets, version 3 (29 modules de 8 px), valeurs plausibles fixes.
    "configuration": ("WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;", 3),
    # CA-1 : la plus longue chaîne dessinée, 321 octets, version 11 (61 modules de 4 px). Minuscules : le mode octet, celui des capacités de la table.
    "configuration-321-bytes": (("abcdefghijklmnopqrstuvwxyz0123456789" * 9)[:321], 11),
    # CA-2 : une chaîne vide, le titre seul, sans carte ni QR.
    "configuration-without-card": None,
}


def read_qr_codes(path):
    with Image.open(path) as screen:
        return zxingcpp.read_barcodes(screen.convert("RGB"), formats=zxingcpp.BarcodeFormat.QRCode)


def check_screen(renders, name, expected):
    """`expected` : (chaîne, version) pour un écran qui porte un seul QR, None pour un écran qui n'en porte aucun."""
    path = os.path.join(renders, name + ".png")
    if not os.path.isfile(path):
        return f"{name} : rendu absent"
    barcodes = read_qr_codes(path)
    if expected is None:
        return f"{name} : {len(barcodes)} QR lu, attendu aucun" if barcodes else None
    if len(barcodes) != 1:
        return f"{name} : {len(barcodes) or 'aucun'} QR lu, attendu un"
    text, version = expected
    read = barcodes[0].bytes
    if read != text.encode("utf-8"):
        return f"{name} : le QR porte {read!r}, attendu {text.encode('utf-8')!r}"
    read_version = int(barcodes[0].extra["Version"])
    if read_version != version:
        return f"{name} : QR de version {read_version}, attendu {version}"
    return None


def check(renders, expectations):
    problems = []
    for name, expected in sorted(expectations.items()):
        problem = check_screen(renders, name, expected)
        if problem:
            problems.append(problem)
    return problems


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("renders", help="dossier des PNG rendus par .pio/build/screen-render/program")
    args = parser.parse_args(argv)
    problems = check(args.renders, CONFIGURATION_SCREENS)
    for problem in problems:
        print(problem, file=sys.stderr)
    if problems:
        print(f"{len(problems)} écran(s) de configuration en écart avec leur QR attendu", file=sys.stderr)
        return 1
    print(f"{len(CONFIGURATION_SCREENS)} écran(s) de configuration relu(s) comme attendu")
    return 0


if __name__ == "__main__":
    sys.exit(main())
