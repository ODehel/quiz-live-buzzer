# Spike — polices et formes lissées, sur le buzzer

> **Datation** : relevé du 2026-12-06, session `docs(specs): frame the smooth fonts spike on the buzzer` (décision #138), sur le choix d'Olivier du même jour (spike « A + B » sur le CrowPanel 5″ Basic, avant les tranches firmware du jalon « ambiance de partie »). Firmware à `main` (`381b874`).
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit ce que le spike évalue, sur quel écran, avec quelles mesures, et à quelle condition on le généralise ou on l'abandonne. Aucune mesure n'est faite ici : les chiffres ci-dessous sont des **estimations ou des relevés de la CI**, marqués comme tels.

## 1. Pourquoi

Les bords des textes et des formes sont crénelés. Cause relevée dans le code : les polices Oswald 30, 38 et 48 px sont des `lgfx::GFXfont` en 1 bit par pixel (`src/fonts/README.md`), et `GfxScreen` dessine avec `fillCircle`, `fillRoundRect` et `fillTriangle`, sans lissage. Le tampon d'image est déjà en PSRAM (dessin direct, pas de sprite) : la PSRAM n'est pas ce qui sépare le buzzer des démos LVGL.

## 2. Ce que le spike évalue

| | Option | Ce que ça donne | Écarté ou non |
|---|---|---|---|
| **A** | Polices VLW lissées (`loadFont(array)`) | Texte lissé (niveaux de gris) | Évaluée |
| **B** | `fillSmoothCircle`, `fillSmoothRoundRect` (LovyanGFX 1.3.0) | Disques, cartes et pastilles lissés | Évaluée |
| C | Sprite plein écran en PSRAM (+768 Ko) | N'adoucit rien en soi | Écartée |
| D | LVGL (+300 à 500 Ko, réécriture de `GfxScreen`) | Tout lisse, animations | Écartée pour l'instant (à reconsidérer après le spike, avec l'Advanced, ou pour de vraies animations) |

Hors périmètre : `fillTriangle` et l'arc (aucune version lissée dans LovyanGFX 1.3.0 ; la couronne du podium et les symboles restent crénelés), les autres écrans, le CrowPanel Advanced, Barlow (S8).

## 3. Écran pilote et jeu de glyphes

- **Écran pilote** (proposé, à challenger) : la question à choix multiples, `qcm-02-choices` (US-FW-011). Il porte à la fois du texte Oswald 30 et 38 px, des cartes (`fillRoundRect`) et des pastilles (`fillCircle`) : A et B se jugent sur le même écran.
- **Jeu de glyphes réduit** (pour contenir la flash) : ASCII `0x20`–`0x7E`, les lettres accentuées du français (`àâäçéèêëîïôöùûüÿ`, leurs capitales, `œ`, `Œ`), `’`, `…`, `«`, `»`, `€`. Le Latin-1 complet n'est pas évalué.
- **Tailles** : 30 et 38 px d'abord ; 48 px seulement si la mesure de flash le permet.

## 4. Mesures à prendre

| Mesure | Avant | Après | Comment |
|---|---|---|---|
| Flash de l'env `esp32` | 1 092 389 octets, 83,3 % de 1 310 720 (relevé CI, PR #184) ; ~83,5 % cité au cadrage | job `esp32-build` de la PR du spike | La CI affiche la mesure, sans budget |
| Surcoût des polices VLW | — | octets des tableaux | **Estimation non mesurée** : environ +200 Ko pour le jeu réduit, +400 Ko pour le Latin-1 complet |
| Temps de dessin de l'écran pilote | `micros()` autour du dessin | idem | Trace série ; le dessin lissé relit la PSRAM pour les bords, plus lent |
| Largeurs | `FontMetrics` des GFXfont | avances lues dans les VLW | Fixtures natives sur les chaînes des smokes de géométrie ; écart toléré : à fixer avant la tranche 3 |
| RAM et PSRAM | CI | CI | Lecture seule |

**Marge de flash** : 218 331 octets. Un surcoût de 200 Ko la consomme presque entière, alors que le lecteur de son (US-FW-021) et un éventuel logo doivent aussi y entrer.

## 5. Partition

`default.csv` donne 1 310 720 octets à l'application (deux emplacements OTA). Le code ne contient aucune mise à jour OTA (`ArduinoOTA`, `esp_ota`, `HTTPUpdate` : aucune occurrence dans `src/` et `lib/`) : une table à application unique d'environ 2 Mo tient sur les 4 Mo du Basic. **À vérifier** avant tout changement : la procédure de flashage d'Olivier (le changement de table s'applique par un flashage complet) et les partitions `nvs`, `spiffs` utilisées. **Critère** : si le surcoût mesuré dépasse la marge, la décision de partition est tranchée avant de poursuivre ; elle n'est jamais prise en passant dans une PR de rendu.

## 6. Tranches proposées (une PR chacune, ordre à challenger)

| # | Titre | Pourquoi ce préfixe | Smoke |
|---|---|---|---|
| 1 | `docs(specs): frame the smooth fonts spike on the buzzer` | ce document | non |
| 2 | `feat(rendering): smooth the cards and badges of the question choices` | B : comportement visible à l'écran, aucune flash ; pas de lecteur de métriques | oui, à l'œil |
| 3 | `chore(rendering): measure smooth fonts on the question choices screen` | A : code gardé derrière un drapeau de build tant que la décision n'est pas prise, donc dormant en production | oui, à l'œil et mesures |
| 4 | `docs(specs): decide the smooth fonts after the spike` | généraliser, réduire ou abandonner, au vu des mesures | non |

Tranche 2 avant 3 : B ne coûte pas de flash et se juge tout de suite ; A demande le lecteur de métriques VLW et la décision de partition.

## 7. Smoke à l'œil (tranches 2 et 3)

Script hors dépôt, questions guidées d'après ce document (emplacement exact de chaque forme), sans photos obligatoires. Comparer côte à côte, sur la dalle, l'ancien et le nouveau rendu de l'écran pilote : bords des cartes et pastilles (B), bords des lettres à 30 et 38 px (A), absence de frange ou de découpe de glyphe, absence de régression de la géométrie 800 × 480 (cotes des smokes de géométrie inchangées à une frange de 1 px près).

## 8. Conditions d'abandon ou de report

- Le surcoût de flash n'entre pas, même sans OTA : report à l'Advanced (16 Mo).
- Le temps de dessin de l'écran pilote devient visible (retard perçu à l'appui) : mesure à l'appui, décision d'Olivier.
- L'écart de largeurs casse la mise en page des smokes de géométrie : le lecteur de métriques VLW doit les reproduire avant d'aller plus loin.

## 9. Points à challenger

1. L'écran pilote (QCM) plutôt qu'un écran plus simple (D4, `start-05`).
2. B avant A, alors qu'Olivier a nommé « A + B » (l'ordre est le mien).
3. Le jeu de glyphes réduit : il refuse tout caractère hors liste jusqu'à la décision.
4. La partition sans OTA : à confirmer avec la procédure de flashage.
5. Les chiffres de flash du surcoût restent des estimations jusqu'à la tranche 3.

## 10. Résultat et décision (tranche 4, décision #141)

> Relevé du 2026-12-06 (PR #191, #192, #193 fusionnées ; smoke de #193 joué par Olivier sur le Basic).

| Mesure | Avant | Après | Lecture |
|---|---|---|---|
| Formes lissées (B, #192) | 1 096 449 o | 1 096 945 o (+496 o, 83,7 %) | Gain visible (8/8 et 25/25 « oui »), sans flash |
| Polices VLW 30/38/48 (A, #193) | 1 095 717 o | 1 294 085 o (+198 368 o, 98,7 % de 1 310 720) | Marge 16 635 o : tient, sans place pour le son |
| Temps de dessin de l'écran des propositions (médiane, 12 mesures) | 83,6 ms | 104,1 ms | Rapport 1,25, aucun retard perçu à l'appui |
| Rendu à l'œil (15 observations) | | | 15/15 « oui » ; `ñ ß` blancs comme prévu |
| Glyphes | 233 (GFXfont) | 133 (VLW) | `“ ” – — ñ ß ¿` manquants |

**Conditions d'abandon (§8)** : aucune n'est atteinte. La flash tient sans changer de partition, mais seulement à 98,7 % ; le temps de dessin n'est pas visible ; les largeurs sont identiques par construction.

**Décision** : généraliser A sur le Basic, avec les 233 glyphes du CDC et une table de partition sans OTA d'environ 2 Mo (détail : décision #141, P1 à P6). Les écarts à lever dans la tranche de code `feat(rendering): show smooth quiz fonts on every screen` :

1. Jeu complet de glyphes aux trois tailles, surcoût de flash à mesurer (estimation +90 Ko).
2. Table de partition : lecture des usages de `nvs` et de `spiffs`, puis choix de la table, procédure de flashage complet pour Olivier.
3. Défaut dans `esp32` : retrait du drapeau `SMOOTH_FONTS`, ou conservation d'un repli GFXfont si `loadFont` échoue (déjà en place).
4. Smoke à l'œil sur les écrans qui portent le plus de texte (QCM, rapidité, résultat, classement) et trace du temps de dessin.

**Hors décision** : l'Advanced (16 Mo, IPS) garde sa propre évaluation (dette « Géométrie fine et polices lissées »).
