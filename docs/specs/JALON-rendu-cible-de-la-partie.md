# Jalon — rendu cible de la partie, sur le buzzer

> **Datation** : relevé du 2026-12-03, session `docs(specs): frame the second milestone on the buzzer` (décision #118). Firmware à `main` (`bcc9fce`) ; hub à `main` (`96e8e50`), lu à `src/websocket/ws-route.ts`, `src/games/default-game-pilot.ts`, `src/games/speed-result.ts` et `src/games/ranking.ts` : aucun message émis vers un buzzer n'a changé depuis le smoke du 2026-12-02 (`07a8ccc`). Rien n'est implémenté ni constaté par cette session : documentation seule. Le réel fait foi : re-confronter le code avant chaque tranche.
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit quels CA des US-FW sont nécessaires au rendu cible, lesquels restent repoussés, et dans quel ordre livrer les tranches. Il fait suite à [JALON-premiere-partie-reelle.md](JALON-premiere-partie-reelle.md) (jalon 1). Décision : #118 (`docs/decisions/DECISIONS.md`).

## 1. Objectif

Après le jalon 1 (une partie complète jouée en rendu plein écran), le buzzer affiche la **mise en page cible des maquettes** (`docs/mockups/`), **en monochrome** (#55), pour les écrans d'une partie : l'accusé de réponse, « Buzz envoyé », l'élimination sur deux lignes, le résultat d'une question à choix multiples, le résultat d'une question de rapidité et le podium final. La partie se joue comme au jalon 1 : **un seul buzzer physique** et **un buzzer simulé** par un script hors dépôt (#109), contre le hub réel, piloté par Angular. Le réel fait foi (code et hub), pas les récapitulatifs.

**Exclus du jalon** (le hub ne les émet pas, ou décisions déjà prises, non rouvertes) : les capsules (thème et points à gagner), le chrono du buzzer (#99), `timer_tick`, `game_started`, `intermediate_ranking`, `game_end`, `game_resumed`, `question_media`, `play_*`, les réactions du personnage (US-FW-014), les animations et clignotements (US-FW-016), les couleurs (#55).

> **Mise à jour du 2026-12-06 (décision #137)** : `game_started` et `intermediate_ranking` sont repris par le jalon « ambiance de partie » ([JALON-ambiance-de-partie.md](JALON-ambiance-de-partie.md)) ; ils restent non émis par le hub.
>
> **Mise à jour du 2026-12-05 (décision #128)** : le hub émet désormais `game_resumed` (hub `aa7293a`, `connection-session.ts:206-207`), ainsi que `token_expiring_soon` et `token_expired` ; la liste ci-dessus reste celle du 2026-12-03. Les couleurs sont reprises par le jalon suivant, [JALON-ecrans-des-maquettes.md](JALON-ecrans-des-maquettes.md).

## 2. Décisions du jalon

| # | Décision | Specs modifiées |
|---|---|---|
| #118 | Cadrage du lot de cinq cibles (choix d'Olivier du 2026-12-03, quatre questions toutes sur la recommandation de Claude) : **Q1** tous les en-têtes de 60 px à gauche en 38 px (ceux de la question, de l'accusé, de « Buzz envoyé » et du résultat MCQ ; **le podium n'est pas visé**, il reste centré en 30 px : décision #123), trait sous l'en-tête seulement quand rien de cadré n'est dessous (écran d'ouverture, « Buzz envoyé »), aucun trait au-dessus des zones ; **Q2** à la coupure, seul le contenu est atténué (MCQ : zones et zone en évidence, sans double cadre ; SPEED : réponse attendue seule, sans « Bonne réponse » ; « Buzz envoyé » : rien) ; **Q3** « +N pts » dans le bandeau SPEED seulement, MCQ sans gain, bandeau du haut sans points ni rang ; **Q4** le constat du podium juge CA-2, CA-3, CA-4 et CA-9 tels qu'écrits, les choix de session ne comptent que s'ils rendent l'écran illisible, un écart donne un `fix(rendering)` hors lot ; **rouvre la décision #102** pour US-FW-013 CA-4 (double cadre) et le gain de CA-7 | US-FW-011 CA-12, CA-14 ; US-FW-012 CA-6, CA-15 (statut) ; US-FW-013 CA-2, CA-4, CA-5, CA-6 (statut), CA-7, CA-13 ; US-FW-015 CA-2 ; US-FW-018 (statut) |
| #123 | Décision d'Olivier du 2026-12-05 : l'en-tête « Classement final » reste centré en 30 px, sans trait ; #118 Q1 ne vise pas le podium | US-FW-018 (statut, CA-9) |
| #124 | Décision d'Olivier du 2026-12-05 : sur le podium, le nom est en haut et le score juste au-dessus de la marche (CA-3 et CA-9 dits dans le même sens, rendu inchangé) | US-FW-018 (CA-3, CA-9) |
| #125 | Décision d'Olivier du 2026-12-05 : réponse SPEED longue, on garde la plus grande taille qui tient, nombre de lignes non figé ; `speed-07b` est une illustration de la borne de 40 caractères, pas une cible | US-FW-013 (CA-11, constat « plus de 40 caractères ») |

Décisions précédentes non rouvertes : #55 (écrans monochromes, bandeau cadré et statique ; **rouverte depuis par #128** pour la palette et les formes statiques, jalon « écrans des maquettes »), #99 (pas de chrono), #101 (remise à zéro du buzzer à chaque question), #106 (« Question terminée »), #112 et #113 (buzzer invalidé), #114 (écran d'ouverture), #115 et #116 (bandeau d'état, troncature du nom), #26 (limites de la reconnexion), #58 (la question n'est pas restituée à la reconnexion).

## 3. Ce que le hub émet vers un buzzer, et ce que le firmware en fait, pour ces écrans

« Hub » : `ws-route.ts` (ligne indicative). « Firmware » : `lib/` et `src/GfxScreen.h` à `main`.

| Message hub | Lecture et rendu firmware aujourd'hui | Cible (tranche) |
|---|---|---|
| `answer_received` (`:245`), seulement en réponse à un `answer` | « Réponse enregistrée » dans un bandeau de 120 px (1/4 de la dalle), zones rétrécies (`GfxScreen::HighlightZone`, `resultBandDivisor`), sans en-tête | En-tête de 60 px « Réponse enregistrée » à gauche en 38 px sans trait, zones de 400 × 180 px à leur place, zone choisie en évidence (cible 1) |
| appui local sur le bouton rouge (aucun message) | « Buzz envoyé » en texte plein écran (`ScreenLocalFeedback::AcknowledgeBuzz`) | En-tête « Buzz envoyé » à gauche en 38 px avec trait, disque blanc de 120 px, « En attente de confirmation », sans chrono (cible 2) |
| `buzz_invalidated` (`:188`) | « Raté » en texte plein écran ; le drapeau « invalidé » et la conservation jusqu'à `question_result` sont implémentés (#113) | Deux lignes « Raté… » puis « Éliminé pour cette question » (cible 2) |
| `question_result` MCQ {correct_answer: lettre, player_answer (`A` à `D` ou `null`), correct, points_earned, cumulative_score} (`:196`) | Bandeau de 120 px sur deux lignes (« Bonne réponse : B » puis « Votre réponse : C »), zone de la bonne réponse en évidence, zones de 380 × 130 px ; `correct`, `points_earned`, `cumulative_score` non lus | En-tête de 60 px sur une ligne « Bonne réponse : B · Votre réponse : C » en 38 px, zones de 380 × 160 px, zone du joueur à double cadre si sa réponse est fausse, propositions retenues et effacées (cible 3) |
| `question_result` SPEED {correct_answer: texte, correct, points_earned, cumulative_score}, à chaque participant assigné (`:156`) | « Validé », « Raté » ou « Question terminée » en texte plein écran ; `points_earned` non lu ; pas de `player_answer` | Bandeau d'état (`StatusBannerScreen`, #116) « Validé · +N pts », « Raté » ou « Question terminée », libellé « Bonne réponse », réponse centrée (cible 4) |
| `game_completed` {ranking:[{rank, participant_name, cumulative_score, total_time_ms}]} à tous les buzzers connectés (`:149`) | Podium de 1 à 3 marches (#104) ; dessin constaté le 2026-12-05, sans écart | Constat du dessin sur la dalle, de 1 à 8 joueurs (cible 5) : fait le 2026-12-05, aucun écart |

Faits du hub utiles aux CA : `points_earned` d'un gagnant SPEED ou d'un MCQ juste vaut `question.points`, de 1 à 50 (`default-question-service.ts:250`, `speed-result.ts:13`, `default-game-pilot.ts:255-257`), 0 sinon ; `player_answer` ne vaut que `A` à `D` ou `null` (`question-answers.ts:1-7`) ; le rang est 1 plus le nombre de participants strictement meilleurs (`ranking.ts:20`) ; le hub accepte 10 connexions de buzzer (`index.ts:113`) ; l'assignation buzzer → participant se fait à `POST /start`, par ordre de connexion (A1 du jalon 1).

## 4. CA des US-FW : nécessaires et repoussés

| US-FW | CA nécessaires au rendu cible | CA repoussés ou hors jalon |
|---|---|---|
| 011 QCM à l'écran | CA-12 (cible 1) ; CA-14 (en-tête à gauche en 38 px, sans trait) | CA-3 (chrono), CA-7, CA-8, CA-15 |
| 012 SPEED à l'écran | CA-6, CA-10, CA-15 (cible 2) | CA-3, CA-4, CA-16 (chrono) |
| 013 résultat | CA-2, CA-4, CA-5, CA-6, CA-13 (cible 3) ; CA-7 **avec gain**, CA-8, CA-9, CA-11, CA-14 (cible 4) | Réactions du personnage (US-FW-014), couleurs, clignotements |
| 015 coupure | CA-2 pour les écrans de ces cibles (contenu seul atténué), avec les cibles 2 à 4 | CA-5 (réaction) |
| 018 classement final | CA-2, CA-3, CA-4, CA-9, constat sur la dalle (cible 5) | CA-8, CA-10 (`game_end`) |

## 5. Tranches ordonnées

Une ligne par tranche, une PR chacune, dans cet ordre. Chaque tranche contient son smoke ; le script de smoke est hors dépôt (aucune entrée dans `scripts/`). Les smoke des PR #166, #167 et #169 du jalon 1, **non joués**, sont constatés avec les cibles 2 à 4.

| # | Titre de commit | Type | CA visés | Smoke | Dépend de |
|---|---|---|---|---|---|
| 0 | `docs(specs): frame the second milestone on the buzzer` | docs | ce document, décision #118 | non | (cette PR) |
| 1 | `feat(rendering): show the recorded answer under its header` | feat | US-FW-011 CA-12 (accusé « Réponse enregistrée » sous un en-tête de 38 px, zones de même taille, sans saut) | oui | 0 |
| 2 | `feat(rendering): show the sent buzz and the elimination on two lines` | feat | US-FW-012 CA-6 (« Buzz envoyé » : en-tête avec trait, disque, libellé, sans chrono), CA-10 (« Raté… » puis « Éliminé pour cette question »), CA-15 (dessin) ; coupure : rien d'atténué pour « Buzz envoyé » | oui (rejoue S1 et S2 ; constate #113, #114, #116) | 1 |
| 3 | `feat(rendering): show the result of an MCQ question under its header` | feat | US-FW-013 CA-2 (texte sur une ligne avec « · » en 38 px), CA-4 (double cadre), CA-5 (en-tête 60 px, zones 380 × 160 px), CA-6 (propositions retenues puis effacées par le rendu), CA-13 (dessin) | oui | 1 |
| 4 | `feat(rendering): show the result of a speed question in a status banner` | feat | US-FW-013 CA-7 (« Validé · +N pts », gain), CA-8, CA-9 (`StatusBannerScreen`), CA-11 (modèle d'écran SPEED), CA-14 (dessin) ; `HubMessage` lit `points_earned` | oui | 2 (bandeau d'état), 3 |
| 5 | `chore(scripts): check the podium on the panel for one to eight players` | chore | US-FW-018 CA-4, CA-9 : constat du dessin, de 1 à 8 joueurs ; un écart donne un `fix(rendering)` hors lot | oui | 4 |

**Avancement (2026-12-04)** : tranche 1 livrée (#172, décision #119) ; tranche 2 livrée (#173, décision #120, `BuzzSentScreen`, texte d'élimination sur deux lignes, coupure : « Buzz envoyé » n'atténue rien), dessin non constaté, smoke à jouer ; tranche 3 implémentée (décision #121 : modèle `MarkedZonesScreen` commun à l'appui, à l'accusé et au résultat MCQ, propositions effacées à l'`auth_success` d'une connexion et à `question_open`, repli en texte sans propositions, double cadre), dessin non constaté, smoke à jouer ; tranche 4 implémentée (décision #122 : `SpeedResultScreen` — bandeau d'état « Validé · +N pts », « Raté » ou « Question terminée », « Bonne réponse », réponse attendue —, `points_earned` lu, à la coupure seule la réponse est atténuée, retrait de cadre partagé), dessin non constaté, smoke à jouer ; tranche 5 livrée (PR #176, 2026-12-05) : podium constaté sur la dalle de 1, 2, 3 et 8 joueurs (script hors dépôt, faux hub embarqué), aucun écart donc aucun `fix(rendering)` ; deux contradictions de CDC en dette. **Jalon terminé.**

## 6. Constats reportés d'office (hors partie jouée, comportement actuel écrit tel quel)

- **`answer_received` sans propositions retenues.** Aucun client ne l'envoie : l'appui exige des zones affichées (`TappableZonesScreen.h`) et le hub ne répond qu'à un `answer`. Depuis la cible 3 (décision #121) les propositions sont effacées à l'`auth_success` d'une connexion et à `question_open` : un accusé reçu ensuite affiche son en-tête sans zones, jamais des propositions d'une question d'avant.
- **`question_choices` sans `question_index`.** Faux hub seul (`scripts/fake-hub.ps1`) ; le hub l'émet. L'en-tête vaut « Question » (`DisplayState::QuestionHeaderFor`).
- **`points_earned` absent, non entier ou inférieur à 1.** Le bandeau affiche « Validé » seul (US-FW-013 CA-7). Le hub envoie au moins 1 au gagnant ; le code lit le champ depuis la décision #122.
- **`correct_answer` SPEED d'une seule lettre de `A` à `D`.** Lu comme un MCQ (US-FW-013 CA-1, A6) : sans zones (effacées à `question_open`), texte sur deux lignes. Le hub l'accepte (US-005 CA-12) ; le script de smoke n'en crée pas.
- **`correct_answer` MCQ `null` ou absent.** Écran inchangé (US-FW-013 CA-10). Le hub peut l'émettre (`default-game-pilot.ts:168`) mais la création exige une réponse parmi les propositions.
- **`player_answer` hors `A` à `D`.** Le hub n'envoie que `A` à `D` ou `null` ; le code reprend le texte tel quel (`DisplayState.h`), sans marque.
- **Buzzer sans participant (A1).** « Buzz envoyé » et « En attente de confirmation » restent sans fin : le hub ignore le buzz (`ws-route.ts:226`) et n'envoie aucun `question_result` (décision #112, constat H4).
- **Podium de 1 à 8 joueurs.** Constaté le 2026-12-05 avec un faux hub embarqué dans le script de smoke, une `game_completed` par effectif, sans partie (le hub accepte 10 connexions) ; le firmware ne lit que `ranking` et ne dessine que trois marches. Effectifs de 4 à 7, 9 et 10 non joués.

## 7. Surplus pour une session suivante

Voir `DEBTS.md` : « Rendu cible : géométrie fine laissée à la tranche de code » (taille et écart du libellé et du disque de « Buzz envoyé », épaisseur du double cadre, cadre du bandeau SPEED), « Rendu cible : libellés marqués « proposé » », « « Trop tard » MCQ : rupture de mise en page avant le résultat » (et S1), « Appui MCQ ignoré à l'échéance » (S3), ainsi que les dettes existantes : « « A buzzé » posé même si le `buzz` n'est pas parti » (« Raté » au lieu de « Question terminée » après un envoi raté ; soldée par la décision #281) et la limite du perdant de course (« Raté » avec la bonne réponse affichée, #26 et #112).
