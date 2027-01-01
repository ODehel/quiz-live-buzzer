# Jalon — ambiance de partie, sur le buzzer

> **Depuis la décision #264 (2026-12-28)**, le mode Éliminé n'existe plus : les mentions « sauf Éliminé » ci-dessous sont de l'histoire.

> **Datation** : relevé du 2026-12-06, session `docs(specs): frame the game ambiance milestone on the buzzer` (décision #137), sur le cadrage d'Olivier du même jour (`grill-cadrage`, sept questions, puis six décisions D1 à D6 pour le firmware). Firmware à `main` (`6ff051f`) ; hub `quiz-live-server` à `main` (`7295620`), **lecture seule** : `src/websocket/ws-route.ts` (table des traitements : aucun `trigger_intermediate_ranking`), `src/games/default-game-pilot.ts`, US-010, US-014 ; le hub est cadré dans sa propre session. Rien n'est implémenté ni constaté par cette session : documentation seule. Le réel fait foi : re-confronter le code avant chaque tranche.
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit quels CA des US-FW sont visés, lesquels restent repoussés, ce que le firmware attend du hub et dans quel ordre livrer les tranches. Il fait suite à [JALON-ecrans-des-maquettes.md](JALON-ecrans-des-maquettes.md) (jalon 3, terminé). Décision : #137 (`docs/decisions/DECISIONS.md`).

## 1. Objectif

Après le jalon 3 (la palette et les formes des écrans joignables avec le hub actuel), le buzzer rend les **deux écrans que le hub n'émet pas encore** et qui donnent l'ambiance « jeu télé » d'une soirée : la **présentation de la partie** (`start-05`, D5, message `game_started`) et le **classement intermédiaire** (`rank-01`, message `intermediate_ranking`). Un seul buzzer physique (Olivier n'a qu'un CrowPanel 5″ Basic). Le jalon est transverse (hub, Angular, firmware) : ce document est la part **firmware**.

**Hors jalon** (décidé le 2026-12-06) : `game_end` et `rank-03` (**lot B**, suite naturelle du jalon), `question_media` et les écrans `pre-*` (**lot C**, après un CrowPanel Advanced : flash de 16 Mo et décision de format), **plusieurs vrais buzzers** (identité, adresse du hub configurable, US-FW-022 : un deuxième CrowPanel), le classement intermédiaire **automatique**, la géométrie fine (évaluation sur un CrowPanel Advanced) et les polices lissées (spike sur le Basic cadré par [SPIKE-polices-et-formes-lissees.md](SPIKE-polices-et-formes-lissees.md), décision #138, hors jalon, avant ses tranches 2 et 3), les capsules, le chrono, les réactions, les animations, `rank-01b` et `rank-01c`.

**Constats qui cadrent le périmètre** (relevés au 2026-12-06) :

- **Le hub n'émet ni `game_started` ni `intermediate_ranking`** : `ws-route.ts` ne câble pas `trigger_intermediate_ranking` dans sa table de traitements (`trigger_title`, `trigger_choices`, `trigger_correction`, `trigger_next_question`, `validate_answer`, `invalidate_answer`, `answer`, `buzz`), et `POST /start` ne diffuse rien aux buzzers (US-010 CA-61, repoussé par la décision hub #162). Aucune occurrence de `game_started` ni `intermediate_ranking` dans `src/` du hub, hors tests de fixtures.
- **Le firmware n'a ni l'un ni l'autre** : `ScreenPresenter` ne produit un écran propre que pour `auth_success` (D4), `game_resumed` (D3) et `game_completed` (podium) ; un type inconnu donne `ScreenUnchanged` ; `HubMessageDispatcher` n'aiguille ni `game_started` ni `intermediate_ranking` ; `HubMessage` ne porte ni `quiz_name`, ni `question_count` ; `RankingLine` n'a ni `participantOrder` ni `buzzerUsername`. Aucune occurrence dans `lib/`, `src/`, `scripts/` ; un seul test nomme `intermediate_ranking` (`ScreenPresenterGameCompletedTest.AMessageOfAnotherTypeCarryingARankingDoesNotPresentThePodium`).
- **Aucune minuterie d'écran** : le firmware n'a que des horloges de session (login, jeton). Les deux écrans sont donc tenus par le maître (D5 de la décision).
- **Flash** : l'env `esp32` occupait environ 83,5 % après la tranche 5 du jalon 3 (CI) : de la marge pour du texte et des listes, aucun asset à embarquer.
- **Les maquettes** `start-05-game-intro.html` et `rank-01-interim.html` portent un bloc de spec « à définir » (message, effets) : **elles ne sont pas touchées** (cadrage hors dépôt ou session dédiée) ; cette spec et la décision #137 font foi pour le firmware.

## 2. Décisions du jalon

| # | Décision | Specs modifiées |
|---|---|---|
| #137 | Cadrage du 2026-12-06 (périmètre, six décisions d'Olivier D1 à D6, « sans minuteur », constats reportés d'office, dettes). **D1** : `rank-01` = trois lignes dans le style de la maquette (cercle or, argent, orange, rang du hub, nom, score) plus la ligne du buzzer s'il est hors podium ; ce **n'est pas** le podium de US-FW-018 ; la liste de sept lignes de US-FW-017 est abandonnée ; l'en-tête peut rouvrir #123 (§5). **D2** : chaque ligne du `ranking` porte `buzzer_username` (`null` sans siège) ; le firmware le compare à l'`username` d'`auth_success` ; message identique pour tous (US-014 CA-12). **D3** : la ligne du buzzer hors podium est « Ne · nom · N pts », sans temps ; aucune ligne de plus ni marque s'il est sur le podium. **D4** : `start-05` en texte sur le fond violet comme D4, nom du quiz blanc 48 px, « N questions » lavande 38 px, sans anneau ni capsule, aucune géométrie neuve. **D5** : `start-05` tenu par le maître jusqu'à la première question, sans minuteur ; `rank-01` sans minuteur ; classement sur action du maître, optionnel entre deux questions ; `game_started` n'enchaîne pas seul sur la première question. **D6** : `player_count` retiré de `game_started` (nom du quiz et nombre de questions seulement) | US-FW-017 (réécrite), US-FW-018 (constat 1, périmètre), US-FW-019 (CA-2, CA-3, CA-5, CA-8, constats) ; `README.md` ; jalons 1, 2, 3 (mentions « hors jalon ») ; `DEBTS.md` |

Décisions gardées : #5 (état armé lu avant l'aiguillage), #31 (« provisoire » à l'écran, « intermédiaire » dans le message), #37 (la durée d'un écran est celle du maître du jeu), #118 Q1, #123 (en-tête du podium centré en 30 px sans trait : **rouverte si Olivier choisit autre chose pour `rank-01`**, §5 point 1), #128 (palette), #130 (teintes estompées), #134 et #135 (D4, D3 et leur atténuation à la coupure : le modèle de D5), #100 (`game_end` repoussé).

## 3. Ce que le hub émettra vers un buzzer, et ce que le firmware en fera

« Hub » : `7295620`, **aucun des deux messages n'est émis**. « Firmware » : `lib/` et `src/GfxScreen.h` à `6ff051f`.

| Message ou événement | Maquette | Rendu actuel | Cible (tranche) |
|---|---|---|---|
| `game_started` {quiz_name, question_count}, au `POST /start` (contrat attendu, §6) | `start-05` (D5) | aucun : `ScreenUnchanged`, le buzzer reste sur D4 (« En attente du maître du jeu ») | nom du quiz blanc 48 px, « N questions » lavande 38 px sur le fond violet, sans anneau ni capsule ; tenu par le maître ; le buzzer repasse Inerte (2) |
| `intermediate_ranking` {ranking:[{rank, participant_name, participant_order, cumulative_score, total_time_ms, **buzzer_username**}]}, à la demande du maître (contrat attendu, §6) | `rank-01` | aucun : `ScreenUnchanged` | en-tête « Classement provisoire », trois lignes (cercle or, argent, orange, rang du hub, nom, score), plus la ligne du buzzer s'il est hors podium ; ignoré par un buzzer armé (3) |
| première question après D5 (`question_title` QCM, `question_open` rapidité) | `qcm-01`, `speed-01` | écran de la question | **remplace** D5 (aucun nouveau comportement : constat 1) |
| perte de liaison pendant D5 ou `rank-01` | `fail-01` | (le modèle retenu est atténué pour tout écran déjà géré) | écran retenu et atténué sous le bandeau de coupure (US-FW-015) ; branches à ajouter dans `RetainingScreen` et `GfxScreen::DrawDimmed` (2, 3) |

## 4. CA des US-FW : visés et repoussés

| US-FW | CA visés par le jalon | Repoussés ou hors jalon |
|---|---|---|
| 017 classement intermédiaire | CA-1 à CA-10 (réécrits le 2026-12-06) : lecture avec `buzzer_username`, trois lignes, ligne du buzzer, armé ignoré, sortie, cas limites, dessin, coupure | temps total, capsules, `rank-01b`, `rank-01c`, points et rang du bandeau (constats 7 et 8) |
| 018 classement final | aucun CA modifié : le constat 1 est mis à jour (le podium reste distinct de `rank-01`, aucune marque d'identité sur `game_completed`) | CA-8, CA-10 (`game_end`, lot B), « Tu es Ne sur N » |
| 019 attente du maître | CA-2, CA-3, CA-4, CA-5, CA-6, CA-7, CA-8 pour D5 (CA-2, CA-3, CA-5, CA-8 réécrits le 2026-12-06 : sans `player_count`, D4 du texte de `start-05`) | capsules, « Quiz #08 », thème, nom du participant (constats 2 à 4) |
| 015 coupure | CA-2, CA-11 : ce que la coupure atténue de D5 et du classement (`DimmedScreen` : deux contenus de plus, le huitième `gameIntro` et le neuvième `ranking`, dette « sept contenus ») | CA-5 (réaction) |

## 5. Points de rendu à confirmer (relevés à la rédaction, aucun n'est tranché au-delà de D1 à D6)

1. **En-tête de `rank-01` et décision #123** : #123 a tranché le seul podium (« Classement final » centré en 30 px, sans trait) et notait que US-FW-017 CA-7 centrait « Classement provisoire ». La maquette `rank-01` a aussi un en-tête centré (`.bar.single`). US-FW-017 CA-2 **étend #123 par défaut** (centré, 30 px, sur `#4a27d6`, sans trait). Si Olivier veut l'en-tête à gauche en 38 px comme ceux de la question (#118 Q1), #123 est rouverte et la place sous l'en-tête et le trait sont à trancher.
2. **« Ne » de D3** : la ligne du buzzer est rendue avec le rang du hub en nombre dans le cercle (la maquette n'a pas d'ordinal) ; l'écart avec les trois lignes est celui des lignes, sans « … ».
3. **Ce que la maquette `rank-01` donne et que D1 ne reprend pas** : le temps (D3), la ligne blanche `.me`, le rang et les points du bandeau, les trois variantes `rank-01b` et `rank-01c`. Ce qu'elle donne et que D1 reprend : le cercle or, argent et orange (`#ffd23f`, `#d9dcec`, `#ff9a2e`), le fond de ligne translucide aux coins arrondis, le rang du hub, le nom à gauche, le score en or à droite, l'en-tête centré, les cotes de `mockup.css` à 8 px l'unité (US-FW-017, géométrie).

## 6. Contrat attendu du hub (rappel pour la session de cadrage du hub)

Le hub est cadré dans sa propre session (tranches hub du cadrage : `docs(specs)`, `PATCH /games/:id`, test de sync après `DELETE`, `game_started`, `intermediate_ranking`). Ce que le firmware attend, **à confirmer ou contredire par cette session** :

- **`game_started`** : `{ "type": "game_started", "quiz_name": "…", "question_count": N }` ; diffusé à **tous les buzzers connectés** au `POST /api/v1/games/:id/start` (US-010 CA-59), **après** l'assignation des buzzers (CA-65 à CA-67) ; **`player_count` n'existe pas** (D6) ; il **n'enchaîne pas** sur la première question : le maître la lance par un bouton Angular « Lancer la première question » (`trigger_title` ou son équivalent). Non tranché côté hub : le passage à `OPEN` par `PUT` ou `PATCH` du statut (US-010 CA-23, CA-36, CA-42) assigne-t-il les buzzers et émet-il le message ? US-010 CA-61 (repoussé par la décision hub #162) est à rouvrir. D5 n'est pas rejoué à un buzzer qui se connecte après le démarrage (`game_resumed` ne le porte pas).
- **`intermediate_ranking`** : le contenu de US-014 CA-3 (`ranking[]` de `{ rank, participant_name, participant_order, cumulative_score, total_time_ms }`, **tous** les participants, rangs du hub, ex æquo 1, 1, 3 : CA-6 et décision hub #136), **plus `buzzer_username`** (texte, ou `null` pour un participant sans siège) sur **chaque ligne** ; **identique pour tous** les buzzers et Angular (CA-12) ; accepté avant toute question (scores et temps à 0 : CA-5), **refusé hors partie active** (`PENDING`, `COMPLETED`, `IN_ERROR` : CA-4) ; déclenché par `trigger_intermediate_ranking` du maître (**à câbler** dans `ws-route.ts`), diffusé en parallèle d'une question en cours sans interrompre le workflow (CA-2, CA-13). `buzzer_username` est celui exposé par `POST /start` (US-010 CA-68) et par `buzz_locked`.
- **Inchangés** : `game_completed` (ne portait pas `buzzer_username` dans ce jalon ; le hub l'y ajoute le 2027-01-01, PR #465 du hub), `game_resumed`, `auth_success` (`username` du compte, US-009 CA-6).

## 7. Tranches ordonnées

Une ligne par tranche, une PR chacune, dans cet ordre. Les tranches 2 et 3 **dépendent de la définition du contrat côté hub** (les messages sont testés en natif sur des trames construites à la main ; le **smoke** passe par le faux hub, `scripts/fake-hub.ps1`, tant que les tranches 4 et 5 du hub ne sont pas livrées). Le script de smoke est hors dépôt (précédent PR #176 et décision #136).

| # | Titre de commit | Type | Écrans | CA visés | Préalable | Smoke |
|---|---|---|---|---|---|---|
| 1 | `docs(specs): frame the game ambiance milestone on the buzzer` | docs | — | ce document, décision #137 | — | non |
| 2 | `feat(rendering): show the game start like the mockup` | feat | `start-05` | US-FW-019 CA-2 à CA-8 (D5) ; US-FW-015 CA-2 (D5 atténué à la coupure) | 1 ; contrat de `game_started` défini côté hub | oui |
| 3 | `feat(rendering): show the intermediate ranking like the mockup` | feat | `rank-01` | US-FW-017 CA-1 à CA-10 ; US-FW-015 CA-2 (classement atténué) | 1 ; contrat de `intermediate_ranking` avec `buzzer_username` défini côté hub | oui |

**Ce que porte chaque tranche** (précisions de rédaction ; chaque tranche re-confronte le code) :

- **Tranche 2** (**faite le 2026-12-06**, décision #143 : `GameIntroScreen` au lieu d'un modèle à deux segments de couleur ; D5 testé en natif, dessin non compilé pour l'`esp32` ici ni constaté sur la dalle, smoke à faire) : `HubMessage` lit `quiz_name` et `question_count` ; `MessageDeserializer`, `ScreenPresenter` (un modèle d'écran de texte à deux segments de couleur sur le fond violet), `DisplayState` (le libellé « N questions »), `HubMessageDispatcher` et `BuzzerBehavior` (`game_started` remet le buzzer Inerte, dans tous les modes sauf Éliminé, même inexploitable : constat 5), `RetainingScreen` et `GfxScreen::DrawDimmed` (D5 estompé), `GfxScreen::Show` (dessin). Faux hub : une touche `game_started`. Mesures de « N questions » à 38 px et du nom de 40 « W » à 48 px.
- **Tranche 3** (**faite le 2026-12-06**, décision #147 : `RankingScreen` et `RankingLayout` ; les cotes de `mockup.css` tiennent sur les avances d'Oswald 30 px, aucune corrigée ; dessin non compilé pour l'`esp32` ni constaté sur la dalle, smoke à faire) : `RankingLine` gagne `buzzerUsername` ; `ScreenPresenter` produit un modèle de liste (trois lignes et la ligne du buzzer) qui dépend de l'`username` retenu de la dernière `auth_success` ; `LcdRenderer` lit l'état armé pour ce type (ignoré si armé) ; un `RankingLayout` testé en natif sur le modèle de `PodiumLayout` ; `RetainingScreen` et `GfxScreen::DrawDimmed` ; `GfxScreen` (dessin). Faux hub : une touche `intermediate_ranking` avec et sans `buzzer_username`.
- **Constats d'office**, tous consignés dans US-FW-017 et US-FW-019, listés en §8, à challenger en revue.

## 8. Constats reportés d'office (hors partie jouée, comportement écrit tel quel)

1. **Sortie de `start-05`** : le premier message qui produit un écran la remplace (`question_title` en QCM, `question_open` en rapidité). Sans bouton du maître, D5 reste.
2. **Sortie de `rank-01`** : idem, le prochain message qui produit un écran (une question, un autre classement, `game_completed`, `auth_success`).
3. **Perte de liaison pendant D5 ou `rank-01`** : l'écran est retenu et atténué sous le bandeau de coupure (US-FW-015) ; les branches sont à ajouter dans `RetainingScreen` et `GfxScreen` au code (tranches 2 et 3).
4. **Reconnexion** : `auth_success` donne D4, puis `game_resumed` donne D3 ; **D5 et `rank-01` ne sont pas rejoués** : un buzzer connecté après `POST /start` ne voit jamais D5.
5. **`game_started`** est rendu dans tous les modes **sauf Éliminé** et remet le buzzer **Inerte** (US-FW-019 CA-4) ; un message inexploitable **désarme quand même** (le répartiteur lit le type seul : vérifié le 2026-12-06 et figé pour `game_completed`).
6. **`intermediate_ranking`** reçu par un buzzer **armé** : ignoré (US-FW-017 CA-5) ; reçu par un buzzer **Inerte**, y compris après sa réponse, après son buzz ou invalidé : **remplace l'écran** (US-FW-017 CA-2, constat 3).
7. **Bandeau du haut** : nom seul ; les capsules, `rank-01b` (« Tu es en tête ! ») et `rank-01c` ne sont pas faits (remplacés par D1).
8. **Ex æquo** : rangs du hub repris sans recalcul (1, 1, 3). Moins de trois participants : autant de lignes que de participants. Plafond hub : dix.
9. **Buzzer sans siège ou absent de la liste** : trois lignes seules.
10. **Éliminé** : silence total, rien reçu (US-FW-006 CA-9).
11. **Noms longs** tronqués par « … » selon les largeurs réelles (US-FW-018 CA-3, US-FW-008 CA-1).
12. **Smoke futur** : touches `game_started` (`p`, `r`, `s`, faites le 2026-12-06) et `intermediate_ranking` (`t` à `z`, faites le 2026-12-06 avec la tranche 3) au faux hub (`scripts/fake-hub.ps1`).
13. **Temps total** : non affiché.

## 9. Dettes nommées par le jalon

Voir `DEBTS.md` : « Écrans maquettés pilotés par des messages non émis » (réduite à `rank-03` et `pre-*` ; `start-05` et `rank-01` visés par ce jalon) ; « Fin de partie : `game_end` et « Merci d’avoir joué ! » repoussés » (lot B) ; « Photo et son avant la question maquettés sans message ni report » (lot C : `question_media`, médias Angular US-016 et US-ANG-003 CA-33 à CA-39, après un CrowPanel Advanced) ; « Un seul vrai buzzer pour les smoke » (plusieurs buzzers, identité, adresse du hub configurable, US-FW-022 : un deuxième CrowPanel) ; « Classement intermédiaire automatique » (après chaque question ou toutes les N : un maître qui oublie le bouton) ; « Écrans des maquettes : S8 (police Barlow) » et « Géométrie fine et polices lissées : évaluation sur un CrowPanel Advanced » ; et les entrées « Classement intermédiaire : preuves manquantes… », « Attente du maître du jeu… : preuves manquantes… », « Nom du participant absent du protocole » (soldée depuis, décision #268), « Bandeau : points, rang et batterie sans source » (mises à jour).

## 10. Lot

| # | Titre | CA visés | Smoke |
|---|---|---|---|
| 1 | `docs(specs): frame the game ambiance milestone on the buzzer` | ce document | non |
| 2 | `feat(rendering): show the game start like the mockup` | US-FW-019 CA-2 à CA-8 (D5) ; US-FW-015 CA-2 | oui |
| 3 | `feat(rendering): show the intermediate ranking like the mockup` | US-FW-017 CA-1 à CA-10 ; US-FW-015 CA-2 | oui |
