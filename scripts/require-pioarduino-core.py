"""Arrête la construction de l'Advance, avant la recompilation des bibliothèques, si PlatformIO Core n'a pas le SCons de la plateforme.

Script PlatformIO `extra_scripts` de type `pre:` (`boards/advance/platformio.ini`). `custom_sdkconfig` y recompile les
bibliothèques de l'ESP-IDF. Au début de cette recompilation, pioarduino 55.03.39 efface `tool-scons` si sa version n'est
pas la 4.8.1, alors que PlatformIO est en train de s'en servir : la construction échoue ensuite sur `No module named
'SCons.Tool.FortranCommon'`. PlatformIO Core 6.2 (d'origine ou de pioarduino) apporte SCons 4.11.1, le 6.1.19 de pioarduino
le 4.8.1 (décision #253).
"""
import sys
from pathlib import Path

from platformio.dependencies import get_core_dependencies

Import("env")  # noqa: F821  (fourni par SCons)

CORE = "https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.1.19.zip"

# Les bibliothèques recompilées, la plateforme relance la construction du jeu avec le Core de son propre environnement
# Python (`penv`, dans `core_dir`) : plus rien n'y est effacé.
core_dir = Path(env.subst("$PROJECT_CORE_DIR")).resolve()  # noqa: F821
is_the_child_build = Path(sys.prefix).resolve().is_relative_to(core_dir)

if not is_the_child_build and "scons-local-4.8.1" not in get_core_dependencies()["tool-scons"]:
    sys.exit(
        "L'Advance se construit avec le PlatformIO Core 6.1.19 de pioarduino, a installer dans un environnement Python a part : "
        f"pip install {CORE} (voir boards/advance/platformio.ini)."
    )
