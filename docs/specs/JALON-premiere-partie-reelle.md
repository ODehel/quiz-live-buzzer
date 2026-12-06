# Jalon — première partie réelle du firmware buzzer

> **Datation** : relevé du 2026-11-30, cadrage de la tranche 3 mis à jour le 2026-12-01 (décisions #108 à #110), smoke de la tranche 3 joué le 2026-12-02 (§ 8, décision #111) ; décision #112 (2026-12-02, `docs(specs)`) tranche le trou du CDC sur `buzz_locked` reçu par un buzzer invalidé, documentation seule : le smoke n'est pas rejoué, rien n'est constaté de plus. Firmware à `main` (`bcc9fce`, relu le 2026-12-03 ; décisions #113 à #117 : implémentations de #112, #114, #115 et refactor de la bande de 60 px) ; hub lu à `src/websocket/ws-route.ts`, `src/games/default-game-pilot.ts`, `src/games/default-game-service.ts` et `docs/specs/JALON-premiere-partie-jouable.md` (jalon hub bouclé, décisions hub #116 à #156). Le réel fait foi : re-confronter le code avant chaque tranche.
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit quels CA des US-FW sont nécessaires pour jouer, lesquels sont repoussés, et dans quel ordre livrer les tranches. Décisions : #99 à #102, puis #108 à #110 pour la tranche 3 et #112 pour l'écran d'un buzzer invalidé (`docs/decisions/DECISIONS.md`). **Suite : le rendu cible de la partie est cadré dans [JALON-rendu-cible-de-la-partie.md](JALON-rendu-cible-de-la-partie.md) (décision #118, 2026-12-03), qui rouvre la décision #102 pour le double cadre et le gain.**

## 1. Objectif

Un **seul buzzer physique** joue une partie complète (10 questions : 6 QCM et 4 SPEED, créées par script) contre le **hub réel**, piloté par l'écran Angular, jusqu'au classement final. La partie a **deux participants** : le buzzer physique et un **second buzzer simulé** par le script de smoke test (client WebSocket, hors dépôt), qui sert à jouer le cas SPEED « un joueur est invalidé, puis un autre buzze » (décisions #109 et #110) et « Question terminée » (S4). Ce cadrage est le côté firmware du jalon commun ; le côté Angular est cadré dans son dépôt, le hub est livré.

Lecture retenue du périmètre de rendu : le rendu **plein écran actuel** suffit pour jouer (texte, zones des propositions, mise en évidence). La mise en page cible (en-têtes de 60 px, bandeaux d'état, disques, double cadre, dessin du podium au-delà du `feat` de la tranche 1) reste en dette. Les réactions du personnage (US-FW-014) ne sont pas dans les tranches validées : l'écran du message s'affiche d'emblée.

## 2. Décisions du jalon

| # | Décision | Specs modifiées |
|---|---|---|
| #99 | Pas de chrono sur le buzzer (il vit sur l'écran Angular) ; bouton rouge branché par Olivier, code firmware après le jalon Angular ; « Question terminée » pour un joueur qui n'a pas buzzé ; un seul buzzer ; `participant_name` de `buzz_locked` en dette ; trois tranches validées | US-FW-011 CA-3, CA-7, CA-8, CA-15 ; US-FW-012 CA-3, CA-4, CA-16 (repoussés) |
| #100 | À `game_completed` : un seul écran, le podium (1 à 3 marches), sans minuterie, buzzer désarmé ; `game_end` et « Merci d’avoir joué ! » repoussés | US-FW-018 (CA-1 à CA-7, CA-9 sur `game_completed` ; CA-8, CA-10 repoussés ; constats 2, 4, 7) |
| #101 | Chaque question remet le buzzer à zéro : `question_title` désarme, `question_open` désarme puis arme, `question_result` et `game_completed` désarment | US-FW-002 CA-2 (réécrit), CA-11 (nouveau) ; US-FW-003 CA-1, CA-12 (nouveau) ; US-FW-004 CA-5 ; US-FW-011 CA-1, CA-6 ; US-FW-012 CA-13 ; US-FW-013 CA-12 ; remplace en partie #45 et #46 |
| #102 | Rien de plus sur le buzzer d'un résultat : QCM bonne réponse et la sienne ; SPEED « Validé » / « Raté » / « Question terminée » | US-FW-013 CA-4 et gain de CA-7 repoussés |
| #108 | Tranche 3 : le script de smoke test est hors dépôt (aucune entrée dans `scripts/`), il joue les 10 questions (6 QCM, 4 SPEED) contre le hub réel local, base jetable et comptes seedés avec des mots de passe générés, `src\secrets.h` sauvegardé puis restauré par le script ; la session ne contient que de la documentation ; écarts du hub (`GET /games`, `/health`) après la première partie réelle | Aucune spec (tranche 3 du § 5) |
| #109 | Un seul buzzer physique, un second buzzer simulé par le script : deux participants, le vrai buzzer se connecte avant le simulé (A1), le podium porte deux lignes | Modifie « un seul buzzer » de #99 et le constat A5 (§ 6) |
| #110 | Quatre SPEED croisées pour le cas « invalidé, puis un autre buzze » et pour « Question terminée » : S1 le simulé buzze, est invalidé, le vrai buzze et est validé ; S2 le vrai buzze, est invalidé, le simulé buzze et est validé ; S3 le vrai buzze et est validé ; S4 le simulé buzze et est validé, le vrai ne buzze pas | US-FW-012 CA-8 à CA-11 et US-FW-013 CA-9 exerçables (§ 4) |
| #112 | Un buzzer invalidé garde l'écran d'élimination jusqu'à `question_result` (`buzz_locked` et `buzz_unlocked` sans effet : drapeau « invalidé pour cette question », firmware seul, aucun changement du hub) ; « À nouveau possible de buzzer » est un texte provisoire déclaré (CA-11 cible inchangé) ; « X a buzzé » affiche `participant_name`, repli `buzzer_username` ; CA-7 conservé (un perdant de course réarmé qui ne rappuie pas voit « Raté ») | US-FW-012 CA-9, CA-10, CA-11, CA-17 (nouveau) ; US-FW-003 CA-2, CA-9, CA-10, CA-13 (nouveau) ; US-FW-013 CA-8 (limite) ; US-FW-002 CA-2 ; CDC §6, §8.1, §8.2 |
| #115 | « X a buzzé » et « À toi ! » : bandeau d'état commun de 60 px en 30 px sur une ligne ; nom tronqué par « … » (le nom seul, « a buzzé » entier) ; à la coupure, titre seul atténué dans la zone de 280 px, sans bandeau ni pied | Modifie « sans troncature » de #55 et le centrage dans 360 px de #114 ; US-FW-012 CA-8, CA-9, CA-15 ; US-FW-015 CA-2, CA-11 |

## 3. Ce que le hub émet vers un buzzer, et ce que le firmware en fait

« Hub » : `ws-route.ts` (ligne indicative). « Firmware » : `lib/` à `main`.

| Message hub | Lecture et rendu firmware | Écart |
|---|---|---|
| `auth_success` {username, role, expires_in} (`:303`) | D4 « En attente du maître du jeu / La partie va bientôt commencer », bandeau avec `username` | D4 s'affiche aussi à une reconnexion en pleine partie (A2, S2) |
| *(rien au `POST /start`)* (`default-game-service.ts` `startGame`) | D5 `game_started` (US-FW-019 CA-2 à CA-4) : non implémenté | Le buzzer reste sur D4 jusqu'à la première question ; D5 hors jalon (**visée depuis par le jalon « ambiance de partie »**, décision #137) |
| `question_title` {question_index, "MCQ", title, time_limit} (`:107`) | « Question N : titre » ; `time_limit` non lu | Désarme (#101, US-FW-002 CA-11) : implémenté le 2026-11-30 |
| `question_choices` {question_index, choices[4], started_at, time_limit} (`:121`) | Quatre zones « A : … » sous l'en-tête « Question N » (N = `question_index` + 1), arme le MCQ ; `time_limit` et `started_at` ignorés | Ignoré si déjà armé (US-FW-002 CA-2) ; en-tête implémenté le 2026-12-01 (décision #107) ; numéro de question observé « oui » le 2026-12-02 (q4_grid) ; chrono hors jalon |
| `question_open` {question_index, "SPEED", title, started_at, time_limit} (`:109`) | Écran d'ouverture (« Question N », titre, pied avec le disque blanc ; décision #114, 2026-12-02), désarme puis arme le SPEED, toujours rendu, même sans titre (implémenté le 2026-11-30 pour le mode) | Désarme puis arme, toujours rendu (#101, US-FW-003 CA-12, US-FW-012 CA-13) : implémenté |
| `answer_received` (`:245`) | « Réponse enregistrée », zones conservées | Conforme à US-FW-011 CA-11 |
| `buzz_accepted` (`:221`) | Bandeau d'état « À toi ! » (60 px, 30 px), titre retenu dans la zone de 280 px, pied « Réponds à voix haute » sans disque, sans effet sur le mode | US-FW-012 CA-8 : **implémenté et testé en natif le 2026-12-03** (décision #116, tranche `feat(rendering): show the turn to answer and who buzzed first`) ; dessin compilé en syntaxe seulement, **non constaté sur la dalle** (smoke à venir) |
| `buzz_locked` {buzzer_username, participant_order, participant_name}, aux **autres** buzzers (`:223`) | Bandeau d'état « X a buzzé » (titre retenu, aucun pied), désarme un SPEED armé | Reçu par le vrai buzzer au smoke du 2026-12-02 (S1 : le simulé buzze ; « quiz_buzzer_02 a buzzé » aussi à un buzzer invalidé en S2 : écart tranché le 2026-12-02, décision #112, un invalidé ignore ce message, US-FW-012 CA-17 : implémenté et testé en natif, décision #113, non constaté) ; le hub l'envoie aussi aux buzzers invalidés (`:222-224`) ; X = `participant_name`, repli `buzzer_username` (US-FW-012 CA-9, décision #112, implémenté et testé en natif, décision #113 ; la dette `participant_name` de #99 est rouverte et soldée en partie) ; **décision #115, implémentée et testée en natif le 2026-12-03 (décision #116), dessin non constaté** : bandeau d'état en 30 px sur une ligne, nom tronqué par « … » s'il ne tient pas, « a buzzé » toujours entier ; le hub borne le nom à 50 caractères et n'envoie jamais un nom vide |
| `buzz_invalidated` (`:188`) | « Raté » | Avec un seul buzzer la question se ferme aussitôt, `question_result` dans le même tour : l'écran « Éliminé pour cette question » n'est pas lu ; avec deux buzzers (S2, 2026-12-02), le vrai buzzer invalidé a affiché « Raté » (rendu plein écran) ; il garde cet écran jusqu'à `question_result` et pose le drapeau « invalidé pour cette question » (US-FW-012 CA-10 conservation et CA-17 : implémentés et testés en natif le 2026-12-02, décision #113, PR #166, non constatés ; le texte sur deux lignes « Raté… » puis « Éliminé pour cette question » n'est pas implémenté, cible 2 du jalon 2) |
| `buzz_unlocked` {remaining_seconds} (`:194`) | Réarme le SPEED depuis Inerte ; `remaining_seconds` non lu | Reçu par le vrai buzzer au smoke du 2026-12-02 (S1) : réarmement ; l'écran d'ouverture revient avec le titre et le numéro retenus (US-FW-012 CA-11, décision #114, testé en natif, non constaté ; le texte provisoire « À nouveau possible de buzzer » de #112 a disparu) ; jamais envoyé à un invalidé, et ignoré par un invalidé (US-FW-003 CA-13 : implémenté et testé en natif, décision #113, non constaté) |
| `timer_end` (`:83`, `:93`) | « Trop tard » si armé, puis Inerte | MCQ : « Trop tard » reste jusqu'à la correction ; SPEED sans buzz : `question_result` suit dans le même tour (S1) |
| `question_result` MCQ {correct_answer: lettre, player_answer (`null` sans réponse), correct, points_earned, cumulative_score} (`:197`) | Zone de la bonne réponse en évidence, « Bonne réponse : B » puis « Votre réponse : C » ; `correct`, points non lus | Désarme (#101, implémenté le 2026-11-30) ; double cadre et points repoussés (#102) |
| `question_result` SPEED {correct_answer: texte, correct, points_earned, cumulative_score}, à chaque participant assigné (`:157`) | « Validé » si `correct`, sinon « Raté » (ce buzzer a buzzé) ou « Question terminée » (il n'a pas buzzé) | « Question terminée » (US-FW-013 CA-9) et état « ce buzzer a buzzé » (US-FW-012 CA-7) : implémentés le 2026-12-01 (tranche 2, décision #106), texte plein écran, constaté à la dalle le 2026-12-02 (« Validé », « Raté », « Question terminée » : s1_valide, s2_rate, s4_termine) ; désarme (#101, implémenté le 2026-11-30) |
| `game_completed` {ranking:[{rank, participant_name, cumulative_score, total_time_ms}]}, à **tous** les buzzers connectés (`:149`) | Désarme (implémenté le 2026-11-30) ; podium de 1 à 3 marches, `ranking` lu (tranche 1, implémentée le 2026-11-30, décision #104) | Podium (#100) : implémenté ; observation « podium final » « oui » le 2026-12-02, dessin non jugé ; désarmement (#101) : implémenté |
| `game_state_sync`, `error`, `buzzer_connected` | Jamais envoyés à un buzzer ; le firmware n'envoie jamais `request_game_state` | Sans objet |
| `game_resumed`, `game_started`, `timer_tick`, `intermediate_ranking`, `question_media`, `play_*`, `token_*` | Non émis (aucune occurrence dans `src/` du hub) | Hors jalon (A3) |

## 4. CA des US-FW : nécessaires et repoussés

| US-FW | CA nécessaires au jalon | CA repoussés |
|---|---|---|
| 001 détecter un appui | tous (bouton rouge branché par Olivier ; appui SPEED : le hub a reçu `GAME_BUZZ_RECEIVED` du vrai buzzer le 2026-12-02, Q3, Q6, Q9) | |
| 002 répondre à un QCM | CA-1, CA-3 à CA-10 ; CA-2 (réécrit) et CA-11 (nouveau), implémentés le 2026-11-30 | |
| 003 buzzer en SPEED | CA-1 à CA-11 ; CA-12 (nouveau), implémenté le 2026-11-30 ; CA-13 (nouveau, décision #112), implémenté et testé en natif le 2026-12-02 (décision #113), non constaté | |
| 004 dialoguer avec le hub | CA-1 à CA-12 ; CA-5 réécrit (#101) | |
| 005, 006, 007 démarrage, reconnexion, session | inchangés (chemin de renouvellement de token mort de bout en bout : A7) | |
| 009 bandeau du haut | CA-1, CA-3 (nom du compte) | CA-2 (nom du participant, dette « Nom du participant absent du protocole ») |
| 010 init et attente | CA-1 à CA-4 (D4 à chaque `auth_success`) | CA-5, CA-6 (`game_resumed` non émis) |
| 011 QCM à l'écran | CA-1, CA-2, CA-4 à CA-6, CA-9 à CA-14 (CA-6 réduit au cas résiduel) ; CA-3 sans chrono et CA-4 (en-tête et zones dessous) : décision #107, 2026-12-01 | CA-3 (chrono), CA-7, CA-8, CA-15 |
| 012 SPEED à l'écran | CA-1, CA-2, CA-5 à CA-8, CA-10 à CA-15, CA-17 (CA-1, CA-2, CA-5, CA-7 et CA-11 : décision #114, implémentés et testés en natif le 2026-12-02, dessin non constaté ; CA-17 : décision #112, implémenté et testé en natif le 2026-12-02, décision #113, non constaté ; sans chrono ; CA-8 à CA-11 exercés sur le vrai hub le 2026-12-02, rendu plein écran actuel ; CA-13 réécrit) | CA-3, CA-4, CA-16 |
| 013 résultat | CA-1 à CA-3, CA-5, CA-6, CA-7 (sans gain), CA-8 à CA-14 ; **CA-9 : tranche 2** | CA-4 et gain de CA-7 (**rouverts par le jalon 2**, décision #118) |
| 014 réactions | | tous (l'écran du message s'affiche d'emblée) |
| 015 coupure, élimination, refus | inchangés | |
| 016 animer l'écran | | tous (chrono et clignotements) |
| 017 classement intermédiaire | | tous (non émis) ; **réécrite et visée depuis par le jalon « ambiance de partie »** (décision #137) |
| 018 classement final | CA-1 à CA-7, CA-9 (sur `game_completed`) : **tranche 1** | CA-8, CA-10 (`game_end`) |
| 019 attente du maître | CA-1 (D4) | CA-2 à CA-8 (`game_started` non émis) ; D5 **visée depuis par le jalon « ambiance de partie »** (décision #137) |
| 020, 021, 022 média, sons, configuration | | tous |

Les CA de rendu « non implémentés » listés comme nécessaires (par exemple le modèle d'écran SPEED de US-FW-013 CA-11 ; les bandeaux d'état de US-FW-012 CA-8 et CA-9 sont implémentés depuis la décision #116) suivent la lecture du § 1 : le rendu plein écran actuel suffit pour jouer ; leur mise en page cible reste en dette (`DEBTS.md`, « Écran de question », « Écran de rapidité », « Écran de résultat ») et est reprise par le jalon [JALON-rendu-cible-de-la-partie.md](JALON-rendu-cible-de-la-partie.md).

## 5. Tranches ordonnées

Une ligne par tranche, une PR chacune. Les trois premières attendent la fin du jalon Angular.

| # | Titre de commit | Type | CA visés | Smoke | Dépend de |
|---|---|---|---|---|---|
| 0 | `docs(specs): frame the first real game on the buzzer` | docs | ce document, #99 à #102 | non | (cette PR) |
| 1 | `feat(rendering): show the final ranking when the game is completed` | feat | US-FW-018 CA-1 à CA-7, CA-9 ; lecture du tableau `ranking` | oui (faux hub étendu) | 0, jalon Angular |
| 2 | `fix(rendering): tell a player who did not buzz that the question is over` | fix | US-FW-013 CA-9 ; état « ce buzzer a buzzé » (US-FW-012 CA-7) | oui | 0, jalon Angular (implémentée le 2026-12-01, décision #106 ; smoke joué le 2026-12-02 avec la tranche 3 : CA-9 « Question terminée » observé « oui », S4) |
| 3 | `chore(scripts): play a whole game against the real hub` | chore | une partie de 10 questions (6 QCM, 4 SPEED), un buzzer physique et un buzzer simulé, jusqu'à `game_completed` ; US-FW-012 CA-8 à CA-11 et US-FW-013 CA-9 (SPEED croisées S1 à S4) ; constats A1, A5, A6 | oui | 1, 2, jalon Angular (script hors dépôt ; cadrage : décisions #108 à #110) ; **joué le 2026-12-02, conforme** (§ 8) |
| (hors lot, livrée le 2026-11-30) | `fix(game): reset the buzzer at the start and at the end of a question` | fix | US-FW-002 CA-2, CA-11 ; US-FW-003 CA-12 ; US-FW-011 CA-6 ; US-FW-012 CA-13 | non | 0 |
| (hors lot, livrée le 2026-12-01) | `feat(rendering): show the question number above the choices` | feat | US-FW-011 CA-3 (sans chrono), CA-4 | joué le 2026-12-02 (q4_grid « oui ») | 0 |
| (hors lot, proposée le 2026-12-02, non ajoutée au lot) | `fix(rendering): keep the elimination screen of a buzzer invalidated for the question` | fix | US-FW-012 CA-17, CA-9 (`participant_name`, repli), CA-10 (conservation) ; US-FW-003 CA-13 | oui (rejouer S2 : le vrai buzzer invalidé garde l'élimination quand le simulé buzze) | 0 ; **PR #166 fusionnée, implémentée et testée en natif le 2026-12-02 (décision #113) ; smoke non joué (S2 à rejouer par Olivier sur le matériel : cible 2 du jalon 2)** |
| (hors lot, livrée le 2026-12-03) | `docs(specs): specify how a long player name fits the status banner` | docs | US-FW-012 CA-8, CA-9, CA-15 ; US-FW-015 CA-2, CA-11 ; décision #115 | non (sans objet) | 0 ; PR #168 fusionnée |
| (hors lot, livrée le 2026-12-03, PR #169) | `feat(rendering): show the turn to answer and who buzzed first` | feat | US-FW-012 CA-8 et CA-9 en une PR (bandeau d'état, titre retenu, pied de « À toi ! », troncature du nom) ; atténuation à la coupure des trois écrans de rapidité (US-FW-015 CA-2) | oui (matériel, hub réel : « À toi ! », « X a buzzé » avec un nom long, coupure ; script hors dépôt, **non joué**) | la session docs ci-dessus ; **PR #169 fusionnée, implémentée et testée en natif le 2026-12-03 (décision #116)**, dessin non constaté, smoke non joué |
| (hors lot, livrée le 2026-12-02) | `feat(rendering): show the opening screen of a speed question` | feat | US-FW-012 CA-1, CA-2, CA-5, CA-7 (titre et numéro retenus), CA-11 ; sans chrono (CA-3, CA-4, CA-16), sans bandeaux de CA-8 et CA-9 | oui (rejouer S1 : l'écran d'ouverture à `question_open` puis à `buzz_unlocked`, le dessin n'a jamais été vu) | 0 ; **PR #167 fusionnée, implémentée et testée en natif le 2026-12-02 (décision #114) ; smoke non joué** (S1 à rejouer : cible 2 du jalon 2) |
| (hors lot, livrée le 2026-12-03, PR #170) | `refactor(rendering): share the 60 px band height` | refactor | une constante `HeaderBand::Height` pour la bande de 60 px (décision #117) ; comportement inchangé | non | 0 ; PR #170 fusionnée |

Cette tranche, hors du lot validé, est livrée (PR #159 du 2026-11-30) : elle précède la tranche 3. Le jalon 1 est clos côté code ; ses smoke non joués (#166, #167, #169) sont repris par les cibles 2 à 4 du jalon [JALON-rendu-cible-de-la-partie.md](JALON-rendu-cible-de-la-partie.md).

## 6. Constats reportés d'office (A1 à A9)

Détail, condition de réouverture : `DEBTS.md`, « Première partie réelle : constats reportés d'office ».

- **A1** : l'assignation se fait à `POST /start`, par ordre de connexion ; un buzzer connecté après n'a pas de siège (ni `answer_received` ni `question_result`). Le script de la tranche 3 connecte le buzzer physique avant le buzzer simulé (#109).
- **A2** : une reconnexion en pleine partie ne rejoue rien (pas de `game_resumed`).
- **A3** : messages jamais émis par le hub (voir § 3).
- **A4** : pas de chrono sur le buzzer ; `time_limit` et `started_at` ignorés.
- **A5** : un buzzer physique et N noms de participants : le podium porte N lignes ; la partie de la tranche 3 a 2 participants (le buzzer physique et le buzzer simulé), le podium porte deux lignes (#109).
- **A6** : une `correct_answer` SPEED d'une seule lettre A à D est lue comme un MCQ ; le script de contenu n'en crée pas.
- **A7** : le hub ne coupe pas la session à l'expiration du token ; `JWT_EXPIRATION` plus grand pour une partie longue.
- **A8** : `fake-hub.ps1` non étendu dans ce cadrage ; à étendre avec les `feat` de rendu.
- **A9** : le mode est lu avant l'aiguillage (décision #5) ; « Trop tard » n'est pas lu en SPEED sans buzz.

## 7. Surplus pour une session suivante (S1 à S5)

Voir `DEBTS.md`, « Première partie réelle : surplus à trancher » : « Trop tard » invisible en SPEED, texte de D4 à la reconnexion, `answer` ignoré à l'échéance, abandon sans message aux buzzers, podium sans identité du joueur.

## 8. Smoke test de la tranche 3 (2026-12-02)

Script hors dépôt (rien n'est poussé), joué de 11:59 à 12:07 : hub `main` `07a8ccc`, firmware `main` `6de6ca9`, PowerShell 7.7.0, Node 26.13.0, vrai buzzer sur COM4. Décisions de cadrage : #108 à #110 ; résultat consigné : #111.

- **Partie jouée** : 10 questions (6 QCM, 4 SPEED, `time_limit` des SPEED 60 s) jusqu'à `game_completed` ; 105 assertions sur 105 PASS (0 FAIL, 0 SKIP) ; 26 observations sur 26 « oui » (observations d'Olivier à l'écran, rendu plein écran du jalon).
- **SPEED croisés constatés sur le vrai hub** : S1 (Q3) le simulé buzze, est invalidé, le vrai buzzer buzze et est accepté ; S2 (Q6) le vrai buzzer buzze, est invalidé, le simulé buzze 6 s plus tard (`buzz_accepted` au simulé, `buzz_locked` au maître, `buzz_unlocked` avec `remaining_seconds` 52, `question_result` `correct: true`, 20 points au simulé) ; S4 (Q7) le simulé buzze et est validé, le vrai buzzer ne buzze pas : « Question terminée » (US-FW-013 CA-9) ; S3 (Q9) le vrai buzzer buzze et est validé.
- **Appui du bouton rouge en SPEED** : le hub a reçu `GAME_BUZZ_RECEIVED` du vrai buzzer (Q3, Q6, Q9) ; l'appui rouge en QCM est ignoré (q5_red « oui »).
- **Rendu observé « oui »** : init, D4, titre et propositions QCM, accusé de réponse, résultats QCM, réponse tardive, « À toi ! », « Validé », « Raté », « X a buzzé » (reçu par le vrai buzzer), réarmement après `buzz_unlocked` (« À nouveau possible de buzzer » : texte provisoire déclaré, décision #112), « Question terminée », podium final, écran inerte final, numéro de question au-dessus des propositions (q4_grid).
- **Trou du CDC, tranché le 2026-12-02 (décision #112, `docs(specs)`)** : au vrai buzzer invalidé en S2, l'écran a montré « quiz_buzzer_02 a buzzé » quand l'autre a buzzé (s2_after) ; le hub envoie `buzz_locked` aux buzzers invalidés (US-012 du hub, CA-16, « tous les autres buzzers », `ws-route.ts:222-224`) et `buzz_unlocked` aux seuls non-invalidés. Décidé : un buzzer invalidé garde l'écran d'élimination jusqu'à `question_result` et ignore `buzz_locked` et `buzz_unlocked` (US-FW-012 CA-17, US-FW-003 CA-13), sans changement du hub. **Implémenté et testé en natif le 2026-12-02 (décision #113, PR #166), non constaté** : le smoke de ce jalon n'est pas rejoué ; S2 est à rejouer sur le matériel.
- **Premier passage (11:40 à 11:50)** : arrêt à Q6 (S2), 63 PASS, 5 FAIL (68 sur 105). Le script avait posé une question à Olivier pendant que le chrono SPEED (30 s) courait ; la question était fermée côté hub (`QUESTION_CLOSED`) quand le buzz du simulé est parti (`GAME_BUZZ_IGNORED`, raison `INVALID_STATE`). Trois observations « NON » (s1_toi, s1_valide, s2_elim) attendaient la mise en page cible, hors périmètre du jalon. Défauts du script, corrigés (buzz du simulé sans attente humaine, `time_limit` 60 s, observations alignées sur le jalon), puis partie rejouée en entier.
- **Non couverts** (rendu cible hors jalon, ni attendu ni jugé) : US-FW-012 CA-1, CA-5, CA-6, CA-8 (bandeau, titre, pied), CA-9 (bandeau, titre retenu), CA-10 (deux lignes), CA-11 (écran d'ouverture), CA-15 ; US-FW-013 CA-4, CA-5, CA-6, CA-7 (gain), CA-11, CA-13, CA-14 ; US-FW-011 CA-12 ; US-FW-018 CA-9 (observation seulement, le dessin n'est pas jugé). Non couverts depuis avant : US-FW-011 CA-5 et CA-6 ; US-FW-012 CA-2, CA-12, CA-13 ; US-FW-013 CA-10 ; US-FW-018 CA-7 ; US-FW-002 CA-2, CA-9, CA-10 ; US-FW-003 CA-11, CA-12 ; US-FW-004 CA-4, CA-6 à CA-8, CA-12.
- **Limites** : le script ne voit pas l'écran (observations d'Olivier) et ne lit pas les messages reçus par le vrai buzzer (preuves indirectes : ce que le hub reçoit de lui, son journal) ; le port série est capturé brut, aucune ligne interprétée ; l'horodatage WebSocket est celui de la lecture (écart < 0,1 s). Aucun anti-rebond du bouton n'a été asserté ni observé.
