#!/usr/bin/env python3
"""Relit les QR des écrans rendus par tools/screen-render et exige la chaîne attendue, octet pour octet, dans la version attendue (US-FW-022 CA-6)."""

import os

import zxingcpp
from PIL import Image


def check_screen(renders, name, expected):
    text, version = expected
    with Image.open(os.path.join(renders, name + ".png")) as screen:
        barcodes = zxingcpp.read_barcodes(screen.convert("RGB"), formats=zxingcpp.BarcodeFormat.QRCode)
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
