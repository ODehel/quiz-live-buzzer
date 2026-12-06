# Jalon — images et sons, sur le buzzer

> **Datation** : relevé du 2026-12-06, session `docs(specs): frame the images and sounds milestone on the buzzer` (décision #144), sur le cadrage d'Olivier du même jour (`grill-cadrage`, cinq questions). Firmware à `main` (`49eab03`, PR #196). Le hub `quiz-live-server` n'a pas été relu par cette session : ce que le firmware attend de lui est repris des US-FW-020 et 021 (lues à `ed6bd31`) et **à confirmer dans la session de cadrage du hub**. Rien n'est implémenté ni mesuré sur la dalle : les chiffres de flash et de PSRAM sont des **estimations**.
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit dans quel ordre livrer les images et les sons, avec quel budget, et quels CA de US-FW-020 et US-FW-021 sont visés. Il fait suite à [JALON-ambiance-de-partie.md](JALON-ambiance-de-partie.md). Décision : #144.

## 1. Objectif et ordre

Après l'ambiance visuelle (`start-05`, `rank-01`), le buzzer devient **audible**, puis **illustré**, sur le CrowPanel 5″ **Basic** (4 Mo de flash, table sans OTA de la décision #141). Trois lots, dans cet ordre :

| Lot | Contenu | Dépôts | CA visés |
|---|---|---|---|
| **A** | **Sons système** : le hub déclenche les huit sons d'événement, le buzzer les joue depuis la partition de données | hub, firmware | US-FW-021 CA-1 à CA-6, CA-8 à CA-11, CA-13 |
| **B** | **Photo avant une question** (`pre-01`) et écran « Écoute bien ! » (`pre-02`) : service des fichiers, `question_media`, envoi depuis Angular, décodage JPEG/PNG | hub, Angular, firmware | US-FW-020 en entier |
| **C** | **Jingles** et **son d'une question** : flux HTTP mp3, wav, ogg | hub, Angular, firmware | US-FW-021 CA-7 et CA-12 |

Le lot A est choisi d'abord parce que c'est le seul qui **n'exige aucun fichier servi par le hub** et qu'il mesure le haut-parleur et la lecture avant d'engager les photos.

**Hors jalon** : LVGL et les animations (à évaluer avec les CrowPanel Advanced), le classement final (`rank-03`), plusieurs buzzers, les boutons d'ambiance du maître dans Angular (`WAITING`, `SUSPENSE` : lot C ou jalon suivant), un volume réglé à distance.

## 2. Budget (estimations, non mesurées)

Base : application 2 031 616 o, flash à 71,2 % après la PR #195, soit **environ 585 Ko libres** ; partition `spiffs` 0x1E0000 = **1 920 Kio** (les 1 408 Kio supposés par US-FW-020 et 021 sont périmés) ; PSRAM 8 Mo d'après la fiche produit Elecrow (module N4R8, à confirmer au premier `ESP.getPsramSize()`), dont 768 Ko pour le tampon d'écran.

| Élément | Flash appli | Partition de données | PSRAM |
|---|---|---|---|
| Lecteur WAV maison + I²S + LittleFS (lot A) | +20 à 40 Ko | — | quelques Ko |
| Dix sons système, WAV 16 kHz mono 16 bits, 1,5 s | — | 469 Kio (24 %) ; 646 Kio à 22,05 kHz | — |
| Décodeurs JPEG et PNG de LovyanGFX (lot B) | +30 à 60 Ko | — | photo décodée 764×400 = 611 Ko, plus le fichier (100 à 300 Ko typique) |
| Vingt personnages PNG (US-FW-014) | — | 355 Kio (18 %) | 1,8 Mo si dix sont gardés en RGB565 |
| Lecteur mp3/ogg (lot C), ESP32-audioI2S | +150 à 350 Ko | — | 0,1 à 0,6 Mo |

Pire cas cumulé A+B+C : environ +440 Ko de flash sur 585, environ 4 Mo de PSRAM sur 8, 43 % de la partition de données avec les personnages. Cela **tient, sans place pour LVGL** : cohérent avec son report à l'Advanced. Le décodage d'une photo (0,2 à 0,5 s estimé) bloque la boucle WebSocket (US-FW-020 constat 4). Un fichier de 10 Mo (limite du hub) ne tient pas en mémoire : une limite de poids côté buzzer, ou un redimensionnement côté hub, est à trancher au cadrage du lot B.

**Matériel** (fiche Elecrow, schéma non lu) : amplificateur intégré, prise haut-parleur 2 broches ; I²S LRCLK 18, BCLK 42, DIN 17 sur le Basic. La fiche de l'Advanced donne BCLK en 0 : les broches audio sont **une constante de configuration**, pas du code en dur. Une fente microSD existe (SPI 10 à 13) : écartée pour ce jalon (broches non vérifiées, copie manuelle des fichiers).

## 3. Décisions (cadrage d'Olivier, 2026-12-06)

| # | Décision | Raison donnée |
|---|---|---|
| D1 | Ordre A (sons système), B (photo), C (jingles, son de question) | recommandation retenue : A ne demande aucun fichier au hub et mesure l'audio d'abord |
| D2 | **Lecteur WAV maison** pour le lot A ; ESP32-audioI2S (GPL-3.0, mp3/ogg) rouvert au lot C | dix WAV produits par nous : inutile de payer mp3, ogg et GPL ; analyse du WAV testable en natif |
| D3 | WAV **générés par un script versionné**, non commités ; gravure LittleFS (`uploadfs`) par le script de smoke | sans licence, reproductible ; remplaçables par de plus beaux sons sans toucher au code |
| D4 | Lot A = **hub et buzzer seulement** ; le hub déclenche les huit sons d'événement, `WAITING` et `SUSPENSE` sont joués par le buzzer si le hub les envoie, sans bouton Angular | l'essentiel de l'ambiance est dans les huit sons ; les boutons du maître rejoignent le lot B/C |
| D5 | **Volume = constante de configuration**, réglée à l'oreille au smoke ; broches I²S en constantes | on n'a jamais entendu ce haut-parleur ; réglage à distance rouvert si la soirée le demande |

## 4. Tranches du lot A

Hub d'abord pour l'émission (session de cadrage hub, puis `feat(websocket)`), mais les tranches firmware 1 et 2 **ne dépendent pas du hub** (faux hub) :

| # | Titre du commit | Contenu | Smoke test |
|---|---|---|---|
| F1 | `chore(scripts): generate the system sounds` | script Python déterministe → `data/<sound_id>.wav` (ignoré par git), test Python | non |
| F2 | `chore(sound): queue the system sound messages` | `sound_id` lu, file de quatre, ambiance coupée, Éliminé et liaison perdue (CA-1 à CA-6, CA-8, CA-9), lecteur factice ; code dormant | non |
| F3 | `feat(sound): play the system sounds on the speaker` | analyse du WAV, I²S, montage LittleFS, câblage, volume, faux hub à une touche par son (CA-10, CA-11, CA-13) | **oui**, haut-parleur branché requis |

Le scope `sound` est à ajouter au glossaire des noms de discussion (« Son »).

## 5. Points ouverts

- **Haut-parleur** : Olivier n'en a **pas** au 2026-12-06. F1 et F2 n'en ont pas besoin ; **F3 attend qu'il en ait un** (prise 2 broches de la carte : PH2.0 d'après la fiche du Basic, 1,25 mm d'après celle de l'Advanced, à vérifier avant l'achat). En attendant, le lot B (photo) peut passer devant F3 si Olivier le décide.
- **Montage LittleFS** sur `spiffs` et nom de la table : jamais vérifié sur la carte (US-FW-021 constat 3).
- **Lot B** : JPEG baseline seul, ou PNG aussi ; redimensionnement au hub ou plafond de poids au buzzer ; spike de mesure du décodage avant le `feat`.
- **Lot C** : licence GPL-3.0 d'ESP32-audioI2S à relire par Olivier ; lecteur à rouvrir avec l'Advanced (16 Mo).
- **Ordre de grandeur des estimations** : à remplacer par la flash lue dans le job `esp32-build` de chaque tranche.
