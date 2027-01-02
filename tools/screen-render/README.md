# Rendu des écrans en PNG sur un PC

Dessine les écrans du buzzer en images de 800 × 480 sans la carte (décision #214). `src/GfxScreen.h`, le code qui dessine sur la dalle, est utilisé tel quel :
il reçoit un `lgfx::LGFX_Device` posé sur une dalle en mémoire (`MemoryPanel.h`, même base que la dalle RGB de l'ESP32-S3 : `Panel_FrameBufferBase`, RVB 565).
`main.cpp` dessine un écran par type de `ScreenModel` (et ses variantes : verdicts de rapidité, attentes D3 et D4, chaque contenu atténué sous la coupure…) avec des textes de partie plausibles, puis
écrit un PNG par écran (encodeur PNG de LovyanGFX).

## Lancer

Linux ou WSL seulement (LovyanGFX ne compile pour un PC qu'avec `LGFX_LINUX_FB`, qui n'existe pas sous Windows) :

```sh
pip install --only-binary :all: -r scripts/requirements-generate-reaction-images.txt
python3 scripts/generate-reaction-images.py reactions
pio run -e screen-render
.pio/build/screen-render/program screens reactions
```

Le second dossier est celui des images du personnage (US-FW-014 CA-11), les mêmes que sur la carte. Les PNG sont écrits dans `screens/` (créé au besoin) ; le programme rend 1 si un PNG n'a pas pu être écrit, si une réaction n'a pas pu être dessinée ou si une image coupée ou altérée n'a pas été refusée.

En CI, le job `screen-render` fait la même chose, compare les PNG aux références et les publie dans l'artefact `buzzer-screens` du run
(onglet *Summary* du run GitHub Actions), que la comparaison passe ou non.

## Comparer aux références

`references/` contient un PNG validé à l'œil par écran (décision #217). `scripts/compare-screens.py` (Pillow) compare chaque rendu à sa référence
au pixel exact, images décodées (pas les octets du fichier), sans tolérance :

```sh
pip install --only-binary :all: -r scripts/requirements-compare-screens.txt
python3 scripts/compare-screens.py screens --diffs screens-diff
```

Un dossier de rendus absent ou sans PNG est refusé (code 1, aucune référence touchée, `--update` compris). Échecs, chacun nommé par l'écran : une référence sans rendu, un rendu sans référence, une taille différente, un PNG illisible ou vide,
ou des pixels différents (le nombre est imprimé par écran). Pour chaque écran aux pixels différents, `screens-diff/` reçoit
`<écran>-render.png`, `<écran>-reference.png` et `<écran>-diff.png` (la référence assombrie, les pixels différents en rouge).
En CI, ce dossier est publié dans l'artefact `buzzer-screens-differences` quand le job échoue.

## Mettre à jour les références

Un changement voulu du dessin fait échouer la comparaison : c'est attendu. Pour l'accepter :

1. Regarder les images de différences (artefact `buzzer-screens-differences` de la CI, ou `screens-diff/` en local) et les rendus.
2. Rendre les écrans avec le programme de l'env `screen-render` (jamais un autre outil), puis recopier les rendus dans les références :

   ```sh
   pio run -e screen-render
   .pio/build/screen-render/program screens reactions
   python3 scripts/compare-screens.py screens --update
   ```

   `--update` recopie chaque rendu dont les pixels diffèrent de sa référence (une référence identique au pixel près n'est pas réécrite,
   même si l'encodage du PNG diffère), ajoute les références des nouveaux écrans et supprime celles des écrans retirés du programme ;
   il imprime une ligne par changement.
3. Indexer les références changées fichier par fichier, dans le commit qui change le dessin : la PR montre l'avant et l'après.

Sans Linux ni WSL : télécharger l'artefact `buzzer-screens` du run de la PR dans un dossier, puis
`python3 scripts/compare-screens.py <dossier> --update`.

## Vérifier les redessins partiels : le clignotement, le chrono et le vote

Les références montrent `Display` (phase allumée) et, pour les écrans qui clignotent (`mcq-highlighted`, `mcq-answer-received`, `mcq-result`, `mcq-result-correct`, `speed-your-turn`, `speed-result-validated`), la phase éteinte redessinée par-dessus (`<écran>-off`, décision #225). `redraw-check.cpp` (env `screen-redraw-check`) prouve en pixels le redessin partiel de US-FW-016 CA-8 : `RedrawHighlightedZone` et `RedrawBanner`
ne changent aucun pixel hors de leur région (la cellule de la zone et la bande de 18 px au-dessus, où déborde l'étiquette « Ton choix » ; ou le bandeau de 800 × 60 px), la phase éteinte change bien la zone ou le bandeau, la phase allumée redonne exactement l'écran affiché,
la phase éteinte d'un vote est l'écran où rien n'est choisi, le résultat garde la marque du joueur sur sa zone voisine ou à côté, et les bandeaux qui ne clignotent pas (« X a buzzé », « Raté », « Question terminée ») ne bougent pas. Un échec est nommé par scénario.

Au vote, il prouve plus : la dalle en mémoire compte les écritures de chaque pixel (`MemoryDevice::TakeWriteCounts`), et un changement de phase n'en **écrit** aucun hors du cadre de 6 px (coins de 19 px compris) et de la place de l'étiquette,
même de sa propre couleur (décision #248). Le résultat, dont toute la carte change, n'est tenu qu'à sa région.

Il prouve aussi le vote lui-même, de la question à l'accusé (décision #252), avec le vrai `RetainingScreen` devant `GfxScreen` : à chaque pas l'écran est au pixel près l'écran complet, l'appui n'écrit que la marque du choix
(cadre et étiquette), l'accusé la marque et l'en-tête à gauche du chrono, ou l'en-tête seul sans appui préalable, que la marque soit allumée ou éteinte quand il arrive.

Il prouve de même le redessin du chrono de l'en-tête (US-FW-011 CA-15, `RedrawCountdown`) : à chaque valeur de 0 à 60 s, le chrono reste dans sa région (118 × 45 px, x 672 à 790, y 68 à 113) ; d'une seconde à l'autre, rien ne change hors d'elle et
l'écran redessiné est au pixel près l'écran complet de la nouvelle valeur. Sous la carte B choisie, dont l'étiquette passe devant le chrono, une suite de secondes et de phases donne à chaque pas l'écran complet de la seconde et de la phase courantes : ni chrono périmé, ni étiquette effacée. Il en fait autant pour le chrono de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-3, CA-16, décision #258) : même région, de 0 à 60 s, et son redessin d'une seconde à l'autre donne l'écran complet. `overflow-check` tient en outre le nom de « X a buzzé » à gauche de l'anneau du temps (x 0 à 672).

```sh
pio run -e screen-redraw-check
.pio/build/screen-redraw-check/program
```

## Vérifier que les textes extrêmes restent dans leur zone

`overflow-check.cpp` (env `screen-overflow-check`) prouve en pixels qu'un texte aux bornes du hub (titre de 250 caractères, proposition, réponse et nom de 40) ne sort pas de sa zone de contenu.
Pour chaque écran, il dessine le même écran avec un texte court (« Oui »), puis avec le texte extrême (« W » et « ¼ » les plus larges, un seul mot, des mots qui ne tiennent pas deux par ligne, des lignes d'une lettre) :
tout pixel qui change doit tomber dans la zone prévue pour ce texte (la zone de texte moins la marge de 10 px, une carte, la colonne du nom d'une ligne ou d'une marche, la colonne de gauche du bandeau du haut).
Les cartes de proposition sont jugées sur leurs cadres : la pastille des quatre cartes suit le texte le plus long. Un second contrôle (`CheckChoiceTag`) compte l'encre que l'étiquette « Ton choix » recouvre : aucune proposition vraisemblable, et une borne sur le pied de l'en-tête.
Les zones sont écrites en pixels (spec) et non lues dans le code qui dessine, sinon un décalage de ce code déplacerait aussi la zone jugée.

```sh
pio run -e screen-overflow-check
.pio/build/screen-overflow-check/program
```

Aucun cas n'est exclu : un texte que la zone ne peut pas contenir est coupé par « … » (US-FW-008 CA-7), et tout pixel hors de la zone fait échouer le programme.
Un texte réaliste et les textes extrêmes qui tiennent échouent, eux, au premier pixel hors zone.

## Limites

- **Rendu de LovyanGFX, pas de la dalle** : couleurs en RVB 565 comme sur le buzzer, mais ni le rétro-éclairage, ni le gamma, ni le timing de la dalle RGB. Un défaut qui ne vient que du matériel ne se voit pas ici.
- **Références validées à l'œil, une fois** : la comparaison prouve que rien n'a bougé depuis la référence, pas que la référence est juste.
  Les 25 premières références sont les rendus de `main` au 2026-12-15, tels quels, défauts connus compris (symbole des ondes, traits épais : voir DEBTS.md) ; les 7 `connection-lost-*` ajoutés le 2026-12-16 (décision #223) sont validés à l'œil de même, ainsi que `question-title-cut` (titre coupé par « … », décision #224).
  Les variantes vivantes ajoutées le 2026-12-16 (`ranking-without-buzzer-row`, `podium-one-player`, `podium-two-players`, `mcq-result-correct`, `mcq-result-no-proposal`) le sont de même, ainsi que les six phases éteintes `*-off` du 2026-12-16 (décision #225),
  et les trois écrans de configuration D6 du 2026-12-17 (`configuration`, `configuration-321-bytes`, `configuration-without-card`, décision #233). Total : 25 + 7 + 1 + 5 + 6 + 3 = 47 références ; `mcq-highlighted`, `mcq-answer-received`, `mcq-result` et `mcq-result-correct` (avec leurs `-off`) sont redessinés le 2026-12-19 (cadre et étiquette du joueur, décision #241), avec quatre nouvelles : `mcq-highlighted-bottom-colour-10` (et son `-off`), `mcq-highlighted-without-colour`, `mcq-result-unanswered` : 54 références ; et les huit `mcq-countdown*` du 2026-12-21 (le chrono de l'en-tête, décision #247) : 62 références.  Puis `question-sound-listen` et `connection-lost-question-sound` du 2026-12-24 (l'écran « Écoute bien ! », décision #256) : 64 références. Puis `question-image-wait`, `question-photo-wide` et `question-photo-portrait` du 2026-12-24 (l'attente et la photo d'une question, décision #257) : 67 références ; les deux photos sont des JPEG de mire (`PhotoSamples.h`, généré par `generate-photo-samples.py` avec Pillow) décodés pour de bon par LovyanGFX.
  Les trois écrans D6 sont retirés le 2026-12-26 avec la page au téléphone (US-FW-024 CA-10, décision #262) ; `pairing`, l'écran d'appairage (CA-8), est ajouté et validé à l'œil.
  Les sept références du chrono de la rapidité du 2026-12-25 (décision #258 : `speed-opening-countdown`, `-urgent`, `-zero`, `speed-buzz-sent-countdown`, `speed-someone-buzzed-countdown`, `-urgent`, `-long-name`) sont validées à l'œil de même.
  Les deux `game-intro-player-name*` du 2026-12-30 (le nom du joueur derrière la pastille du compte, entier puis coupé, décision #268) le sont aussi : 76 références. Puis `podium-buzzer-row` et `connection-lost-podium-buzzer-row` du 2026-12-31 (la ligne d'un buzzer à égalité au-delà de la 3e place, sous le podium, vive puis atténuée) : 78 références. Puis `ranking-missing-character` du 2027-01-02 (un émoji dans un nom, rendu « ? » dans le bandeau et au classement, décision #280) : 79 références. Puis les dix `reaction-*` du 2027-01-02 (les réactions du personnage masculin, décision #293) : 89 références. Puis les dix `reaction-*-f` du même jour (le personnage féminin, décision #294) : 99 références.
- **Même compilateur que la CI pour mettre à jour** : le rendu est déterministe au pixel pour un build donné ; un autre compilateur ou d'autres
  options pourraient en théorie déplacer un pixel (non observé : un rendu par g++ 13 en `-O1`, hors PlatformIO, a les mêmes pixels que les références).
- **Écrans figés** : un seul état par image. Les écrans qui clignotent ont leur phase éteinte (`*-off`), mais la suite du clignotement dans le temps n'a pas d'image.
- **Données saisies à la main** : les modèles sont construits ici, pas par `ScreenPresenter` à partir de messages du hub. Les libellés fixes sont recopiés de `DisplayState` ; s'ils changent là-bas, cette galerie ne suit pas.
- **Windows** : l'env ne se construit pas ; passer par WSL ou par l'artefact de la CI.
- **Avertissements** : le dossier `tools/` n'est pas dans la liste blanche de `scripts/compiler-warnings.py` (`-Wall -Wextra -Werror`) : les en-têtes de LovyanGFX pour Linux lèvent `-Wunused-parameter`. Le code de l'outil compile sans avertissement avec `-Wall -Wextra -Wno-unused-parameter`.
