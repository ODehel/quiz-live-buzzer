# Spécifications du firmware buzzer : index des user stories

> Ce dossier remplace progressivement `docs/CDC-FIRMWARE-BUZZER.md`. Le CDC reste en lecture seule jusqu'à ce que chaque section soit rédigée dans une US ; il est alors supprimé, avec `docs/Quiz Buzzer Game - Liste des états.csv` (son origine), dans une session `docs(specs)` dédiée.

## Jalon « première partie réelle »

Un seul buzzer physique joue une partie complète (10 questions, 6 QCM et 4 SPEED) contre le hub réel, piloté par Angular, jusqu'au classement final : [JALON-premiere-partie-reelle.md](JALON-premiere-partie-reelle.md) (décisions #99 à #102 ; tranche 3 : #108 à #110). Il dit quels CA des US ci-dessous sont nécessaires, lesquels sont repoussés, et dans quel ordre livrer les tranches. Livré en code et en smoke (le rendu plein écran, puis les bandeaux et l'écran d'ouverture de la rapidité) ; les smoke des PR #166, #167 et #169 ne sont pas joués.

## Jalon « rendu cible de la partie »

Après le jalon 1 : la mise en page cible des maquettes, en monochrome, pour les écrans d'une partie jouée par un buzzer physique et un buzzer simulé contre le hub réel : [JALON-rendu-cible-de-la-partie.md](JALON-rendu-cible-de-la-partie.md) (décision #118). Cinq tranches : l'accusé « Réponse enregistrée » (US-FW-011 CA-12), « Buzz envoyé » et l'élimination sur deux lignes (US-FW-012 CA-6, CA-10, CA-15), le résultat MCQ (US-FW-013 CA-2, CA-4, CA-5, CA-6, CA-13), le résultat SPEED en bandeau d'état avec gain (US-FW-013 CA-7 à CA-9, CA-11, CA-14), le constat du podium de 1 à 8 joueurs (US-FW-018 CA-4, CA-9 ; fait le 2026-12-05, aucun écart : jalon terminé). Hors jalon : capsules, chrono, `timer_tick`, `game_started`, `intermediate_ranking`, `game_end`, couleurs, réactions, animations. Il rouvre la décision #102 (double cadre et gain).

## Jalon « écrans des maquettes »

Après le jalon 2 : la **palette et les formes statiques** des maquettes (décision #55 rouverte), géométrie gardée (60 px, Oswald 30, 38 et 48 px), pour les écrans joignables avec le hub actuel (`start-01` à `start-04`, `qcm-*`, `speed-*`, `fail-*`, `rank-02`), un seul buzzer physique : [JALON-ecrans-des-maquettes.md](JALON-ecrans-des-maquettes.md) (décision #128). Fond `#5228d4`, bandeau du haut `#25107f`, en-têtes `#4a27d6`, états allumés en or, lignes secondaires en lavande (rouvre #88), podium aux couleurs de la maquette. Six tranches, palette d'abord : les écrans de résultat et de retour avec le socle commun ; la question et ses propositions ; « Trop tard » sous l'en-tête ; l'ouverture, « À toi ! » et « X a buzzé » ; l'init, D3 et D4 ; le constat de la géométrie fine sur la dalle. Les points de rendu S1 à S9 sont tranchés (décision #129, S8 hors jalon : Oswald gardé). Les six tranches sont faites, constat sur la dalle compris (décisions #130 à #136). Hors jalon : `start-05` et `rank-01*` (repris par le jalon « ambiance de partie » ci-dessous), `rank-03`, `pre-*`, variantes « urgent », capsules, chrono, réactions, animations, avatars, batterie, configuration, logo de l'init.

## Jalon « ambiance de partie »

Après le jalon 3 (terminé) : deux écrans, pour une vraie soirée avec un seul buzzer : [JALON-ambiance-de-partie.md](JALON-ambiance-de-partie.md) (décision #137, cadrage du 2026-12-06, jalon transverse hub, Angular et firmware ; ce dossier porte la part firmware). **`start-05`** (US-FW-019, D5, `game_started`) : nom du quiz en blanc 48 px et « N questions » en lavande 38 px sur le fond violet, sans anneau ni capsule, ni nombre de joueurs (`player_count` retiré), tenu par le maître du jeu jusqu'à la première question, sans minuteur. **`rank-01`** (US-FW-017, `intermediate_ranking`) : réécrite en trois lignes dans le style de la maquette (cercle or, argent, orange, rang du hub, nom, score) plus la ligne du buzzer s'il est hors podium, le buzzer étant reconnu par `buzzer_username` (nouveau champ du contrat hub) comparé à l'`username` d'`auth_success` ; distincte du podium final (US-FW-018) ; sans minuteur, sur action du maître. Trois tranches : cette documentation ; `feat(rendering): show the game start like the mockup` ; `feat(rendering): show the intermediate ranking like the mockup` (smoke oui). Hors jalon : `game_end` et `rank-03` (lot B), `question_media` et `pre-*` (lot C, après un CrowPanel Advanced), plusieurs vrais buzzers, classement automatique. Les deux écrans sont implémentés et le hub émet les deux messages.

## Jalon « images et sons »

Après l'ambiance de partie : le buzzer devient audible puis illustré, en trois lots (A sons système, B photo avant une question, C jingles et son d'une question) : [JALON-images-et-sons.md](JALON-images-et-sons.md) (décision #144, cadrage du 2026-12-06, jalon transverse ; ce dossier porte la part firmware). Budget flash et PSRAM estimé, lecteur WAV maison pour le lot A.

Spike de rendu, hors jalon : [SPIKE-polices-et-formes-lissees.md](SPIKE-polices-et-formes-lissees.md) (décision #138, polices VLW et formes lissées sur le Basic, avant les tranches 2 et 3 du jalon ambiance ; décision de généralisation le 2026-12-06, décision #141, §10).

## Principes directeurs

Le buzzer est un **exécutant piloté par le serveur** : le hub Node.js est le chef d'orchestre. Le buzzer n'initie rien de lui-même, à trois exceptions près, toutes locales :

1. le **feedback immédiat** (écran seul : aucun son local, US-FW-021 CA-9) lors d'un appui armé, pour éviter la latence réseau ;
2. l'**auto-verrouillage** après un appui armé (lock-first) ;
3. la **reconnexion** au hub après une coupure, sans limite d'essais (US-FW-006).

Frontière d'architecture : la **logique pure** vit dans `lib/` (testable en natif, sans dépendance matérielle) ; les **adaptateurs matériels** vivent dans `src/` (validés au smoke test), derrière des abstractions.

## Matériel par buzzer

| Composant | Rôle |
|---|---|
| Écran LCD tactile | Affichage piloté par le serveur ; zones tactiles A–D pour répondre en mode MCQ |
| Un gros bouton rouge « buzz » (sans LED intégrée) | Réponse en mode SPEED |
| Haut-parleurs | Restitution sonore |
| WiFi / WebSocket | Communication avec le hub (réseau local uniquement) |
| Bluetooth basse consommation | Appairage depuis Angular (Wi-Fi, compte) tant que le buzzer n'a pas de hub : US-FW-024, décision #239 |
| Point d'accès Wi-Fi du buzzer | **Retiré** (décision #262) : remplacé par le Bluetooth depuis Angular (US-FW-024) et la découverte du hub (US-FW-023). Le module NFC du CDC §2 est abandonné (absent de la carte) |

Le buzzer ne compte qu'un seul bouton physique, le bouton rouge (`DECISIONS.md` #1). Il n'y a ni boutons A–D ni LED.

Boîtier imprimé en 3D pour le CrowPanel Advance 5.0 : cahier des charges dans [`hardware/enclosure/CDC-boitier.md`](../../hardware/enclosure/CDC-boitier.md) (décisions #146, forme et bouton révisés en #149, disposition et renforts arrêtés en #150).

## Statuts et couches

| Statut | Sens |
|---|---|
| Implémentée | Le comportement existe dans le code ; l'US le spécifie, les CA sont à rédiger depuis le réel |
| Partielle | Une partie est implémentée ; le reste est en dette (`DEBTS.md`) |
| Non implémentée | Les CA sont rédigés, aucun n'est tenu : le joueur ne voit ni n'entend rien de cette US |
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
| [US-FW-002](US-FW-002-repondre-a-une-question-a-choix-multiples.md) | Répondre à une question à choix multiples | Logique | US-011 | Implémentée (CA-10 et CA-11 non constatés sur le matériel) |
| [US-FW-003](US-FW-003-buzzer-sur-une-question-de-rapidite.md) | Buzzer sur une question de rapidité | Logique | US-012 | Implémentée (CA-11 et CA-13 non constatés sur le matériel) |
| [US-FW-004](US-FW-004-dialoguer-avec-le-hub.md) | Dialoguer avec le hub | Logique | US-009, US-011, US-012, US-021 | Implémentée |
| [US-FW-005](US-FW-005-demarrer-et-sauthentifier.md) | Démarrer et s'authentifier | Logique | US-003, US-009, US-023 | Implémentée (`400` au login, Wi-Fi coupé pendant les réessais et `POST` borné à constater) |
| [US-FW-006](US-FW-006-se-reconnecter-ou-etre-elimine.md) | Se reconnecter jusqu'au retour du hub | Logique | US-009, US-019 | Implémentée (CA-13 à constater sur l'Advance) |
| [US-FW-007](US-FW-007-garder-la-session-ouverte.md) | Garder la session ouverte | Logique | US-021 | Implémentée (renouvellement à constater contre le vrai hub) |
| [US-FW-008](US-FW-008-afficher-des-textes-lisibles.md) | Afficher des textes lisibles | Rendu | — | Implémentée (texte coupé par « … » dans sa zone, proposition gardée sur une ligne et `?` dans un nom à constater sur la dalle) |
| [US-FW-009](US-FW-009-bandeau-du-haut.md) | Bandeau du haut | Rendu | US-009, US-010, US-019 | Implémentée (écart de 10 px avant le titre et couleurs 5 à 9 à constater sur la dalle) |
| [US-FW-010](US-FW-010-ecrans-dinit-et-dattente.md) | Écrans d'init et d'attente | Rendu | US-009, US-019 (`game_resumed`, émis) ; l'écran de l'`auth_success` est D4 (US-FW-019 CA-1, décision #81) | Implémentée (retour de l'init quand le Wi-Fi est rejoint et D3 contre le vrai hub à constater) |
| [US-FW-011](US-FW-011-question-a-choix-multiples-a-lecran.md) | Question à choix multiples à l'écran | Rendu | US-011 (`question_title`, `question_choices`, `timer_tick`, `timer_end`, `answer_received` : tous émis) | Implémentée (CA-1 à CA-15 testés en natif, dessin vu sur la dalle ; restent deux couleurs du choix du joueur à voir, décision #285) |
| [US-FW-012](US-FW-012-question-de-rapidite-a-lecran.md) | Question de rapidité à l'écran | Rendu | US-012 du hub (`question_open`, `timer_tick`, `timer_end`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked` : tous émis) | Implémentée (CA-1 à CA-17 testés en natif, dessin vu sur la dalle ; restent à constater le chrono figé sur « Buzz envoyé », le temps sur « À toi ! » et l'élimination gardée par un invalidé, décision #285) |
| [US-FW-013](US-FW-013-resultat-dune-question.md) | Résultat d'une question | Rendu | US-011, US-012 (`question_result` émis ; `player_answer` d'un joueur sans réponse = `null`) | Implémentée (CA-1 à CA-14 testés en natif, dessin vu sur la dalle, décision #285) |
| [US-FW-014](US-FW-014-reactions-du-personnage.md) | Réactions du personnage | Rendu | US-011, US-012 (`question_result` et `buzz_invalidated` émis au 2026-11-30 ; aucun champ de message pour le personnage, réglé par buzzer à l'appairage, décision #292) | **Non implémentée** : CA-1 à CA-12 rédigés, aucun tenu ; l'écran du résultat ou de l'élimination s'affiche d'emblée (décision #276) |
| [US-FW-015](US-FW-015-coupure-elimination-et-refus-a-lecran.md) | Coupure et refus à l'écran | Rendu | Aucun message : événements réseau ; `401` du login (US-003 CA-8), fermetures (US-009 CA-7 à CA-13) | Partielle (tout sauf CA-5, la coupure pendant une réaction, qui attend US-FW-014 ; CA-8 et CA-12 retirés, décision #264) |
| [US-FW-016](US-FW-016-animer-lecran.md) | Animer l'écran | Rendu | — | Partielle (tout sauf la fin d'une réaction dans CA-7, qui attend US-FW-014 ; clignotement des bandeaux à constater sur la dalle) |
| [US-FW-017](US-FW-017-classement-intermediaire.md) | Classement intermédiaire | Rendu | US-014 (`intermediate_ranking`, `buzzer_username` par ligne) ; US-010 CA-68 ; US-019 CA-50 (rejeu) | Implémentée (CA-1 à CA-10) |
| [US-FW-018](US-FW-018-classement-final-et-fin-de-partie.md) | Classement final et fin de partie | Rendu | US-011 CA-31 (`game_completed`, `buzzer_username` par ligne) ; US-019 CA-54 (rejeu) ; `game_end` non émis | Partielle (podium implémenté, sauf la part « réaction » de CA-7 ; CA-8 et CA-10, « Merci d’avoir joué ! », repoussés, décision #100) |
| [US-FW-019](US-FW-019-attente-du-maitre-et-presentation-de-la-partie.md) | Attente du maître du jeu et présentation de la partie | Rendu | `game_started` `{quiz_name, question_count}` : un message à ajouter au contrat (non émis au 2026-12-06, hub `7295620` ; D4 n'a besoin d'aucun message : c'est l'écran d'`auth_success`, US-009 CA-6 ; aucun message ne dit au buzzer quel participant il est) | Partielle (jalon 3 « écrans des maquettes », décision #128 : CA-1, CA-8 pour D4 implémentés par la tranche 5, décision #134, constatés à l'œil le 2026-12-06 ; D5 : CA-2, CA-3, CA-5, CA-8 réécrits le 2026-12-06, décision #137, sans `player_count` ; jalon « ambiance de partie », tranche 2 ; rien de D5 implémenté) |
| [US-FW-020](US-FW-020-photo-ou-son-avant-une-question.md) | Photo ou son avant une question | Rendu | `question_media` : un message à ajouter au contrat (aucune occurrence dans `src/` du hub au 2026-11-22 ; le hub ne sert aucun fichier : US-016 non implémentée ; la lecture du son relève de US-FW-021) | Partielle |
| [US-FW-021](US-FW-021-sons.md) | Sons | Son | US-018 et US-017 (`play_system_sound`, `play_sound_url` : aucune occurrence dans `src/` du hub au 2026-11-22 ; le hub ne sert aucun fichier : US-016 et US-017 non implémentées ; le son d'une question passe par `question_media`, message à ajouter : US-FW-020) | Partielle |
| [US-FW-022](US-FW-022-parametrage-par-point-dacces.md) | Paramétrage par point d'accès | Logique et rendu | Aucun message ; compte de US-002 (hub lu à `ed6bd31`) | Tenue pour ce qui en reste (décision #262) : configuration à cinq champs (dont l'empreinte du hub, US-FW-025), attente du Wi-Fi sans fin, écran d'appairage sans configuration valide, rien de compilé (CA-7 à CA-9, CA-11, CA-17, CA-18) ; page, point d'accès, QR et bouton tenu **retirés** (CA-1 à CA-6, CA-10, CA-12 à CA-16). Constaté sur l'Advance (smoke test du 2026-12-27) |
| [US-FW-023](US-FW-023-trouver-le-hub-sur-le-reseau.md) | Trouver le hub sur le réseau | Logique et adaptateur | US-023 (réponse UDP, port 47 000) | Implémentée (Wi-Fi perdu pendant la recherche, CA-8 et CA-9 à constater) |
| [US-FW-024](US-FW-024-appairage-bluetooth-depuis-angular.md) | Appairage Bluetooth depuis Angular | Logique, adaptateur et rendu | Aucun message du hub ; écran « Buzzers › Ajouter » d'Angular (Web Bluetooth) | CA-1 à CA-11 tenus (décision #262, NimBLE-Arduino 2.6.1 sur les deux cartes) ; constatés sur l'Advance (smoke test du 2026-12-27). `hubFingerprint` lu et enregistré depuis US-FW-025 |
| [US-FW-025](US-FW-025-parler-au-hub-en-https.md) | Parler au hub en HTTPS | Logique et adaptateur | TLS, certificat auto-signé et empreinte publiée (US-024 du hub) ; empreinte transmise par Angular (US-ANG-013) | CA-1 à CA-9 implémentés (décision #263), constatés sur l'Advance le 2026-12-28 (CA-6 par tests natifs) ; le Basic n'est que compilé |

Les numéros d'US du hub viennent du CDC et de `DEBTS.md` ; ils sont à confirmer à la rédaction de chaque US.

## Correspondance CDC → US

Table de migration : le CDC n'est supprimé que lorsque chaque ligne est couverte par une US rédigée. ✅ marque la part déjà **rédigée** dans une US, pas la part livrée : le statut de l'US, dans l'index ci-dessus, dit ce qui est dans le code. Les destinations sans ✅ restent à rédiger.

| Section du CDC | Destination |
|---|---|
| §0 Note de passation | Supprimée (périmée, dette « CDC §0 et §11 périmés ») |
| §1 Principe directeur, §2 Matériel | Ce fichier |
| §3 Mécanique d'appui | ✅ US-FW-001 (détection, famille et valeur) ; appui d'une famille non armée ignoré : ✅ US-FW-002 (MCQ, Inerte), ✅ US-FW-003 (SPEED) ; zones tactiles actives seulement sur l'écran des propositions : ✅ US-FW-011 (CA-13) ; message non reconnu, invalide ou `error` ignoré : ✅ US-FW-004 (CA-6, CA-7) ; anti-rebond du bouton rouge : ✅ US-FW-001 CA-9 (décision #202) |
| §4.1 Mode Inerte | ✅ US-FW-002 (CA-8, appuis ignorés, tous modes) ; appui du bouton rouge en Inerte : ✅ US-FW-003 |
| §4.2 Modes armés MCQ | ✅ US-FW-002 |
| §4.3 Modes armés SPEED (dont ré-armement) | ✅ US-FW-003 |
| §4.4 Mode Éliminé | *Retiré* (décision #264) : une coupure n'a plus de fin prévue ; arrêt sur `401` ou `400` : ✅ US-FW-006 (CA-10, CA-11) |
| §5 Reconnexion | ✅ US-FW-006 (CA-1, CA-5 à CA-7 : réessai sans limite, logique testée ; CA-8 : intervalle de 5 s ; CA-12 : hub muet coupé environ 21 s après, réglage testé, coupure constatée sur l'Advance ; CA-13 : hub revenu à une autre adresse, logique testée, à constater) |
| §6 Table de transitions | ✅ lignes MCQ, Inerte et « tout mode armé » : US-FW-002 ; lignes SPEED : ✅ US-FW-003 ; coupure et retour : ✅ US-FW-006 (CA-6, CA-7), US-FW-015 (CA-4, CA-7) |
| §7 Recadrage du CSV | Supprimée (historique) ; écart « affichage progressif abandonné » : ✅ US-FW-011 (CA-2) |
| §8.1 Messages reçus et émis | ✅ US-FW-004 (lecture du type, rendu puis aiguillage, messages sans effet sur le mode, format de `auth`, `auth_refresh`, `answer`, `buzz`) ; armement et désarmement SPEED (`question_open`, `buzz_unlocked`, `buzz_locked`, `buzz_accepted`, `buzz_invalidated`, `buzz` émis) : ✅ US-FW-003 (dont CA-13, buzzer invalidé : implémenté et testé en natif, décisions #112 et #113, non constaté) ; `token_expiring_soon`, `token_expired`, `auth_refresh` : ✅ US-FW-007 (CA-1 à CA-9 : login frais non bloquant de 5 s au plus, un seul à la fois, aucun envoi sur échec, `401` ou délai dépassé, résultat après fermeture sans envoi, `auth_success` de réponse sans effet sur l'écran) ; `play_*` : ✅ US-FW-021 (CA-1 à CA-10 : son système ou jingle joué dans tout mode, message inexploitable ignoré, file de quatre sons, ambiance coupée par tout autre son et sautée si un son attend derrière elle (non tenu, décision #152), silence à la perte de liaison, son d'un `question_media`, lecture impossible en silence, aucun son local, lecture non bloquante) |
| §8.2 Habillage commun | ✅ US-FW-009 (bandeau du haut : nom, titre, liaison, présence sur chaque écran) ; bandeau dès la mise sous tension : ✅ US-FW-010 (CA-1) ; points, rang et batterie : constats reportés (`DEBTS.md`) ; en-tête et chrono de la question à choix multiples : ✅ US-FW-011 (CA-3, CA-7, CA-8, CA-12 ; chrono rouvert et précisé par la décision #246 : source, arrondi, rose à 5 s, région), capsules : constat reporté (`DEBTS.md`) ; en-tête et chrono de la question de rapidité : ✅ US-FW-012 (CA-1 à CA-5 ; chrono figé sur « Buzz envoyé », décision #246), capsules : constat reporté (`DEBTS.md`) ; horloge et rafraîchissement du décompte local du chrono : ✅ US-FW-016 (CA-1, CA-2, CA-7, CA-10) |
| §8.2 Vocabulaire des effets d'écran | ✅ US-FW-016 (CA-1 à CA-10 : horloge, rafraîchissement à chaque tour, écran retenu et phase, redessin d'une région, clignotement à 1 Hz sans fin de la zone en évidence et des bandeaux « À toi ! » et « Validé ») ; chaque US de rendu pour ses autres effets ; « Zones masquées » d'office de la coupure et du refus : ✅ US-FW-015 (CA-3, CA-9) ; zones masquées, actives et conservées, mise en évidence statique de la zone choisie (MCQ) : ✅ US-FW-011 (CA-10 à CA-13) ; « Zones masquées » de la question de rapidité : ✅ US-FW-012 (CA-14) ; clignotements : ✅ US-FW-016 (CA-4, CA-5, CA-9) |
| §8.2 Lignes init, `auth_success`, `game_resumed` | ✅ US-FW-010 (CA-1 à CA-7 : écran d'init statique, « Partie en cours » puis « En attente d’une question » (vu sur la dalle le 2026-12-06), enchaînement à la reconnexion, dessin ; l'écran de l'`auth_success` est « En attente du maître du jeu » depuis la décision #81 : ✅ US-FW-019, CA-1, vu sur la dalle le 2026-12-06 ; il a remplacé « Connecté ») ; anneau, icônes, bandeau « Connexion… » clignotant et logo qui vibre : constats reportés (US-FW-016) |
| §8.2 Lignes `question_title`, `question_choices`, `timer_tick`, `timer_end`, `answer_received`, appui local MCQ | ✅ US-FW-011 (CA-1 à CA-15 : titre, propositions, en-tête, chrono à la seconde (décision #246 : départ à `remaining_seconds` ou `time_limit`, recalage au tick, actif depuis la décision #259), « Trop tard », appui local, « Réponse enregistrée », zones tactiles, dessin) ; mise en évidence de la bonne réponse : ✅ US-FW-013 (CA-3) |
| §8.2 Lignes `question_open`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked`, appui local SPEED | ✅ US-FW-012 (CA-1 à CA-17 : écran d'ouverture, chrono (figé sur « Buzz envoyé », décision #246), `timer_tick` et `timer_end` du SPEED, appui local, « À toi ! » et « X a buzzé » (bandeau en 30 px sur une ligne, nom tronqué : décisions #115 et #116), élimination conservée par un invalidé (CA-17, décisions #112 et #113 : testé en natif, non constaté), réouverture, état retenu dont « ce buzzer a buzzé », ignoré hors Inerte ; réaction R9 : ✅ US-FW-014 (CA-4, rédigé, **non implémenté**), clignotement : ✅ US-FW-016 (CA-5)) ; titre de 250 caractères au plus, taille réduite s'il est long : ✅ US-FW-008 (CA-2, CA-6, CA-7) |
| §8.2 Lignes `question_result` | ✅ US-FW-013 (CA-1 à CA-14 : MCQ ou SPEED déduit du contenu, « Bonne réponse : B · Votre réponse : C » dans un en-tête de 60 px, zone de la bonne réponse en évidence, réponse du joueur marquée « Ton choix », propositions retenues, SPEED « Validé · +N pts », « Raté », « Question terminée » et réponse attendue ; lit l'état « ce buzzer a buzzé » posé par ✅ US-FW-012 CA-7) ; réactions du personnage : ✅ US-FW-014 (CA-1 à CA-3, rédigés, **non implémentés**) ; clignotements : ✅ US-FW-016 (CA-5) ; points du bandeau : constat reporté |
| §8.2 Réactions du personnage | ✅ US-FW-014 (rédigée, **non implémentée** ; CA-1 à CA-12 : situation lue dans le message, tirage dans R1 à R5, R6 à R8 ou R10, R9 fixe sur `buzz_invalidated`, 2000 ms puis l'écran du message, interruption par tout message qui produit un écran, personnage réglé par buzzer à l'appairage Bluetooth, libellés, fond blanc, dessin, images dans la partition `spiffs` de l'Advance, pas de réactions sur le Basic) ; personnage par joueur, mesure du décodage des images, couleurs : constats reportés |
| §8.2 Lignes réseau (connexion perdue, refus 401) | ✅ US-FW-015 (CA-1 à CA-13 : bandeau rouge « Reconnexion… » sur le dernier écran atténué, appuis ignorés et mode conservé pendant la coupure, « Connexion refusée » au démarrage et en reconnexion, dessin) ; logique du refus : ✅ US-FW-005 (CA-5), ✅ US-FW-006 (CA-11, refus en reconnexion) ; couleurs de la maquette implémentées ; habillage : constats reportés (`DEBTS.md`) |
| §8.2 Lignes `play_sound_url`, `play_system_sound` | ✅ US-FW-021 (CA-1 à CA-13 : colonne Son, écran inchangé ; sons système en WAV dans LittleFS, jingle et son d'une question en flux HTTPS WAV avec le jeton du buzzer (PCM 16 bits, mono ou stéréo, 8 à 48 kHz, décision #152), haut-parleur I²S) ; contrat hub, haut-parleur sur le schéma, fichiers audio, lecteur maison, volume, jeton à l'échéance : constats reportés (`DEBTS.md`) |
| §9 Démarrage et connexion initiale | ✅ US-FW-005 (séquence, login, refus `401`, `auth`, `auth_success`, appui pendant l'init) ; rendu d'init : ✅ US-FW-010 (CA-1, CA-2) ; connexion perdue avant le premier `auth_success` : ✅ US-FW-005 (CA-10) et ✅ US-FW-006 (CA-1) |
| §10 Points ouverts (NFC, son du feedback local) | ✅ son du feedback local : US-FW-021 (CA-9, aucun son local, décision #64) ; paramétrage : ✅ US-FW-022 (CA-1 à CA-6, décision #65 ; CA-7 à CA-18, décision #231 : point d'accès du buzzer et page web, le NFC est abandonné) |
| §11 Prochaine étape TDD | Supprimée (périmée) |

Hors CDC, issus des maquettes (`docs/mockups/`) et de `DEBTS.md` : classements (le classement intermédiaire est rédigé : ✅ US-FW-017, CA-1 à CA-10 (réécrits le 2026-12-06, décision #137) : lecture du message avec `buzzer_username`, trois lignes dans le style de `rank-01` plus la ligne du buzzer hors podium, ignoré par un buzzer armé, sans minuterie, atténué à la coupure ; temps, capsules, `rank-01b` et `rank-01c` : constats reportés (`DEBTS.md`) ; le classement final et la fin de partie sont rédigés (recadrés le 2026-11-30, décision #100 : message `game_completed`, podium seul, CA-8 et CA-10 repoussés) : ✅ US-FW-018, CA-1 à CA-7 et CA-9 : podium de 1 à 3 marches, affiché dans tous les modes et désarmant, sans minuterie (CA-8 et CA-10, l'écran « Merci d’avoir joué ! », sont repoussés par la décision #100, non cochés) ; place du joueur (« Tu es Ne sur M »), contrat hub de `game_end` : constats reportés (`DEBTS.md`)), l'attente du maître du jeu et la présentation de la partie sont rédigées : ✅ US-FW-019, CA-1 à CA-8 : écran de l'`auth_success` remplaçant « Connecté », écran de `game_started` (nom du quiz et nombre de questions, sans nombre de joueurs : décision #137 D6), rendu dans tous les modes et désarmant, tenu par le maître sans minuterie ; contrat hub de `game_started`, capsules, « #08 » et thème : constats reportés (`DEBTS.md`)), la photo ou le son avant une question sont rédigés : ✅ US-FW-020, CA-1 à CA-10 : message `question_media` (proposé), écran d'attente « Question N » puis photo (JPEG baseline ou PNG), écran « Écoute bien ! », ignorés par un buzzer armé, sans minuterie ; lecture du son : ✅ US-FW-021, CA-7 : l'`url` d'un `question_media` de type son est lue comme un jingle, muette si le buzzer est armé ; contrat hub, service des fichiers, formats, habillage et thème : constats reportés (`DEBTS.md`), avatar par joueur ; l'écran de configuration est rédigé : ✅ US-FW-022, CA-1 à CA-6 : D6 « Configuration » et QR depuis une chaîne fournie (1 à 321 octets), zones masquées, appui sans effet, code dormant ; recadrée le 2026-12-17 (décision #231) : point d'accès WPA2 et QR `WIFI:`, portail captif, page pré-remplie, entrées et sortie de D6 (CA-7 à CA-18) ; mDNS, chiffrement, réseau ouvert, engrenage et bandeau : constats reportés (`DEBTS.md`). Ils alimentent US-FW-014, US-FW-019, US-FW-020, US-FW-021 et US-FW-022.
