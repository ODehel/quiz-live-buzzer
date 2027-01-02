# Jalon — images et sons, sur le buzzer

> **Datation** : relevé du 2026-12-06, session `docs(specs): frame the images and sounds milestone on the buzzer` (décision #144), sur le cadrage d'Olivier du même jour (`grill-cadrage`, six questions). Firmware à `main` (`49eab03`, PR #196). Le hub `quiz-live-server` n'a pas été relu par cette session : ce que le firmware attend de lui est repris des US-FW-020 et 021 (lues à `ed6bd31`) et **à confirmer dans la session de cadrage du hub**. Rien n'est implémenté ni mesuré sur la dalle : les chiffres sont des **estimations**, et la carte cible (CrowPanel Advance 5.0) n'est **pas encore entre les mains d'Olivier**.
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit dans quel ordre livrer les images et les sons, avec quel budget, et quels CA de US-FW-020 et US-FW-021 sont visés. Il fait suite à [JALON-ambiance-de-partie.md](JALON-ambiance-de-partie.md). Décision : #144 ; le lot C est aligné sur le WAV seul par la décision #152 (2026-12-10, hub relu à `345778c`).

## 1. Objectif, cible et ordre

Après l'ambiance visuelle (`start-05`, `rank-01`), le buzzer devient **audible**, puis **illustré**. Choix d'Olivier du 2026-12-06 : on spécifie **directement pour le CrowPanel Advance 5.0** (IPS 800×480, **16 Mo de flash**, PSRAM OPI, haut-parleur et micro intégrés), qu'il compte acheter. Le **Basic** (4 Mo, table sans OTA de la décision #141) reste sur l'environnement actuel, sans médias.

**Tranche 0, prérequis de tout le jalon** : un environnement de build pour l'Advanced (écran IPS et son pilote, tactile, table de partitions de 16 Mo, broches audio). L'env `esp32-advance` existe (décisions #190 à #201, #249), dans son propre projet `boards/advance/`, sous Arduino 3.3.9 (décision #251) ; reste la table de 16 Mo. Cartes reçues le 2026-12-22 (V1.5).

Trois lots, dans cet ordre :

| Lot | Contenu | Dépôts | CA visés |
|---|---|---|---|
| **A** | **Sons système** : le hub déclenche les huit sons d'événement, le buzzer les joue depuis la partition de données | hub, firmware | US-FW-021 CA-1 à CA-6, CA-8 à CA-11, CA-13 |
| **B** | **Photo avant une question** (`pre-01`) et écran « Écoute bien ! » (`pre-02`) : service des fichiers, `question_media`, envoi depuis Angular, décodage JPEG/PNG | hub, Angular, firmware | US-FW-020 en entier |
| **C** | **Jingles** et **son d'une question** : fichier WAV servi par le hub, lu en flux HTTP par le lecteur WAV maison étendu (D7 ; sous-formats : US-FW-021 CA-12, décision #152) | hub, Angular, firmware | US-FW-021 CA-7 et CA-12 |

Le lot A est choisi d'abord parce que c'est le seul qui **n'exige aucun fichier servi par le hub** et qu'il mesure le haut-parleur et la lecture avant d'engager les photos.

**Hors jalon** : LVGL et les animations (à évaluer sur l'Advanced, après ce jalon), le classement final (`rank-03`), plusieurs buzzers, le micro et le buzzer de la carte, les boutons d'ambiance du maître dans Angular (`WAITING`, `SUSPENSE` : lot B ou C), un volume réglé à distance, la lecture des sons depuis la carte microSD.

## 2. Budget (estimations, non mesurées)

**Advance 5.0** (fiche Elecrow) : flash **16 Mo** (réglage « 16MB (128Mb) »), PSRAM **OPI** (taille non indiquée, 8 Mo probables, à lire au premier `ESP.getPsramSize()`), table fournie « Huge APP » 3 Mo sans OTA plus 1 Mo de données : **nous la remplaçons** par une table à nous (tranche 0). La flash n'est plus la contrainte : le budget se juge sur la **PSRAM** et sur le **temps de décodage**.

| Élément | Flash appli | Partition de données | PSRAM |
|---|---|---|---|
| Lecteur WAV maison + I²S + LittleFS (lot A) | +20 à 40 Ko | — | quelques Ko |
| Dix sons système, WAV 16 kHz mono 16 bits, 1,5 s | — | 469 Kio ; 646 Kio à 22,05 kHz | — |
| Décodeurs JPEG et PNG de LovyanGFX (lot B) | +30 à 60 Ko | — | photo décodée 764×400 = 611 Ko, plus le fichier (100 à 300 Ko typique) |
| Vingt personnages PNG (US-FW-014) | — | 355 Kio | 1,8 Mo si dix sont gardés en RGB565 |
| Flux WAV (lot C) : lecteur maison étendu au flux HTTP (D7) | quelques Ko | — | tampon de flux de quelques Ko |

Pire cas cumulé : environ 4 Mo de PSRAM sur 8 (tampon d'écran compris), quelques Mo de données : **tient largement**. Le décodage d'une photo (0,2 à 0,5 s estimé) bloque la boucle WebSocket (US-FW-020 constat 4). Un fichier de 10 Mo (limite du hub) ne tient pas en mémoire : une limite de poids côté buzzer, ou un redimensionnement côté hub, est à trancher au cadrage du lot B.

**Matériel** (fiche Elecrow, schéma non lu) : haut-parleur sur un connecteur **PH2.0 2 broches**, amplificateur intégré, I²S **LRCLK 6, BCLK 5, DIN 4** ; micro I²S (IO2, IO19, IO20), buzzer (IO8) et batterie hors jalon. La fente **microSD partage les broches 4, 5 et 6 avec le haut-parleur** : les deux sont **exclusifs**, d'où des sons en flash, pas sur carte. Les broches audio sont **des constantes de configuration par carte** (le Basic : LRCLK 18, BCLK 42, DIN 17). La fiche a plusieurs versions de carte (rétroéclairage et buzzer déplacés en v1.1) : celles d'Olivier sont des V1.5 (décision #249).

## 3. Décisions (cadrage d'Olivier, 2026-12-06)

| # | Décision | Raison donnée |
|---|---|---|
| D1 | Ordre A (sons système), B (photo), C (jingles, son de question) | recommandation retenue : A ne demande aucun fichier au hub et mesure l'audio d'abord |
| D2 | **Lecteur WAV maison** pour le lot A ; ESP32-audioI2S (GPL-3.0, mp3/ogg) rouvert au lot C. Reconfirmé après le passage à l'Advanced : la flash n'est plus l'argument, la simplicité et la GPL le restent. *Pour le lot C : remplacé par D7 (la bibliothèque est abandonnée par D7)* | dix WAV produits par nous : mp3 et ogg ne se paient qu'au premier jingle ; analyse du WAV testable en natif |
| D3 | WAV **générés par un script versionné**, non commités ; gravure LittleFS (`uploadfs`) par le script de smoke | sans licence, reproductible ; remplaçables par de plus beaux sons sans toucher au code |
| D4 | Lot A = **hub et buzzer seulement** ; le hub déclenche les huit sons d'événement, `WAITING` et `SUSPENSE` sont joués par le buzzer si le hub les envoie, sans bouton Angular | l'essentiel de l'ambiance est dans les huit sons |
| D5 | **Volume = constante de configuration**, réglée à l'oreille au smoke ; broches I²S en constantes par carte | on n'a jamais entendu ce haut-parleur |
| D7 | **JPEG et WAV seulement** : lot B = décodeur JPEG, lot C = flux WAV avec le lecteur maison ; mp3, ogg, PNG et ESP32-audioI2S abandonnés (sauf nouveau besoin) | le hub n'accepte que jpeg et wav (PR #332 du hub) ; moins de code et plus de GPL |
| D6 | **Cible = CrowPanel Advance 5.0** ; tranche 0 = son environnement de build ; le Basic ne reçoit pas les médias | demande d'Olivier : « partons directement sur les specs de l'Advanced » |

## 4. Tranches

Hub d'abord pour l'émission (session de cadrage hub, puis `feat(websocket)`), mais les tranches firmware F1 et F2 **ne dépendent ni du hub ni de la carte** (faux hub, retiré depuis par la décision #283, et lecteur factice) :

| # | Titre du commit | Contenu | Smoke test |
|---|---|---|---|
| F0 | `chore(rendering): add the CrowPanel Advanced build environment` | env PlatformIO de l'Advanced, table de 16 Mo (OTA à rouvrir : #141 ne vaut que pour le Basic), configuration LovyanGFX du pilote IPS, tactile, broches par carte ; le Basic ne bouge pas | **oui**, carte reçue requise |
| F1 | `chore(scripts): generate the system sounds` | script Python déterministe → `data/<sound_id>.wav` (ignoré par git), test Python | non |
| F2 | `chore(sound): queue the system sound messages` | `sound_id` lu, file de quatre, ambiance coupée, Éliminé et liaison perdue (CA-1 à CA-6, CA-8, CA-9), lecteur factice ; code dormant ; **fait : décision #148** | non |
| F2b | `chore(sound): queue the sound of a question` | `question_media` lu (US-FW-020 CA-1, sans écran), l'`url` d'un son de question mise dans la même file, muette sur un buzzer armé, coupée à la perte de liaison (US-FW-021 CA-7, et CA-3 à CA-6, CA-8 pour cet élément), port `PlayUrl` sans adaptateur ; code dormant, avance sur le lot C ; **fait : décision #151** | non |
| F3 | `feat(sound): play the system sounds on the speaker` | analyse du WAV, I²S, montage LittleFS, câblage, volume, faux hub à une touche par son (CA-10, CA-11, CA-13) ; **fait : décision #254** (le WAV, l'I²S et le volume l'étaient par #177 à #184 et #253 ; reste à constater au smoke) | **oui**, carte et haut-parleur requis |
| C1 | `feat(sound): play the hub's jingles on the speaker` | le son d'une `url` (jingle, son d'une question) du hub au haut-parleur de l'Advance (US-FW-021 CA-7, CA-12, CA-13) ; passé **avant F3** (choix d'Olivier du 2026-12-23) : le code était écrit, il restait à le brancher ; **fait : décision #253** | **oui**, sur l'Advance |

Le scope `sound` (« Son ») est ajouté au glossaire des noms de discussion (décision #148). Les lots B et C sont à cadrer après F3 (mesures réelles).

## 5. Points ouverts

- **Carte et haut-parleur** : Olivier n'a ni l'Advanced ni haut-parleur au 2026-12-06. F0 et F3 attendent la carte ; l'Advanced porte déjà un connecteur PH2.0 2 broches : un haut-parleur 8 Ω, 1 W environ avec ce connecteur (puissance de l'ampli non publiée, à vérifier).
- **Porter le firmware** : pilote d'écran de l'Advanced (ST7262, noté dans la mémoire du projet, non lu sur la fiche), broches RGB, version de la carte, `board_build.arduino.memory_type` : tout est à lire à la réception.
- **Table de 16 Mo** : taille de la partition de données, OTA ou non, montage LittleFS : jamais vérifiés sur la carte (US-FW-021 constat 3).
- **Hub (PR #332 du dépôt hub, fusionnée le même jour)** : ordre sons système, puis upload et `question_media`, puis jingles ; l'upload est limité à **jpeg et wav** (pas de conversion, pas de mp3 ni d'ogg) ; le buzzer récupère le fichier par un `GET` HTTP **avec son jeton** ; taille, résolution et débit wav à fixer (budget mémoire du buzzer). Conséquence pour le firmware, **confirmée par Olivier le 2026-12-06 (D7)** : le lot B n'a besoin que du décodeur **JPEG** (pas de PNG) et le lot C d'un **flux WAV**, donc du lecteur WAV maison étendu au flux HTTP : ESP32-audioI2S et sa GPL ne sont plus nécessaires, et le lot C n'attend plus l'Advanced côté hub.
- **Lot B** : JPEG baseline seul (le hub n'accepte que jpeg) ; redimensionnement au hub ou plafond de poids au buzzer ; spike de mesure du décodage avant le `feat`.
- **Lot C** : le hub ne sert que du WAV (hub PR #332 pour l'envoi, PR #340 pour les jingles, relu à `345778c` le 2026-12-10) : plus de bibliothèque tierce ni de GPL, le lecteur maison est étendu au flux. Sous-formats acceptés (PCM 16 bits, mono ou stéréo, 8 à 48 kHz), jeton du `GET` et lecture en flux : US-FW-021 CA-12 (décision #152).
- **Angular** : le cadrage Angular du même jour (PR #144 du dépôt Angular) prévoit un panneau de sons dans `Play` avec les sons système **et les jingles**. Côté buzzer, le **lot A ne lit que les sons système** (WAV PCM 16 bits mono 16 kHz, préchargés) ; un jingle (WAV) n'est joué qu'au **lot C**. Le hub émet `play_sound_url` depuis sa PR #340 : le buzzer met son `url` dans la file du son d'une question, en code dormant (décision #158, US-FW-021 constat 13 soldé) ; il reste muet, sans changer d'écran, jusqu'au lecteur réel du lot C.
- **Estimations** à remplacer par les mesures réelles de F0 et F3.
