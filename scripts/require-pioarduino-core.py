"""Impose le PlatformIO Core 6.1.19 de pioarduino à la construction de l'Advance, avant la recompilation des bibliothèques.

Script PlatformIO `extra_scripts` de type `pre:` (`boards/advance/platformio.ini`). `custom_sdkconfig` y recompile les
bibliothèques de l'ESP-IDF, et la plateforme pioarduino 55.03.39 efface alors `tool-scons` si sa version n'est pas la 4.8.1,
pendant que PlatformIO s'en sert : la construction échoue sur `No module named 'SCons.Tool.FortranCommon'`. PlatformIO
Core 6.2, d'origine ou de pioarduino, apporte SCons 4.11.1 ; le 6.1.19 de pioarduino, le 4.8.1 (décision #253).

Deux Core construisent : celui de la commande, puis, bibliothèques recompilées, celui de l'environnement Python de la
plateforme (`penv`), qu'elle installe dans sa dernière version. Le premier est vérifié ici, le second remplacé.
"""
import subprocess
import sys
from pathlib import Path

from platformio import __version__
from platformio.dependencies import get_core_dependencies

Import("env")  # noqa: F821  (fourni par SCons)

VERSION = "6.1.19"
READ_VERSION = "import platformio; print(platformio.__version__)"

# La version seule ne suffit pas : le PlatformIO d'origine a aussi une 6.1.19.
if __version__ != VERSION or "pioarduino" not in get_core_dependencies()["tool-scons"]:
    sys.exit(
        f"L'Advance se construit avec le PlatformIO Core {VERSION} de pioarduino, a installer dans un environnement Python a part : "
        f"pip install pioarduino=={VERSION} (voir boards/advance/platformio.ini)."
    )

# `$PYTHONEXE` est encore le Python de la commande à ce stade : le chemin de `penv` est celui de `penv_setup.py`.
on_windows = sys.platform == "win32"
scripts_dir = Path(env.subst("$PROJECT_CORE_DIR")) / "penv" / ("Scripts" if on_windows else "bin")  # noqa: F821
suffix = ".exe" if on_windows else ""
penv_python = scripts_dir / f"python{suffix}"
installed = subprocess.run([str(penv_python), "-c", READ_VERSION], capture_output=True, text=True, check=True).stdout.strip()
if installed != VERSION:
    uv = scripts_dir / f"uv{suffix}"
    subprocess.run([str(uv), "pip", "install", f"--python={penv_python}", f"pioarduino=={VERSION}"], check=True)
