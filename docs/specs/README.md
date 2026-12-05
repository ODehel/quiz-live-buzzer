# Spécifications du firmware buzzer : index des user stories

> Ce dossier remplace progressivement `docs/CDC-FIRMWARE-BUZZER.md`. Le CDC reste en lecture seule jusqu'à ce que chaque section soit rédigée dans une US ; il est alors supprimé, avec `docs/Quiz Buzzer Game - Liste des états.csv` (son origine), dans une session `docs(specs)` dédiée.

## Jalon « première partie réelle »

Un seul buzzer physique joue une partie complète (10 questions, 6 QCM et 4 SPEED) contre le hub réel, piloté par Angular, jusqu'au classement final : [JALON-premiere-partie-reelle.md](JALON-premiere-partie-reelle.md) (décisions #99 à #102 ; tranche 3 : #108 à #110). Il dit quels CA des US ci-dessous sont nécessaires, lesquels sont repoussés, et dans quel ordre livrer les tranches. Livré en code et en smoke (le rendu plein écran, puis les bandeaux et l'écran d'ouverture de la rapidité) ; les smoke des PR #166, #167 et #169 ne sont pas joués.

## Jalon « rendu cible de la partie »

Après le jalon 1 : la mise en page cible des maquettes, en monochrome, pour les écrans d'une partie jouée par un buzzer physique et un buzzer simulé contre le hub réel : [JALON-rendu-cible-de-la-partie.md](JALON-rendu-cible-de-la-partie.md) (décision #118). Cinq tranches : l'accusé « Réponse enregistrée » (US-FW-011 CA-12), « Buzz envoyé » et l'élimination sur deux lignes (US-FW-012 CA-6, CA-10, CA-15), le résultat MCQ (US-FW-013 CA-2, CA-4, CA-5, CA-6, CA-13), le résultat SPEED en bandeau d'état avec gain (US-FW-013 CA-7 à CA-9, CA-11, CA-14), le constat du podium de 1 à 8 joueurs (US-FW-018 CA-4, CA-9 ; fait le 2026-12-05, aucun écart : jalon terminé). Hors jalon : capsules, chrono, `timer_tick`, `game_started`, `intermediate_ranking`, `game_end`, couleurs, réactions, animations. Il rouvre la décision #102 (double cadre et gain).

## Principes directeurs

Le buzzer est un **exécutant piloté par le serveur** : le hub Node.js est le chef d'orchestre. Le buzzer n'initie rien de lui-même, à trois exceptions près, toutes locales :

1. le **feedback immédiat** (écran seul : aucun son local, US-FW-021 CA-9) lors d'un appui armé, pour éviter la latence réseau ;
2. l'**auto-verrouillage** après un appui armé (lock-first) ;
3. le passage en mode **Éliminé** après 3 échecs consécutifs de reconnexion WiFi.

Frontière d'architecture : la **logique pure** vit dans `lib/` (testable en natif, sans dépendance matérielle) ; les **adaptateurs matériels** vivent dans `src/` (validés au smoke test), derrière des abstractions.

## Matériel par buzzer

| Composant | Rôle |
|---|---|
| Écran LCD tactile | Affichage piloté par le serveur ; zones tactiles A–D pour répondre en mode MCQ |
| Un gros bouton rouge « buzz » (sans LED intégrée) | Réponse en mode SPEED |
| Haut-parleurs | Restitution sonore |
| WiFi / WebSocket | Communication avec le hub (réseau local uniquement) |
| Module NFC | Paramétrage du buzzer via l'application mobile (non cadré : écran D6 seul, canal reporté, absent de la carte ; voir US-FW-022) |

Le buzzer ne compte qu'un seul bouton physique, le bouton rouge (`DECISIONS.md` #1). Il n'y a ni boutons A–D ni LED.

## Statuts et couches

| Statut | Sens |
|---|---|
| Implémentée | Le comportement existe dans le code ; l'US le spécifie, les CA sont à rédiger depuis le réel |
| Partielle | Une partie est implémentée ; le reste est en dette (`DEBTS.md`) |
| À cadrer | Périmètre connu, comportement pas encore décidé |
| Vide | Titre et périmètre seulement ; aucun CA tant que la décision bloquante n'est pas prise |

- **Logique et connexion** (US-FW-001 à 007) : comportement du buzzer, sans écran.
- **Rendu** (US-FW-008 à 019 et 022) : ce que le joueur voit.
- **Son** (US-FW-021) : la restitution sonore, sans écran propre.

Ordre de travail : ordre numérique, la logique avant le rendu. Une US vide est sautée tant qu'elle n'a pas de CA.

## Index

| US | Titre | Couche | Dépend du hub | Statut |
|---|---|---|---|---|
| [US-FW-001](US-FW-001-detecter-un-appui.md) | Détecter un appui | Logique | — | Implémentée |
| [US-FW-002](US-FW-002-repondre-a-une-question-a-choix-multiples.md) | Répondre à une question à choix multiples | Logique | US-011 (émis depuis le jalon hub du 2026-11-30) | Partielle (CA-2 réécrit et CA-11 implémentés le 2026-11-30 : décision #101) |
| [US-FW-003](US-FW-003-buzzer-sur-une-question-de-rapidite.md) | Buzzer sur une question de rapidité | Logique | US-012 (émis depuis le jalon hub du 2026-11-30) | Implémentée en partie (CA-12 implémenté le 2026-11-30 : décision #101 ; CA-13, buzzer invalidé qui ne s'arme pas, spécifié le 2026-12-02, décision #112 ; implémenté et testé en natif le 2026-12-02, décision #113, non constaté sur le matériel) |
| [US-FW-004](US-FW-004-dialoguer-avec-le-hub.md) | Dialoguer avec le hub | Logique | US-009 | Partielle |
| [US-FW-005](US-FW-005-demarrer-et-sauthentifier.md) | Démarrer et s'authentifier | Logique | US-003, US-009 | Partielle |
| [US-FW-006](US-FW-006-se-reconnecter-ou-etre-elimine.md) | Se reconnecter ou être éliminé | Logique | US-009, US-019 | Partielle |
| [US-FW-007](US-FW-007-garder-la-session-ouverte.md) | Garder la session ouverte | Logique | US-021 (non implémentée : chemin mort de bout en bout) | Implémentée |
| [US-FW-008](US-FW-008-afficher-des-textes-lisibles.md) | Afficher des textes lisibles | Rendu | — | Partielle |
| [US-FW-009](US-FW-009-bandeau-du-haut.md) | Bandeau du haut | Rendu | US-009, US-010, US-019 (nom du participant à définir) | Partielle |
| [US-FW-010](US-FW-010-ecrans-dinit-et-dattente.md) | Écrans d'init et d'attente | Rendu | US-009, US-019 (`game_resumed` non émis au 2026-11-22) ; l'écran de l'`auth_success` est D4 (US-FW-019 CA-1, décision #81) | Partielle |
| [US-FW-011](US-FW-011-question-a-choix-multiples-a-lecran.md) | Question à choix multiples à l'écran | Rendu | US-011 (émis au 2026-11-30 : `question_title`, `question_choices` avec `question_index`, `timer_end`, `answer_received` ; `timer_tick` non émis ; chrono du buzzer hors jalon, décision #99) | Partielle (CA-12, accusé sous son en-tête de 38 px : cible 1 du jalon 2, décision #118) |
| [US-FW-012](US-FW-012-question-de-rapidite-a-lecran.md) | Question de rapidité à l'écran | Rendu | US-012 du hub (émis au 2026-11-30 : `question_open`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked`, `timer_end` ; `timer_tick` non émis ; chrono du buzzer hors jalon, décision #99) | Partielle (CA-1, CA-2, CA-5, CA-7 et CA-11 : l'écran d'ouverture sans chrono, avec le titre et le numéro retenus, implémentés et testés en natif le 2026-12-02, décision #114, dessin non constaté sur la dalle ; CA-17 : l'invalidé garde l'élimination, CA-9 `participant_name`, CA-10 conservation de l'écran : spécifiés par la décision #112, implémentés et testés en natif le 2026-12-02, décision #113, non constatés sur le matériel ; CA-8, CA-9, CA-5 et CA-15 : bandeau d'état en 30 px sur une ligne, nom tronqué par « … », atténuation à la coupure en titre seul, précisés le 2026-12-03 (décision #115) et **implémentés et testés en natif le même jour (décision #116)**, dessin compilé en syntaxe contre LovyanGFX 1.3.0 et non constaté sur la dalle ; CA-6, CA-10 et CA-15 : cible 2 du jalon 2, décision #118, implémentés et testés en natif le 2026-12-04, décision #120, dessin non constaté) |
| [US-FW-013](US-FW-013-resultat-dune-question.md) | Résultat d'une question | Rendu | US-011, US-012 (`question_result` émis au 2026-11-30 ; `player_answer` d'un joueur sans réponse = `null` ; CA-4 et gain de CA-7 repoussés par #102, **rouverts par #118**) | Partielle (jalon 2, décision #118 : CA-2, CA-4, CA-5, CA-6, CA-12, CA-13 implémentés en cible 3, décision #121, dessin non constaté ; CA-7 avec gain, CA-8, CA-9, CA-11, CA-14 implémentés en cible 4, décision #122 : bandeau d'état, « Bonne réponse » et réponse attendue, dessin non constaté ; en-têtes en 38 px) |
| [US-FW-014](US-FW-014-reactions-du-personnage.md) | Réactions du personnage | Rendu | US-011, US-012 (`question_result` et `buzz_invalidated` émis au 2026-11-30 ; aucun champ pour le personnage, fixé par buzzer) | Partielle |
| [US-FW-015](US-FW-015-coupure-elimination-et-refus-a-lecran.md) | Coupure, élimination et refus à l'écran | Rendu | Aucun message : événements réseau ; `401` du login (US-003 CA-8), fermetures (US-009 CA-7 à CA-13) | Partielle |
| [US-FW-016](US-FW-016-animer-lecran.md) | Animer l'écran | Rendu | — | Partielle |
| [US-FW-017](US-FW-017-classement-intermediaire.md) | Classement intermédiaire | Rendu | US-014 (`intermediate_ranking` : aucune occurrence dans `src/` du hub au 2026-11-22 ; aucun message ne dit au buzzer quel participant il est) | Partielle |
| [US-FW-018](US-FW-018-classement-final-et-fin-de-partie.md) | Classement final et fin de partie | Rendu | US-011 CA-31 (`game_completed` : émis au 2026-11-30, un seul message, un seul déclencheur ; `game_end` et « Merci d’avoir joué ! » repoussés, décision #100 ; aucun message ne dit au buzzer quel participant il est) | Partielle (recadrée sur `game_completed` ; CA-1 à CA-6 tenus en natif, CA-7 en partie, CA-9 implémenté au 2026-11-30, décision #104, constaté sur la dalle le 2026-12-05 de 1 à 8 joueurs sans écart : cible 5 du jalon 2, décision #118) |
| [US-FW-019](US-FW-019-attente-du-maitre-et-presentation-de-la-partie.md) | Attente du maître du jeu et présentation de la partie | Rendu | `game_started` : un message à ajouter au contrat (aucune occurrence dans `src/` du hub au 2026-11-22 ; D4 n'a besoin d'aucun message : c'est l'écran d'`auth_success`, US-009 CA-6 ; aucun message ne dit au buzzer quel participant il est) | Partielle |
| [US-FW-020](US-FW-020-photo-ou-son-avant-une-question.md) | Photo ou son avant une question | Rendu | `question_media` : un message à ajouter au contrat (aucune occurrence dans `src/` du hub au 2026-11-22 ; le hub ne sert aucun fichier : US-016 non implémentée ; la lecture du son relève de US-FW-021) | Partielle |
| [US-FW-021](US-FW-021-sons.md) | Sons | Son | US-018 et US-017 (`play_system_sound`, `play_sound_url` : aucune occurrence dans `src/` du hub au 2026-11-22 ; le hub ne sert aucun fichier : US-016 et US-017 non implémentées ; le son d'une question passe par `question_media`, message à ajouter : US-FW-020) | Partielle |
| [US-FW-022](US-FW-022-parametrage-par-nfc-ou-qr-code.md) | Paramétrage par NFC ou QR code | Rendu | Aucun message (écran local) ; hub lu à `ed6bd31` : aucun point d'accès ni message de configuration | Partielle (écran D6 dormant, CA-1 à CA-6 ; canal, NFC, déclencheur, contenu du QR reportés) |

Les numéros d'US du hub viennent du CDC et de `DEBTS.md` ; ils sont à confirmer à la rédaction de chaque US.

## Correspondance CDC → US

Table de migration : le CDC n'est supprimé que lorsque chaque ligne est couverte par une US rédigée. ✅ marque la part déjà rédigée dans une US ; les destinations sans ✅ restent à rédiger.

| Section du CDC | Destination |
|---|---|
| §0 Note de passation | Supprimée (périmée, dette « CDC §0 et §11 périmés ») |
| §1 Principe directeur, §2 Matériel | Ce fichier |
| §3 Mécanique d'appui | ✅ US-FW-001 (détection, famille et valeur) ; appui d'une famille non armée ignoré : ✅ US-FW-002 (MCQ, Inerte, Éliminé), ✅ US-FW-003 (SPEED) ; zones tactiles actives seulement sur l'écran des propositions : ✅ US-FW-011 (CA-13) ; message non reconnu, invalide ou `error` ignoré : ✅ US-FW-004 (CA-6, CA-7) ; anti-rebond : constat reporté (`DEBTS.md`) |
| §4.1 Mode Inerte | ✅ US-FW-002 (CA-8, appuis ignorés, tous modes) ; appui du bouton rouge en Inerte : ✅ US-FW-003 |
| §4.2 Modes armés MCQ | ✅ US-FW-002 |
| §4.3 Modes armés SPEED (dont ré-armement) | ✅ US-FW-003 |
| §4.4 Mode Éliminé | ✅ US-FW-006 (CA-3, CA-4, CA-9 : silence total ; CA-10 : réseau arrêté, logique testée ; `src/` compilé (build `esp32`) et arrêt du réseau constaté côté hub le 2026-11-24 (un hub arrêté puis relancé ne revoit plus le buzzer) ; non constatés : la durée de l'élimination, la fermeture vue côté hub après un `401` en reconnexion, aucun journal série) ; appui ignoré en Éliminé : ✅ US-FW-002 (CA-9, câblé par US-FW-006 CA-9) ; écran « Hors jeu » : ✅ US-FW-015 (CA-8, CA-12) |
| §5 Reconnexion WiFi | ✅ US-FW-006 (CA-1 à CA-6 : compteur, perte initiale exclue ; CA-7 : un connect raté compte, logique testée ; CA-8 : intervalle de 5 s) ; la lecture du connect raté (raison de fermeture de la bibliothèque, `src/`) n'est pas testée en natif et le correctif du double compte (2026-11-24) n'est pas constaté sur le matériel ; l'intervalle n'est pas constaté |
| §6 Table de transitions | ✅ lignes MCQ, Inerte, « tout mode armé » et Éliminé-appui : US-FW-002 ; lignes SPEED : ✅ US-FW-003 ; passage en Éliminé : ✅ US-FW-006 (CA-3, CA-9) |
| §7 Recadrage du CSV | Supprimée (historique) ; écart « affichage progressif abandonné » : ✅ US-FW-011 (CA-2) |
| §8.1 Messages reçus et émis | ✅ US-FW-004 (lecture du type, rendu puis aiguillage, messages sans effet sur le mode, format de `auth`, `auth_refresh`, `answer`, `buzz`) ; armement et désarmement SPEED (`question_open`, `buzz_unlocked`, `buzz_locked`, `buzz_accepted`, `buzz_invalidated`, `buzz` émis) : ✅ US-FW-003 (dont CA-13, buzzer invalidé : implémenté et testé en natif, décisions #112 et #113, non constaté) ; `token_expiring_soon`, `token_expired`, `auth_refresh` : ✅ US-FW-007 (CA-1 à CA-9 : login frais non bloquant de 5 s au plus, un seul à la fois, aucun envoi sur échec, `401` ou délai dépassé, résultat après fermeture sans envoi, `auth_success` de réponse sans effet sur l'écran) ; `play_*` : ✅ US-FW-021 (CA-1 à CA-10 : son système ou jingle joué dans tout mode sauf Éliminé, message inexploitable ignoré, file de quatre sons, ambiance coupée par tout autre son, silence en Éliminé et à la perte de liaison, son d'un `question_media`, lecture impossible en silence, aucun son local, lecture non bloquante) |
| §8.2 Habillage commun | ✅ US-FW-009 (bandeau du haut : nom, titre, liaison, présence sur chaque écran) ; bandeau dès la mise sous tension : ✅ US-FW-010 (CA-1) ; points, rang et batterie : constats reportés (`DEBTS.md`) ; en-tête et chrono de la question à choix multiples : ✅ US-FW-011 (CA-3, CA-7, CA-8, CA-12), capsules : constat reporté (`DEBTS.md`) ; en-tête et chrono de la question de rapidité : ✅ US-FW-012 (CA-1 à CA-5), capsules : constat reporté (`DEBTS.md`) ; horloge et rafraîchissement du décompte local du chrono : ✅ US-FW-016 (CA-1, CA-2, CA-7, CA-10) |
| §8.2 Vocabulaire des effets d'écran | ✅ US-FW-016 (CA-1 à CA-10 : horloge, rafraîchissement à chaque tour, écran retenu et phase, redessin d'une région, clignotement à 1 Hz sans fin de la zone en évidence et des bandeaux « À toi ! » et « Validé ») ; chaque US de rendu pour ses autres effets ; « Zones masquées » d'office de la coupure, de « Hors jeu » et du refus : ✅ US-FW-015 (CA-3, CA-8, CA-9) ; zones masquées, actives et conservées, mise en évidence statique de la zone choisie (MCQ) : ✅ US-FW-011 (CA-10 à CA-13) ; « Zones masquées » de la question de rapidité : ✅ US-FW-012 (CA-14) ; clignotements : ✅ US-FW-016 (CA-4, CA-5, CA-9) |
| §8.2 Lignes init, `auth_success`, `game_resumed` | ✅ US-FW-010 (CA-1 à CA-7 : écran d'init statique, « Partie en cours » puis « En attente d’une question » sur deux lignes (décision #82, implémenté et testé en natif, pas constaté sur la dalle), enchaînement à la reconnexion, dessin ; l'écran de l'`auth_success` est « En attente du maître du jeu » depuis la décision #81 : ✅ US-FW-019, CA-1, implémenté et testé en natif, pas constaté sur la dalle ; il a remplacé « Connecté ») ; anneau, icônes, bandeau « Connexion… » clignotant et logo qui vibre : constats reportés (US-FW-016) |
| §8.2 Lignes `question_title`, `question_choices`, `timer_tick`, `timer_end`, `answer_received`, appui local MCQ | ✅ US-FW-011 (CA-1 à CA-15 : titre, propositions, en-tête, chrono à la seconde recalé au tick, « Trop tard », appui local, « Réponse enregistrée », zones tactiles, dessin) ; mise en évidence de la bonne réponse : ✅ US-FW-013 (CA-3) |
| §8.2 Lignes `question_open`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked`, appui local SPEED | ✅ US-FW-012 (CA-1 à CA-17 : écran d'ouverture, chrono, `timer_tick` et `timer_end` du SPEED, appui local, « À toi ! » et « X a buzzé » (bandeau en 30 px sur une ligne, nom tronqué : précisés par la décision #115, implémentés et testés en natif par la décision #116, dessin non constaté), élimination conservée par un invalidé (CA-17, décisions #112 et #113 : testé en natif, non constaté), réouverture, état retenu dont « ce buzzer a buzzé », ignoré hors Inerte ; réaction R9 : ✅ US-FW-014 (CA-4), clignotement : ✅ US-FW-016 (CA-5)) ; titre de 250 caractères au plus, taille réduite s'il est long : ✅ US-FW-008 (CA-2, CA-6, CA-7) |
| §8.2 Lignes `question_result` | ✅ US-FW-013 (CA-1 à CA-14 : MCQ ou SPEED déduit du contenu, « Bonne réponse : B · Votre réponse : C » dans un en-tête de 60 px, zone de la bonne réponse en évidence, réponse fausse du joueur à double cadre, propositions retenues, SPEED « Validé · +N pts », « Raté », « Question terminée » et réponse attendue ; lit l'état « ce buzzer a buzzé » posé par ✅ US-FW-012 CA-7) ; réactions du personnage : ✅ US-FW-014 (CA-1 à CA-3) ; clignotements : ✅ US-FW-016 (CA-5) ; couleurs, points du bandeau : constats reportés |
| §8.2 Réactions du personnage | ✅ US-FW-014 (CA-1 à CA-11 : situation lue dans le message, tirage dans R1 à R5, R6 à R8 ou R10, R9 fixe sur `buzz_invalidated`, 2000 ms puis l'écran du message, interruption par tout message qui produit un écran, personnage fixé par buzzer, libellés, fond blanc et dessin) ; personnage par joueur, stockage des images, couleurs : constats reportés |
| §8.2 Lignes réseau (connexion perdue, Hors jeu, refus 401) | ✅ US-FW-015 (CA-1 à CA-13 : bandeau rouge « Tentative N/3 » sur le dernier écran atténué, appuis ignorés et mode conservé pendant la coupure, « Hors jeu » terminal, « Connexion refusée » au démarrage et en reconnexion, dessin) ; logique du refus : ✅ US-FW-005 (CA-5), ✅ US-FW-006 (CA-11, refus en reconnexion) ; couleurs, habillage, durée de la panne, mode armé après la reconnexion : constats reportés (`DEBTS.md`) |
| §8.2 Lignes `play_sound_url`, `play_system_sound` | ✅ US-FW-021 (CA-1 à CA-13 : colonne Son, écran inchangé ; sons système en WAV dans LittleFS, jingle en flux HTTP, haut-parleur I²S) ; contrat hub, haut-parleur sur le schéma, fichiers audio, bibliothèque, volume : constats reportés (`DEBTS.md`) |
| §9 Démarrage et connexion initiale | ✅ US-FW-005 (séquence, login, refus `401`, `auth` frais, `auth_success`, appui pendant l'init) ; rendu d'init : ✅ US-FW-010 (CA-1, CA-2) ; articulation avec le compteur : ✅ US-FW-005 (CA-10, armement) et ✅ US-FW-006 (CA-1, CA-2 consommation) |
| §10 Points ouverts (NFC, son du feedback local) | ✅ son du feedback local : US-FW-021 (CA-9, aucun son local, décision #64) ; NFC : écran D6 seul, ✅ US-FW-022 (CA-1 à CA-6, décision #65) ; canal, module NFC, déclencheur et contenu du QR : constats reportés |
| §11 Prochaine étape TDD | Supprimée (périmée) |

Hors CDC, issus des maquettes (`docs/mockups/`) et de `DEBTS.md` : classements (le classement intermédiaire est rédigé : ✅ US-FW-017, CA-1 à CA-7 : lecture du message, écran de sept lignes au plus, ignoré par un buzzer armé, temps et nom ; reconnaissance de la ligne du joueur, 8e au 10e joueur, couleurs : constats reportés (`DEBTS.md`) ; le classement final et la fin de partie sont rédigés (recadrés le 2026-11-30, décision #100 : message `game_completed`, podium seul, CA-8 et CA-10 repoussés) : ✅ US-FW-018, CA-1 à CA-7 et CA-9 : podium de 1 à 3 marches, affiché dans tous les modes sauf Éliminé et désarmant, sans minuterie (CA-8 et CA-10, l'écran « Merci d’avoir joué ! », sont repoussés par la décision #100, non cochés) ; place du joueur, contrat hub des deux messages, couleurs, reconnexion après la fin : constats reportés (`DEBTS.md`)), l'attente du maître du jeu et la présentation de la partie sont rédigées : ✅ US-FW-019, CA-1 à CA-8 : écran de l'`auth_success` remplaçant « Connecté », écran de `game_started` (nom du quiz, questions, joueurs assignés), rendu dans tous les modes sauf Éliminé et désarmant, sans minuterie ; contrat hub de `game_started`, habillage, « #08 » et thème, nom du participant : constats reportés (`DEBTS.md`)), la photo ou le son avant une question sont rédigés : ✅ US-FW-020, CA-1 à CA-10 : message `question_media` (proposé), écran d'attente « Question N » puis photo (JPEG baseline ou PNG), écran « Écoute bien ! », ignorés par un buzzer armé, sans minuterie ; lecture du son : ✅ US-FW-021, CA-7 : l'`url` d'un `question_media` de type son est lue comme un jingle, muette si le buzzer est armé ; contrat hub, service des fichiers, formats, habillage et thème : constats reportés (`DEBTS.md`), avatar par joueur ; l'écran de configuration est rédigé : ✅ US-FW-022, CA-1 à CA-6 : D6 « Configuration » et QR depuis une chaîne fournie (1 à 321 octets), zones masquées, appui sans effet, code dormant ; canal d'appairage, module NFC, déclencheur, contenu du QR, engrenage et bandeau : constats reportés (`DEBTS.md`). Ils alimentent US-FW-014, US-FW-019, US-FW-020, US-FW-021 et US-FW-022.
