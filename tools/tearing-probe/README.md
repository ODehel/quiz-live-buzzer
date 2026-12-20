# Sonde du déchirement de l'écran au clignotement

Firmware jetable (décision #244), pour le CrowPanel 5" **Basic** : il mesure si l'écran se décale ou se dédouble (« déchirement ») selon ce qu'on écrit en PSRAM,
à trois fréquences de pixel. Il est retiré avec le correctif du déchirement (dette « Clignotement : l'écran entier se déchire à chaque phase » de `DEBTS.md`).

```sh
pio run -e esp32-tearing-probe -t upload
pio device monitor -e esp32-tearing-probe
```

Après la mesure, reflasher le firmware normal : `pio run -e esp32 -t upload`.

`TearingProbe.cpp` remplace `src/main.cpp` (exclu de l'env) et reprend `src/Lgfx.h` et `src/GfxScreen.h` sans les changer : seule la fréquence de pixel du bus est changée avant
`lcd.init()`. Ni Wi-Fi, ni hub, ni tactile, ni bouton : la sonde ne fait que dessiner, chronométrer et écrire sur le port série. Sa logique pure (ordre, fréquences, lignes) est
dans `ProbePlan.h`, testée en natif par `test/test_tearing_probe`.

## Déroulé

Pour chaque fréquence de pixel, dans l'ordre **15 MHz** (celle du Basic aujourd'hui), **12 MHz**, puis **10 MHz** :

1. La sonde démarre à cette fréquence et écrit `PROBE START <fréquence>`.
2. Pour chaque scénario, dans l'ordre S1, S2, S3 :
   - **Pause** : écran « Pause » (« Prochain : S2 · écriture PSRAM hors image · 15 MHz »), ligne `PROBE WAIT <S> <fréquence>`, puis la sonde **attend un octet** sur le port série
     (voir « Pause »).
   - **Scénario** : 10 s, une action toutes les 500 ms (20 actions), chacune chronométrée.
3. Après S3 : la sonde **redémarre d'elle-même** (`esp_restart()`) sur la fréquence suivante ; après S3 à 10 MHz, elle écrit `PROBE DONE`, affiche « Fin de la mesure » et ne fait plus rien.

Les trois scénarios, sur un écran de fond stable dont le haut ne bouge jamais :

| Scénario | Écran pendant les 10 s | Action toutes les 500 ms |
| --- | --- | --- |
| **S1** vrai clignotement | Un vote réel dessiné par `GfxScreen` : bandeau du haut (`quiz_buzzer_02`), en-tête « S1 · vrai clignotement · 15 MHz », quatre propositions, la zone D (en bas à droite) en évidence | `RedrawHighlightedZone` de la zone D, en alternant éteinte et allumée (la 1re action éteint, la 20e rallume) : exactement le redessin du clignotement en partie |
| **S2** écriture PSRAM hors image | Écran de la sonde : bandeau or fixe en haut, « S2 · écriture PSRAM hors image », la fréquence, une grille blanche en bas | 768 000 octets (une image entière) copiés d'un tampon en PSRAM dans un autre ; la dalle n'est pas touchée |
| **S3** envoi plein écran | Le même écran de la sonde (« S3 · envoi plein écran »), dessiné une fois dans un sprite de 800 × 480 en 16 bits en PSRAM | Le sprite entier envoyé à la dalle (`pushSprite`), comme la PR #308 ; le contenu envoyé est identique à celui affiché |

À regarder sur la vidéo : le bandeau du haut et la grille du bas. Un décalage ou un dédoublement de tout l'écran pendant un scénario est le déchirement ; en S1, seule la zone D
doit changer.

## Pause

Avant chaque scénario, la sonde jette les octets déjà reçus, écrit `PROBE WAIT <S> <fréquence>`, puis attend sans limite de temps **un octet quelconque** sur le port série
(conseillé : une fin de ligne `\n`). Dès qu'il arrive, elle attend 50 ms, jette tout ce qui est arrivé entre-temps (le reste d'une ligne comme `O\r\n`) et lance le scénario.

Pour le script : envoyer l'octet **après** avoir lu la ligne `PROBE WAIT` (un octet envoyé avant est jeté) ; le contenu de l'octet n'est pas lu. Le script pose ses questions O/N
quand il veut, avant d'envoyer l'octet : la sonde l'attend sur l'écran « Pause ». La question sur S3 d'une fréquence arrive alors que la sonde a déjà redémarré et attend
sur `PROBE WAIT S1 <fréquence suivante>` : les lignes arrivées entre-temps restent dans le tampon du port, à lire ensuite.

## Lignes du port série

115 200 bauds. Chaque ligne de la sonde commence par `PROBE ` ; champs séparés par une espace ; fin de ligne `\r\n` (`Serial.println`). Toute autre ligne (sortie du ROM au
démarrage et au redémarrage, journaux du framework) est à ignorer. `<S>` vaut `S1`, `S2` ou `S3` ; `<fréquence>` est en Hz (`15000000`, `12000000`, `10000000`) ; les durées
sont en microsecondes, entières.

| Ligne | Quand |
| --- | --- |
| `PROBE START <fréquence>` | Au démarrage, une fois par fréquence |
| `PROBE WAIT <S> <fréquence>` | Avant chaque scénario : la sonde attend un octet |
| `PROBE BEGIN <S> <fréquence>` | Début du scénario (l'octet est reçu) |
| `PROBE STEP <S> <fréquence> i=<n> us=<durée>` | Après chaque action, `n` de 1 à 20, `durée` = durée de l'action seule |
| `PROBE END <S> <fréquence> n=<nombre> min=<durée> max=<durée> avg=<durée>` | Fin du scénario : nombre d'actions (20), plus courte, plus longue, moyenne arrondie vers le bas |
| `PROBE ERROR <S> <fréquence> no-psram` | À la place de `BEGIN` … `END` si la PSRAM manque pour S2 ou S3 ; la sonde passe à la pause suivante |
| `PROBE DONE` | Après S3 à 10 MHz : fin de la mesure, plus aucune ligne |

Expressions régulières (une par ligne, ancrées) :

```text
^PROBE START (\d+)$
^PROBE WAIT (S[1-3]) (\d+)$
^PROBE BEGIN (S[1-3]) (\d+)$
^PROBE STEP (S[1-3]) (\d+) i=(\d+) us=(\d+)$
^PROBE END (S[1-3]) (\d+) n=(\d+) min=(\d+) max=(\d+) avg=(\d+)$
^PROBE ERROR (S[1-3]) (\d+) (\S+)$
^PROBE DONE$
```

Exemple (une fréquence, durées inventées pour l'illustration) :

```text
PROBE START 15000000
PROBE WAIT S1 15000000
PROBE BEGIN S1 15000000
PROBE STEP S1 15000000 i=1 us=41234
…
PROBE STEP S1 15000000 i=20 us=40987
PROBE END S1 15000000 n=20 min=40102 max=41234 avg=40655
PROBE WAIT S2 15000000
…
PROBE END S3 15000000 n=20 min=… max=… avg=…
PROBE START 12000000
PROBE WAIT S1 12000000
…
PROBE END S3 10000000 n=20 min=… max=… avg=…
PROBE DONE
```

## Cadence et redémarrages

- Les actions d'un scénario partent à 500 ms, 1 000 ms, … 10 000 ms après `BEGIN` (`vTaskDelayUntil`) ; une action de plus de 500 ms décale les suivantes.
- La fréquence suivante est gardée dans la mémoire RTC à travers `esp_restart()`, avec une marque. Une mise sous tension, un appui sur RST, une ouverture du port qui
  réinitialise la carte (DTR/RTS) ou un plantage font **repartir de 15 MHz** (nouvelle ligne `PROBE START 15000000`). Le script ouvre donc le port avant d'allumer la carte, ou
  demande un appui sur RST s'il n'a pas vu `PROBE START 15000000`.
- Une mesure complète dure environ 9 × 10,5 s, plus les pauses.
