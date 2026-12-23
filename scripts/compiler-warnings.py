"""Active -Wall -Wextra -Werror sur notre code seulement (src/, lib/, test/), pas sur les tiers.
Sur les envs du firmware (esp32, esp32-advance), refuse aussi toute trame de pile de plus de 2 048 octets dans ce même code.

Script PlatformIO `extra_scripts` de type `pre:` (déclaré dans platformio.ini, section [env]) : il doit
tourner avant que PlatformIO collecte les sources. Un `-Werror` dans `build_flags` atteindrait aussi les
bibliothèques tierces (`.pio/libdeps/`) et le framework, que PlatformIO compile avec les mêmes flags ;
`build_src_flags` ne couvre que `src/`, alors que `lib/` est compilé comme des bibliothèques.

Le premier dossier du chemin du fichier source, relatif à la racine du dépôt, est comparé à la liste
blanche de nos dossiers. La racine du dépôt est le parent de `src_dir` : le projet de `boards/advance/`
(décision #251) lit `../../src`, hors de son propre dossier ; tout le reste (`.pio/libdeps/`, framework hors du projet) est inchangé.
Le chemin est recalculé ici : `node.srcnode().get_path()`, sur lequel le motif de `AddBuildMiddleware`
est comparé, est absolu sous PlatformIO 6.2.0 (constaté en CI, run 46144333770).
"""
import os

Import("env")  # noqa: F821  (fourni par SCons)

OUR_FOLDERS = ("src", "lib", "test")
# Le framework Arduino exempte ces classes (-Wno-error=<classe>, -Wno-<classe>) dans CFLAGS/CXXFLAGS : on les
# force après lui (le dernier flag gagne en GCC ; SCons place $CCFLAGS après $CXXFLAGS et $CFLAGS).
CLASSES_EXEMPTED_BY_THE_FRAMEWORK = [
    "-Werror=unused-variable",
    "-Werror=unused-function",
    "-Werror=unused-but-set-variable",
    "-Werror=deprecated-declarations",
    "-Werror=uninitialized",
    "-Werror=maybe-uninitialized",
    "-Werror=array-bounds",
    "-Werror=extra",
    "-Wsign-compare",
    "-Wmissing-field-initializers",
]
# -Wunused-parameter n'est pas forcé : sur esp32, les en-têtes de LovyanGFX inclus par src/main.cpp (non -isystem)
# en déclenchent 33 ; le -Wno-unused-parameter du framework reste donc, -Wextra ne le réactive pas. Natif : actif.
WARNING_FLAGS = ["-Wall", "-Wextra", "-Werror"] + CLASSES_EXEMPTED_BY_THE_FRAMEWORK
# firmware seulement (Basic et Advance) : la pile de loopTask fait 8 192 octets, une trame de plus de 2 Ko en prendrait le quart
# (décision #154). En natif (-O0, 64 bits), les trames sont plus grosses et la pile n'est pas celle du buzzer.
FIRMWARE_STACK_FRAME_FLAGS = ["-Werror=frame-larger-than=2048"]
STACK_FRAME_FLAGS = {"esp32": FIRMWARE_STACK_FRAME_FLAGS, "esp32-advance": FIRMWARE_STACK_FRAME_FLAGS}


def is_our_source(env, node):
    try:
        relative_path = os.path.relpath(node.srcnode().abspath, os.path.dirname(env.subst("$PROJECT_SRC_DIR")))
    except ValueError:
        # Windows : fichier et projet sur deux lecteurs (framework sous %USERPROFILE%) : pas à nous.
        return False
    return relative_path.split(os.sep)[0] in OUR_FOLDERS


def with_warnings_as_errors(env, node):
    if not is_our_source(env, node):
        return node
    return env.Object(node, CCFLAGS=env["CCFLAGS"] + WARNING_FLAGS + STACK_FRAME_FLAGS.get(env["PIOENV"], []))


env.AddBuildMiddleware(with_warnings_as_errors)  # noqa: F821
