# Sonde du décalage de l'image sur la CrowPanel Advance

Firmware jetable (décision #250), pour la CrowPanel **Advance** 5.0 (V1.5) : en jeu, l'image s'y décale (dette « CrowPanel Advance : l'image se décale en jeu » de `DEBTS.md`). La sonde montre, sous
Wi-Fi, lequel de trois réglages garde l'image en place. Elle mesure et montre ; l'œil juge. Le firmware du jeu n'en est pas changé.

| Réglage | Pilote de la dalle | Fréquence | Arduino | Programme |
| --- | --- | --- | --- | --- |
| `direct16` | LovyanGFX 1.3.0, le DMA lit l'image en PSRAM (le jeu actuel) | 16 MHz | 2.0.17 | ici, env `esp32-advance-shift-probe` |
| `direct12` | le même | 12 MHz | 2.0.17 | le même programme, après son propre redémarrage |
| `bounce16` | pilote RGB de l'ESP-IDF, bounce buffer en SRAM | 16 MHz | 3.3.9 | [`tools/bounce-trial/`](../bounce-trial/README.md), projet à part |

```sh
pio run -e esp32-advance-shift-probe -t upload --upload-port COMx
```

Après la mesure, reflasher le firmware normal : `pio run -e esp32-advance -t upload --upload-port COMx`.

- `DirectProbe.cpp` : la sonde directe, à la place de `src/main.cpp`.
- `ShiftPassages.h` : le code de la carte commun aux deux programmes (allumage, passages).
- `ShiftPlan.h` : la logique pure (réglages, ordre, lignes), testée en natif par `test/test_shift_probe`.
- `../probe-common/` : ce qui est partagé avec la sonde du Basic (`tools/tearing-probe/`).

## Wi-Fi

La configuration enregistrée par le firmware normal dans `nvs` (espace `buzzer`, clé `configuration`) est relue, jamais écrite. Connexion : 30 s au plus. Une fois connectée, la sonde reçoit et jette les
datagrammes UDP du port **47474** (1 460 octets au plus chacun ; conseillé 1 400).

## Déroulé

Pour chaque réglage du programme, dans l'ordre :

1. Carte allumée comme dans le firmware normal (contrôleur 0x30, rétro-éclairage), puis `PROBE START <réglage> <fréquence>`.
2. Écran « Connexion au Wi-Fi », puis `PROBE WIFI <ip> rssi=<dBm>`, ou `PROBE ERROR WIFI <raison>` suivie de `PROBE DONE` (plus rien ensuite).
3. Quatre passages, chacun après sa pause : `S0 idle`, `S5 idle`, `S0 traffic`, `S5 traffic`.

Entre `direct16` et `direct12`, la sonde se redémarre seule (LovyanGFX 1.3.0 ne sait pas relancer sa dalle) : `PROBE START direct12 12000000` suit en 20 s au plus, l'adresse IP peut changer. Après le dernier
passage du dernier réglage : `PROBE DONE`, écran « Fin de la mesure ». Une mise sous tension, un appui sur RST ou un reset par DTR/RTS reprend au premier réglage.

| Passage | Écran pendant 10 s | Ce qui bouge |
| --- | --- | --- |
| **S0** image fixe | Un vrai écran de question, dessiné une fois : bandeau du haut (`quiz_buzzer_02`), en-tête « S0 · <réglage> · <palier> », quatre propositions | Rien : la sonde ne dessine plus. Tout mouvement est un décalage |
| **S5** chrono et clignotement | Un vote sur la case **B** et son chrono (20 à 0), en-tête « S5 · <réglage> · <palier> » | Toutes les 500 ms (20 actions) : le chrono, puis le cadre et l'étiquette de la case B. Rien d'autre |

Paliers : `idle` (« Wi-Fi au repos »), connecté sans flot ; `traffic` (« Wi-Fi + trafic »), le PC envoie environ 1 Mo/s vers `<ip>:47474`, **avant** l'octet de départ de `S0 traffic` et jusqu'après
`END S5 traffic`. Un décalage : tout l'écran, bandeau compris, glisse, se dédouble, ou montre des traits ou des blocs noirs.

## Pause

Écran « Pause », avec le réglage, le palier et le prochain passage. La sonde jette les octets reçus, écrit `PROBE WAIT …`, puis attend un octet quelconque sans limite de temps : envoyer `\n` **après** avoir lu
la ligne. La réception série est aussi la broche du bouton rouge (GPIO 44) : personne n'appuie sur le bouton pendant la mesure.

## Lignes du port série

115 200 bauds ; toute autre ligne s'ignore ; durées en µs. Ce contrat vaut pour les deux programmes.

```text
^PROBE START (direct16|direct12|bounce16) (\d+)$          16000000, 12000000, 16000000
^PROBE WIFI (\d+\.\d+\.\d+\.\d+) rssi=(-?\d+)$
^PROBE ERROR WIFI (no-config|no-connection)$
^PROBE ERROR PANEL$                                       bounce16 seulement : le pilote n'a pas démarré ; suivie de DONE
^PROBE WAIT (S0|S5) (idle|traffic)$
^PROBE BEGIN (S0|S5) (idle|traffic)$
^PROBE STEP S5 (idle|traffic) i=(\d+) us=(\d+)$           i de 1 à 20
^PROBE END S0 (idle|traffic) rx=(\d+)$
^PROBE END S5 (idle|traffic) n=(\d+) min=(\d+) max=(\d+) avg=(\d+) rx=(\d+)$   n=20
^PROBE DONE$
```

`rx` : octets UDP reçus depuis `BEGIN`. `avg` arrondie vers le bas. Aucune borne de durée : elle se rapporte, elle ne s'asserte pas.
