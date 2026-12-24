#!/usr/bin/env python3
"""Écrit `PhotoSamples.h` : deux JPEG « baseline » de mire pour les images de référence de la photo d'une question (US-FW-020 CA-9).

Pillow (`pip install pillow`) ; relancer le script ne change le fichier que si Pillow encode autrement. Les images sont petites (quelques Ko) : le rendu les agrandit,
ce qui rend les bords rognés visibles à l'œil :
- `Wide` (240 × 100, plus large que la fenêtre) : les côtés sont rognés, la bande magenta de gauche et la bande cyan de droite n'en gardent qu'une partie ;
- `Portrait` (100 × 150, plus haute que la fenêtre) : le haut et le bas sont rognés, la bande rouge du haut et la bande bleue du bas n'en gardent qu'une partie.
"""
import io
import sys
from PIL import Image, ImageDraw


def wide():
    image = Image.new("RGB", (240, 100), (40, 90, 60))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, 29, 99), fill=(220, 40, 200))
    draw.rectangle((210, 0, 239, 99), fill=(30, 200, 220))
    draw.ellipse((95, 25, 145, 75), fill=(255, 255, 255))
    draw.rectangle((0, 0, 239, 4), fill=(255, 210, 63))
    draw.rectangle((0, 95, 239, 99), fill=(255, 210, 63))
    return image


def portrait():
    image = Image.new("RGB", (100, 150), (50, 60, 120))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, 99, 59), fill=(220, 40, 40))
    draw.rectangle((0, 90, 99, 149), fill=(40, 80, 220))
    draw.ellipse((30, 55, 70, 95), fill=(255, 255, 255))
    draw.rectangle((0, 0, 4, 149), fill=(255, 210, 63))
    draw.rectangle((95, 0, 99, 149), fill=(255, 210, 63))
    return image


def encode(image):
    out = io.BytesIO()
    image.save(out, format="JPEG", quality=50, progressive=False, optimize=False, subsampling=2)
    return out.getvalue()


def array(name, data):
    lines = [f"inline constexpr unsigned char {name}[] = {{"]
    for start in range(0, len(data), 16):
        lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in data[start:start + 16]) + ",")
    lines.append("};")
    return "\n".join(lines)


def main():
    wide_jpeg, portrait_jpeg = encode(wide()), encode(portrait())
    text = f"""// Généré par `generate-photo-samples.py` : ne pas modifier à la main. Deux JPEG baseline de mire, pour les références de la photo d'une question (US-FW-020 CA-9).
#ifndef PHOTO_SAMPLES_H
#define PHOTO_SAMPLES_H

namespace PhotoSamples
{{
// 240 × 100 : plus large que la fenêtre de la photo, les côtés sont rognés.
{array("Wide", wide_jpeg)}

// 100 × 150 : plus haute que la fenêtre de la photo, le haut et le bas sont rognés.
{array("Portrait", portrait_jpeg)}
}}

#endif
"""
    with open(sys.argv[1] if len(sys.argv) > 1 else "PhotoSamples.h", "w", encoding="utf-8", newline="\n") as file:
        file.write(text)


main()
