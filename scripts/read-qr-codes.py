#!/usr/bin/env python3
"""Relit les QR des écrans rendus par tools/screen-render et exige la chaîne attendue, octet pour octet, dans la version attendue (US-FW-022 CA-6)."""

import os

import zxingcpp
from PIL import Image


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
