"""Arrête la construction de l'Advance, avant la recompilation des bibliothèques, si PlatformIO Core n'est pas celui de pioarduino.

Script PlatformIO `extra_scripts` de type `pre:` (`boards/advance/platformio.ini`). `custom_sdkconfig` y recompile les
bibliothèques de l'ESP-IDF ; avec PlatformIO Core d'origine (6.2.0), la plateforme remplace `tool-scons` pendant cette
recompilation, et la construction échoue à la fin, après une demi-heure (`No module named 'SCons.Tool.FortranCommon'`,
constaté le 2026-12-23 ; décision #253). Le Core de pioarduino prend SCons au même endroit que la plateforme.
"""
import sys

from platformio.dependencies import get_core_dependencies

PIOARDUINO_CORE = "https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.2.2.zip"

if "pioarduino" not in get_core_dependencies()["tool-scons"]:
    sys.exit(
        "L'Advance se construit avec le PlatformIO Core de pioarduino, a installer dans un environnement Python a part : "
        f"pip install {PIOARDUINO_CORE} (voir boards/advance/platformio.ini)."
    )
