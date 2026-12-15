# Rendu des écrans en PNG sur un PC

Dessine les écrans du buzzer en images de 800 × 480 sans la carte (décision #214). `src/GfxScreen.h`, le code qui dessine sur la dalle, est utilisé tel quel :
il reçoit un `lgfx::LGFX_Device` posé sur une dalle en mémoire (`MemoryPanel.h`, même base que la dalle RGB de l'ESP32-S3 : `Panel_FrameBufferBase`, RVB 565).
`main.cpp` dessine un écran par type de `ScreenModel` (et ses variantes : verdicts de rapidité, attentes D3 et D4…) avec des textes de partie plausibles, puis
écrit un PNG par écran (encodeur PNG de LovyanGFX).

## Lancer

Linux ou WSL seulement (LovyanGFX ne compile pour un PC qu'avec `LGFX_LINUX_FB`, qui n'existe pas sous Windows) :

```sh
pio run -e screen-render
.pio/build/screen-render/program screens
```

Les PNG sont écrits dans `screens/` (créé au besoin) ; le programme rend 1 si un PNG n'a pas pu être écrit.

En CI, le job `screen-render` fait la même chose et publie les PNG dans l'artefact `buzzer-screens` du run (onglet *Summary* du run GitHub Actions).
Il échoue si l'un des PNG attendus manque ou est vide.

## Limites

- **Rendu de LovyanGFX, pas de la dalle** : couleurs en RVB 565 comme sur le buzzer, mais ni le rétro-éclairage, ni le gamma, ni le timing de la dalle RGB. Un défaut qui ne vient que du matériel ne se voit pas ici.
- **Pas de comparaison** à des images de référence : les PNG sont à regarder à l'œil. Les figer est une session suivante.
- **Écrans figés** : un seul état par image, ni clignotement (`RedrawHighlightedZone`, `RedrawBanner`), ni redessin du seul bandeau de coupure (`bannerOnly`).
- **Données saisies à la main** : les modèles sont construits ici, pas par `ScreenPresenter` à partir de messages du hub. Les libellés fixes sont recopiés de `DisplayState` ; s'ils changent là-bas, cette galerie ne suit pas.
- **Windows** : l'env ne se construit pas ; passer par WSL ou par l'artefact de la CI.
- **Avertissements** : le dossier `tools/` n'est pas dans la liste blanche de `scripts/compiler-warnings.py` (`-Wall -Wextra -Werror`) : les en-têtes de LovyanGFX pour Linux lèvent `-Wunused-parameter`. Le code de l'outil compile sans avertissement avec `-Wall -Wextra -Wno-unused-parameter`.
