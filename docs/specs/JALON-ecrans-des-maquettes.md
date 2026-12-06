# Jalon — écrans des maquettes, sur le buzzer

> **Datation** : relevé du 2026-12-05, session `docs(specs): frame the mockup milestone on the buzzer` (décision #128 ; points S1 à S9 tranchés le même jour par la décision #129). Firmware à `main` (`cd23b5f`) ; hub à `main` (`aa7293a`), lu à `src/websocket/connection-session.ts`, `src/websocket/ws-route.ts`, `src/websocket/token-expiry*.ts` et `src/games/default-game-pilot.ts`. Rien n'est implémenté ni constaté par cette session : documentation seule. Le réel fait foi : re-confronter le code avant chaque tranche.
> **Avancement (2026-12-05)** : tranche 1 implémentée (`feat(rendering): paint the result and feedback screens with the mockup palette`, décision #130) : socle, résultat, retours, coupure et podium ; palette, segments de couleur, style des zones et des bandeaux testés en natif, dessin lu, compilé contre les en-têtes réels de LovyanGFX 1.3.0 et rendu hors dépôt dans une sprite ; **non constaté sur la dalle** (smoke de la tranche 1 à jouer). Tranche 2 implémentée (`feat(rendering): show the question and its choices like the mockup`, décision #131) : pastille « Question N » séparée du titre, quatre cartes aux pastilles A à D sans préfixe « A : », mesurées avec `TextLayout` (pastille de 72 px réductible jusqu'à 40 px ; titre de 250 caractères dans 780 × 326 px), valables aussi à l'appui, à l'accusé et au résultat MCQ ; testée en natif, rendue dans une sprite LovyanGFX 1.3.0 hors dépôt, **non constatée sur la dalle** (smoke de la tranche 2 à jouer). Tranche 3 implémentée (`feat(rendering): show too late under the question header`, décision #132) : « Trop tard » sous l'en-tête « Question N » avec son trait, anneau rose vide et libellé de 48 px, atténués à la coupure aux mêmes positions ; le numéro est celui de la dernière question affichée, MCQ ou SPEED ; testée en natif, dessin relu et exécuté contre un faux `LGFX_Device` hors dépôt, **non constatée sur la dalle** (smoke de la tranche 3 à jouer). Tranche 4 implémentée le 2026-12-06 (`feat(rendering): show the speed opening, the turn and the lock like the mockup`, décision #133) : bouton rouge en relief (disque, reflet, anneau blanc, ombre) au pied de l'ouverture, « À toi ! » en bandeau or allumé fixe en encre avec son pied lavande, « X a buzzé » sobre à nom or et titre estompé ; logique en natif (`ReliefButton`, `StatusBannerStyle`, `StatusBannerText::Colored`), dessin compilé contre LovyanGFX 1.3.0 et rendu hors dépôt dans une sprite, **non constaté sur la dalle** (smoke de la tranche 4 à jouer). Tranche 5 implémentée le 2026-12-06 (`feat(rendering): show the start and waiting screens like the mockup`, décision #134) : l'init était déjà dans la palette (tranche 1) ; D3 et D4 sont un `WaitingScreen` (anneau or de 128 px, horloge ou triangle, titre blanc, sous-titre lavande) ; logique en natif (`WaitingSymbol`, présenteur, `RetainingScreen`), dessin compilé contre LovyanGFX 1.3.0 et rendu hors dépôt dans une sprite, **non constaté sur la dalle** (smoke de la tranche 5 à jouer). Tranche 6 faite le 2026-12-06 (`chore(scripts): check the fine geometry of the target screens on the panel`, décision #136) : constat à l'œil d'Olivier sur la dalle, par un script hors dépôt et le faux hub embarqué ; 14 assertions sur 14, 85 observations dont 84 « oui » (le « non » est une question mal posée), aucun écart de dessin ; les mesures au pixel restent non constatées (dette « Rendu cible : mesures au pixel non constatées sur la dalle »). **Le jalon est terminé.**
> Document de cadrage, pas une US : il ne crée aucun CA. Il dit quels CA des US-FW sont visés, lesquels restent repoussés, ce qui reste à trancher et dans quel ordre livrer les tranches. Il fait suite à [JALON-rendu-cible-de-la-partie.md](JALON-rendu-cible-de-la-partie.md) (jalon 2, terminé). Décision : #128 (`docs/decisions/DECISIONS.md`).

## 1. Objectif

Après le jalon 2 (la mise en page cible des maquettes, en monochrome), le buzzer prend la **palette et les formes statiques des maquettes** (`docs/mockups/`) pour les écrans **joignables avec le hub actuel** : `start-01` à `start-04`, `qcm-*`, `speed-*`, `fail-*` et `rank-02`. La décision #55 (écrans monochromes) est **rouverte** pour la palette (or, rose, violet, rouge, estompé) et les formes statiques (pastilles, anneau, coche, bouton en relief). La **géométrie actuelle est gardée** (#128 Q2) : bandeau du haut, en-têtes et bandeaux de 60 px, zones de 400 × 180 px, Oswald en 30, 38 et 48 px. La partie se joue comme aux jalons 1 et 2 : **un seul buzzer physique** (Olivier n'a qu'un CrowPanel 5″ Basic) et un buzzer simulé par un script hors dépôt (#109), contre le hub réel, piloté par Angular.

**Hors jalon** (décidé le 2026-12-05) : `start-05`, `rank-01*` (**repris depuis par le jalon « ambiance de partie »**, [JALON-ambiance-de-partie.md](JALON-ambiance-de-partie.md), décision #137), `rank-03`, `pre-*` (le hub n'émet pas leurs messages), les variantes « urgent » (`qcm-02b`, `speed-01c`), les réactions du personnage (US-FW-014), la batterie, la configuration (`start-06`), les capsules (thème, points à gagner, temps imparti), le chrono (#99), les avatars, les animations et clignotements (US-FW-016), le logo de l'init (dette).

**Constats qui changent le périmètre** (relevés au 2026-12-05) :

- **`start-02` « Connecté » n'a plus d'écran** : `auth_success` rend D4 (`start-04`) depuis la décision #81 (US-FW-019 CA-1). Le périmètre « `start-01` à `start-04` » compte donc trois écrans : l'init, D3 (« Partie en cours ») et D4.
- **`start-03` est joignable** : le hub émet `game_resumed` juste après `auth_success` quand une partie active n'est pas `PENDING` (`connection-session.ts:206-207`, `default-game-pilot.ts:53-59`). Il émet aussi `token_expiring_soon` et `token_expired` (`token-expiry-warning.ts:17`, `token-expiry.ts:15`), sans écran (US-FW-007).
- **Le fond est noir partout** (`GfxScreen.h:125`, `:153`, `:351`, `:402` ; l'intérieur de l'anneau `:184` et le pied du podium `:324` sont aussi peints en noir) et `main.cpp` efface la dalle en noir avant l'init. Trois teintes du code sont calculées pour ce fond noir : `colorDimmed = 0x666666`, les ondes de liaison coupée `#8C4E5B` et le pied du podium.
- **Les couleurs ne vivent que dans `src/GfxScreen.h`**, qu'aucun test natif ne couvre : tout CA de couleur est un CA d'**adaptateur**, prouvé par le smoke sur la dalle. Le texte est déjà transparent (`setTextColor(fg)`), un fond coloré ne demande pas de refonte du texte.

## 2. Décisions du jalon

| # | Décision | Specs modifiées |
|---|---|---|
| #128 | Cadrage du 2026-12-05 (périmètre, réouverture de #55, découpage en six tranches, dettes) et sept réponses d'Olivier, toutes sur la recommandation de Claude : **Q1** fond violet uni `#5228d4`, bandeau du haut `#25107f` sans trait, en-têtes et bandeaux sobres `#4a27d6` ; **Q2** géométrie actuelle gardée (60 px, Oswald 30, 38 et 48 px), seules la palette et les formes sont posées ; **Q3** « Trop tard » sous l'en-tête « Question N » avec son trait, anneau rose vide, « Trop tard » en 48 px, sans zones ; **Q4** le gain SPEED reste dans le bandeau « Validé · +N pts » (#118 Q3 gardée) ; **Q5** lignes secondaires en lavande `#d9ccff` partout, coupure comprise (rouvre #88) ; **Q6** états clignotants dessinés **allumés**, en or, fixes (US-FW-016 CA-9 réécrit) ; **Q7** podium aux couleurs de la maquette (marches or, argent `#d9dcec`, orange `#ff9a2e` ; couronne et scores or) | US-FW-008, 009, 010, 011, 012, 013, 015, 016, 018, 019 ; `README.md` ; jalon 2 (mention de #55 rouverte, `game_resumed` émis) |

Décisions rouvertes : #55 (palette et formes statiques ; restent exclus capsules, chrono, avatars, animations), #88 (lignes de cause en lavande, Q5). Décisions gardées : #99 (pas de chrono), #118 Q1 (en-têtes à gauche en 38 px ; trait seulement quand rien de cadré n'est dessous), #118 Q2 (à la coupure, seul le contenu est atténué), #118 Q3 (gain SPEED dans le bandeau, Q4), #123 (en-tête du podium centré en 30 px, sans trait), #124, #125, #87 et #89 (rose des anneaux et des icônes), #115 et #116 (bandeau d'état, troncature du nom).

## 3. Palette figée

Valeurs de `mockup.css` (`:15-32`) retenues par #128 Q1, Q5 et Q7. LovyanGFX reçoit du RVB 888 (`uint32_t`) et le tronque en RVB 565 : colonne « RVB 565 » (5 bits de rouge, 6 de vert, 5 de bleu, bits de poids faible perdus) et « rendu » (la valeur 565 réétendue en 888). Calculés en session, non vus sur la dalle.

| Rôle | Hex | RVB 565 | Rendu | Écrans |
|---|---|---|---|---|
| Fond (uni, milieu du dégradé `#6a35f0` → `#3a1bb8`) | `#5228d4` | `0x515A` | `#5228d6` | tous ; aussi l'intérieur des anneaux et le pied du podium |
| Bandeau du haut, sans trait | `#25107f` | `0x208F` | `#21107b` | tous (US-FW-009 CA-6) |
| En-têtes, bandeaux sobres, état éteint | `#4a27d6` | `0x493A` | `#4a24d6` | en-têtes « Question N », « Réponse enregistrée », « Buzz envoyé », résultat MCQ ; bandeaux « X a buzzé », « Question terminée » ; en-tête du podium ; état éteint du clignotement (US-FW-016 CA-9) |
| Blanc | `#ffffff` | `0xFFFF` | `#ffffff` | texte principal, titres, noms du podium |
| Or (état allumé) | `#ffd23f` | `0xFE87` | `#ffd339` | « À toi ! », « Validé · +N pts », zone choisie, bonne réponse ; anneau de D3 et D4 ; marche 1, couronne et scores du podium |
| Lavande (lignes secondaires) | `#d9ccff` | `0xDE7F` | `#decfff` | « En attente de confirmation », « Réponds à voix haute », « Bonne réponse », « Éliminé pour cette question », sous-titres de D3 et D4, lignes de cause de « Hors jeu » et « Connexion refusée » |
| Rouge | `#e8174f` | `0xE8A9` | `#ef144a` | bandeau de coupure (inchangé) ; disque du bouton (tranche 4) |
| Rose | `#ff8fa6` | `0xFC74` | `#ff8ea5` | anneaux et icônes de « Hors jeu », « Connexion refusée », liaison coupée (inchangés) ; anneau de « Trop tard » (Q3) |
| Argent | `#d9dcec` | `0xDEFD` | `#dedfef` | marche 2 du podium (Q7) |
| Orange (`--letter-c`) | `#ff9a2e` | `0xFCC5` | `#ff9a29` | marche 3 du podium (Q7) ; pastille C (tranche 2) |
| Estompé : blanc à 40 % sur le fond | `#977ee5` | `0x93FC` | `#947de7` | dernier écran atténué sous la coupure (remplace `#666666`, le blanc à 40 % sur noir) |
| Ondes de liaison coupée : rose à 55 % sur le bandeau du haut | `#9d5694` | `0x9AB2` | `#9c5594` | icône de liaison coupée (remplace `#8C4E5B`, le rose à 55 % sur noir) |

Une teinte estompée est un **mélange précalculé** : la dalle n'a pas d'alpha, et le fond uni (Q1) donne une seule valeur par teinte. Seul le blanc estompé à 40 % (la règle de US-FW-015 CA-11) est figé ici. Les autres (zones non choisies, titre sous « X a buzzé », carte blanche et encre estompées) suivent S4 : opacité unique de 0,4, calculée sur `#5228d4` par la tranche 1 (décision #129).

Restent à ajouter à la palette (tranchés en §5, décision #129) : l'encre `#1b1058` (`0x188B`) contre le noir pour le texte sur or et sur blanc (S9) ; les pastilles A à D, `#1ec3ff` (`0x1E1F`), `#ff5fae` (`0xFAF5`), `#ff9a2e` (`0xFCC5`) et `#2fd68a` (`0x2EB1`) (S5) ; le reflet du bouton `#ff6a6a` (`0xFB4D`) (S7). Le dégradé de la maquette n'est pas dessiné (Q1).

## 4. Ce que le hub émet vers un buzzer, et ce que le firmware en fait, pour ces écrans

« Hub » : `aa7293a`. « Firmware » : `lib/` et `src/GfxScreen.h` à `cd23b5f`. Tous les écrans ci-dessous sont aujourd'hui sur fond noir, sous un bandeau du haut blanc sur noir avec un trait.

| Message ou événement | Maquette | Rendu actuel | Cible (tranche) |
|---|---|---|---|
| mise sous tension (aucun message) | `start-01` | bandeau de l'init, « Buzz’ », « O’Live », « Connexion… » en trois lignes blanches | même texte sur le fond `#5228d4`, sans logo ni bandeau « Connexion… » en pied (5) |
| `auth_success` | `start-04` (D4) | « En attente du maître du jeu » puis « La partie va bientôt commencer », blanc | anneau or avec une horloge, titre blanc, sous-titre lavande (5) |
| `game_resumed` (émis depuis `aa7293a`) | `start-03` (D3) | « Partie en cours » puis « En attente d’une question », blanc | anneau or avec un triangle, titre blanc, sous-titre lavande (5) |
| `question_title` | `qcm-01` | « Question N : titre » plein écran | pastille « Question N » et titre (2, S6 tranché) |
| `question_choices` | `qcm-02` | en-tête « Question N », quatre zones cadrées, « A : x » | en-tête `#4a27d6`, cartes et pastilles (2, S5 et S9 tranchés) |
| appui local MCQ | `qcm-03` | zone choisie blanche, texte noir | zone choisie or (1, par le dessin partagé) ; autres zones estompées (S4 tranché) |
| `answer_received` | `qcm-04` | en-tête « Réponse enregistrée », zone choisie blanche | en-tête `#4a27d6`, coche, zone choisie or (1) ; autres zones estompées (S4 tranché) |
| `timer_end`, buzzer armé | `qcm-05` | « Trop tard » plein écran, sans en-tête | en-tête « Question N » avec trait, anneau rose vide, « Trop tard » en 48 px, sans zones (3) |
| `question_result` MCQ | `qcm-06` à `qcm-08` | en-tête sur une ligne, bonne réponse blanche, double cadre | en-tête `#4a27d6`, bonne réponse or (1) ; lettres colorées (S3), cadre rouge (S2), estompé (S4) |
| `question_open` | `speed-01` | en-tête « Question N » avec trait, titre, disque blanc et « Appuie sur le bouton rouge » | en-tête `#4a27d6`, bouton rouge en relief (4, S7 tranché) |
| appui local SPEED | `speed-02` | en-tête « Buzz envoyé » avec trait, disque blanc de 120 px, « En attente de confirmation » | en-tête `#4a27d6`, libellé lavande (1) ; « Buzz envoyé » or avec coche et bouton enfoncé (S7 tranché) |
| `buzz_accepted` | `speed-03` | bandeau « À toi ! » cadré, titre, « Réponds à voix haute » | bandeau or allumé, fixe ; pied lavande (4) |
| `buzz_locked` | `speed-04` | bandeau « X a buzzé » cadré, titre | bandeau `#4a27d6` (4) ; nom or (S3), titre estompé (S4) |
| `buzz_invalidated` | `speed-05` | « Raté… » puis « Éliminé pour cette question », blanc | seconde ligne lavande (1, S3 tranché : deux teintes dans un même texte) |
| `question_result` SPEED | `speed-06` à `speed-08` | bandeau d'état cadré, « Bonne réponse », réponse | « Validé · +N pts » or avec coche ; « Question terminée » `#4a27d6` ; « Bonne réponse » lavande (1) ; « Raté » rouge ou rose (S1) |
| perte de la connexion établie | `fail-01` | bandeau rouge, dernier écran en `#666666` | fond `#5228d4`, dernier écran en `#977ee5` (1) |
| 3ᵉ échec de reconnexion | `fail-02` | anneau rose, « Hors jeu », deux lignes blanches | deux lignes lavande (1) |
| login refusé (`401`) | `fail-03` | anneau et cadenas roses, « Connexion refusée », deux lignes blanches | deux lignes lavande (1) |
| `game_completed` | `rank-02` | marches blanches, rang noir, textes blancs, en-tête sans fond | marches or, argent, orange ; couronne et scores or ; en-tête `#4a27d6` (1) |

## 5. Points de rendu tranchés (S1 à S9)

Relevés au temps 1 de la session `docs(specs): frame the mockup milestone on the buzzer`, **tranchés par Olivier le 2026-12-05** (session `docs(specs): settle the open points of the mockup palette`, décision #129), tous sur la recommandation de Claude sauf mention. Aucune tranche n'attend plus de session `docs(specs)` pour ces points.

| Point | Décision (#129) | Tranche | Reste à faire en code |
|---|---|---|---|
| S1 | Bandeau « Raté » **rouge `#e8174f`**, texte blanc (précédent #87 : le dessin fait foi) | 1 | US-FW-013 CA-8, CA-14 |
| S2 | Réponse fausse du joueur : **cadre intérieur rouge `#e8174f` de 6 px** ; le **double cadre blanc de #121 est retiré** (US-FW-013 CA-4) ; à la coupure, « sans double cadre » (#118 Q2) devient « sans cadre rouge » | 1 | US-FW-013 CA-4, CA-13 ; tests natifs du double cadre à réécrire |
| S3 | **Modèle en segments** (texte, couleur), testé en natif : lettres de l'en-tête du résultat MCQ (B or, C rose), « Raté… » rose et « Éliminé pour cette question » lavande, nom or de « X a buzzé » ; touche `DisplayState::LcdTextForQuestionResult`, `StatusBannerText::Fit`, `TextScreen` | 1 (nom or : 4) | US-FW-013 CA-2, US-FW-012 CA-9, CA-10 |
| S4 | **Zones non choisies et titre sous « X a buzzé » estompés, une seule opacité de 0,4** (le 0,45 de `.prompt.dim` est ramené à 0,4) ; US-FW-011 CA-10 (« les trois autres restent cadrées ») est réécrit. Les teintes estompées sont des mélanges précalculés sur `#5228d4` (calcul par la tranche, validé en revue) | 1 (titre : 4) | US-FW-011 CA-10, US-FW-013 CA-3, US-FW-015 CA-2 |
| S5 | **Pastilles A à D** (`#1ec3ff`, `#ff5fae`, `#ff9a2e`, `#2fd68a`) décidées ; **taille mesurée en tranche 2** avec `TextLayout` (40 caractères sur 4 lignes), la pastille est réductible pour que le texte tienne | 2 | US-FW-008 CA-9, US-FW-011 CA-2 |
| S6 | **Pastille « Question N » séparée du titre** (US-FW-011 CA-1 scindé) ; taille mesurée en tranche 2 (titre de 250 caractères dans 780 × environ 326 px) | 2 | US-FW-008 CA-6, US-FW-011 CA-1 |
| S7 | **Formes de la maquette aux tailles actuelles (Q2)** : bouton en relief (disque `#e8174f`, reflet `#ff6a6a`, anneau blanc, ombre) ; bouton enfoncé (disque plat, anneau blanc, halo or, « Buzz envoyé » or avec coche) | 1 (enfoncé), 4 (relief) | US-FW-012 CA-1, CA-6, CA-15 |
| S8 | **Hors jalon** : Oswald gardé (Q2) ; Barlow demande une session dédiée | — | — |
| S9 | Texte sur or, sur blanc et rang des marches du podium : **encre `#1b1058`** (`0x188B`), plus de noir | 1 | US-FW-011 CA-10, US-FW-012 CA-8, US-FW-013 CA-3 et CA-7, US-FW-016 CA-9, US-FW-018 CA-9 |

**Teintes ajoutées à la palette (§3)** : encre `#1b1058` (RVB 565 `0x188B`), reflet du bouton `#ff6a6a` (`0xFB4D`), pastilles `#1ec3ff` (`0x1E1F`), `#ff5fae` (`0xFAF5`), `#2fd68a` (`0x2EB1`) ; `#ff9a2e` (`0xFCC5`) est déjà celle de l'orange. Les teintes estompées à 0,4 se calculent sur `#5228d4` en tranche 1 ; les valeurs 565 ci-dessus sont calculées en session, non vues sur la dalle.

## 6. CA des US-FW : visés et repoussés

| US-FW | CA visés par le jalon | Repoussés ou hors jalon |
|---|---|---|
| 008 textes | CA-9 (sans préfixe « A : », mesure avec la pastille, S5 tranché), CA-6 (titre sous la pastille, S6 tranché) | taille commune aux quatre cartes, Barlow (S8) |
| 009 bandeau du haut | CA-6 (`#25107f`, sans trait, texte blanc, 60 px gardés), CA-8 (ondes `#9d5694`) | logo, points, rang, batterie, CA-2 (nom du participant) |
| 010 init et attente | CA-1, CA-7 (init dans la palette, sans logo), CA-4, CA-5 (D3 : anneau or, triangle, sous-titre lavande) | logo, bandeau « Connexion… » en pied et son clignotement |
| 011 QCM | CA-1 (S6), CA-2 (S5), CA-9 (Q3), CA-10 (or ; estompé S4 tranché), CA-11, CA-12, CA-14 | CA-3, CA-7, CA-8, CA-15 (chrono), capsules, variantes urgentes |
| 012 SPEED | CA-1 (S7), CA-5, CA-6 (S7), CA-8 (or, lavande), CA-9 (`#4a27d6` ; S3, S4), CA-10 (S3), CA-12 (Q3), CA-15 | CA-3, CA-4, CA-16 (chrono), capsules, R9 |
| 013 résultat | CA-2 (S3), CA-3 (or), CA-4 (S2), CA-7 (or, coche), CA-8 (S1), CA-9 (`#4a27d6`), CA-11 (lavande), CA-13, CA-14 | réactions (US-FW-014), clignotement |
| 015 coupure | CA-2 (ce que la coupure atténue des nouveaux écrans), CA-11 (fond, `#977ee5`), CA-12, CA-13 (lavande, Q5) | CA-5 (réaction), points de tentative animés |
| 016 animer | CA-9 réécrit (Q6 : allumé or, éteint `#4a27d6`) ; seul l'état allumé est dessiné, fixe | CA-1 à CA-8, CA-10 (le clignotement lui-même) |
| 018 classement final | CA-9 (Q7) | pastille du nom, ligne « Tu es Ne sur M », CA-8, CA-10 (`game_end`) |
| 019 attente du maître | CA-1, CA-8 (D4 : anneau or, horloge, sous-titre lavande) | CA-2 à CA-5 (D5, `game_started` non émis) : **repris par le jalon « ambiance de partie »** (tranche 2, décision #137) |

## 7. Tranches ordonnées

Une ligne par tranche, une PR chacune, dans cet ordre ; **palette d'abord**. Chaque tranche contient son smoke sur la dalle, sauf la tranche 0 ; le script de smoke est hors dépôt. Un écart constaté donne un `fix(rendering)` hors lot.

| # | Titre de commit | Type | Écrans | CA visés | Préalable | Smoke |
|---|---|---|---|---|---|---|
| 0 | `docs(specs): frame the mockup milestone on the buzzer` | docs | — | ce document, décision #128 | — | non |
| 1 | `feat(rendering): paint the result and feedback screens with the mockup palette` | feat | **socle** de tous les écrans ; `qcm-04`, `qcm-06` à `qcm-08`, `speed-02`, `speed-05` à `speed-08`, `fail-01` à `fail-03`, `rank-02` | **Socle** : fond `#5228d4` partout (intérieur des anneaux et pied du podium compris), US-FW-009 CA-6 et CA-8, en-têtes `#4a27d6`, US-FW-015 CA-11 (`#977ee5`). **Résultat** : US-FW-013 CA-2, CA-3, CA-4, CA-7 à CA-9, CA-11, CA-13, CA-14. **Retours** : US-FW-011 CA-11 et CA-12 (zone choisie or), US-FW-012 CA-6, CA-10. **Coupure** : US-FW-015 CA-2, CA-11 à CA-13. **Podium** : US-FW-018 CA-9 | S1, S2, S3, S4, S7 (bouton enfoncé), S9 | oui |
| 2 | `feat(rendering): show the question and its choices like the mockup` | feat | `qcm-01` à `qcm-03` | US-FW-011 CA-1, CA-2, CA-10, CA-14 ; US-FW-008 CA-6, CA-9 ; US-FW-013 CA-13 (les pastilles valent aussi au résultat) | S5, S6 | oui |
| 3 | `feat(rendering): show too late under the question header` | feat | `qcm-05` | US-FW-011 CA-9, US-FW-012 CA-12 (Q3) ; US-FW-015 CA-2 (ce que la coupure atténue de « Trop tard ») | — | oui |
| 4 | `feat(rendering): show the speed opening, the turn and the lock like the mockup` | feat | `speed-01`, `speed-03`, `speed-04` | US-FW-012 CA-1, CA-5, CA-8, CA-9, CA-15 ; US-FW-015 CA-2 (titre atténué) ; US-FW-016 CA-9 (bandeau allumé, fixe) | S3 (nom or), S4 (titre estompé), S7 (bouton en relief) | oui |
| 5 | `feat(rendering): show the start and waiting screens like the mockup` | feat | `start-01`, `start-03`, `start-04` (`start-02` n'a plus d'écran) | US-FW-010 CA-1, CA-4, CA-5, CA-7 ; US-FW-019 CA-1, CA-8 | — | oui |
| 6 | `chore(scripts): check the fine geometry of the target screens on the panel` | chore | tous les écrans du jalon | constat sur la dalle : US-FW-011 CA-14, US-FW-012 CA-15, US-FW-013 CA-13 et CA-14, US-FW-015 CA-11 à CA-13, US-FW-018 CA-9, US-FW-010 CA-7, US-FW-019 CA-8 ; dette « Rendu cible : géométrie fine à constater sur la dalle » | tranches 1 à 5 | oui |

**Ce que porte chaque tranche** (précisions de rédaction ; chaque tranche re-confronte le code) :

- **Tranche 1** porte le **socle commun** (fond, bandeau du haut, en-têtes, teinte estompée), sinon les écrans des tranches 2 à 5 resteraient sur noir entre deux PR. La zone choisie est dessinée par `ShowZonesUnderHeader`, partagée par l'appui (`qcm-03`), l'accusé et le résultat MCQ : la passer en or vaut pour les trois. `speed-02`, `speed-05`, `qcm-04`, `fail-*` et `rank-02`, qu'aucun titre de tranche ne nomme, sont rangés ici (choix d'organisation de Claude). Le gain reste dans le bandeau (Q4) ; la coche de « Validé » est une forme décidée, sa géométrie est un choix de la tranche à relever en PR. Le podium : marches or, argent `#d9dcec`, orange `#ff9a2e`, couronne et scores or, noms blancs, en-tête centré en 30 px sur `#4a27d6` (#123 gardée), géométrie de CA-9 inchangée, sans pastille du nom ni ligne « Tu es Ne sur M ».
- **Tranche 2** retire le préfixe « A : » au profit de la pastille ; elle touche aussi l'appui, l'accusé et le résultat MCQ (même dessin). Les tests natifs qui figent le préfixe sont à réécrire.
- **Tranche 3** (Q3) : sous le bandeau du haut, l'en-tête « Question N » de 60 px à gauche en 38 px, **avec son trait** (rien de cadré dessous, #118 Q1), puis, centrés dans la bande de 360 px, l'anneau rose `#ff8fa6` **vide** (sans chiffre : pas de chrono, #99) et « Trop tard » en 48 px blanc (158 px de large, mesuré avec `OswaldRegular48Advances.h`), sans zones. `timer_end` ne porte aucun champ (`ws-route.ts:54`, `:64`) : le numéro vient de l'écran retenu (MCQ) ou de la question retenue (SPEED, US-FW-012 CA-7) ; sans rien de retenu, « Question » seul (la règle de US-FW-011 CA-3). La même règle vaut pour un SPEED armé ; en SPEED sans buzz, l'écran reste non lu (S1 du jalon 1). La rupture de mise en page avant le résultat MCQ reste (les zones disparaissent puis reviennent : dette « « Trop tard » MCQ : rupture de mise en page avant le résultat »).
- **Tranche 4** : « À toi ! » en bandeau or allumé, fixe (Q6), le texte sur or selon S9 ; « Réponds à voix haute » en lavande (Q5) ; « X a buzzé » sur `#4a27d6`.
- **Tranche 5** : l'init garde ses trois lignes de texte (US-FW-010 CA-1) dans la palette, sans logo (dette) ni bandeau « Connexion… » en pied (démarrage bloquant, US-FW-016). D3 et D4 reprennent la pile de « Hors jeu » (`DrawRingStack` : anneau de 128 px, trait de 9 px, titre en 48 px, ligne en 38 px), anneau or `#ffd23f`, triangle (D3) ou horloge (D4) dedans, sous-titre en lavande : aucune géométrie nouvelle (choix de Claude, à relire). À la coupure, la même pile est redessinée estompée, à la même place (décision #135, amendement de US-FW-015 CA-2). Mesuré avec `OswaldRegular48Advances.h` : « En attente du maître du jeu » 472 px, « Partie en cours » 261 px, tiennent sur une ligne de 780 px en 48 px.
- **Tranche 6** : **aucun outil de mesure n'existe** dans le dépôt (ni capture, ni `readRect`), et une tranche `chore(scripts)` n'en ajoute pas au firmware. Le moyen de constat n'est pas décidé ici ; le précédent est le faux hub embarqué dans le script de smoke (PR #176) et les relevés d'Olivier (couleurs nommées, formes, positions relatives), les mesures au pixel restant « non constatées » (précédent de #118). Les dessins monochromes des tranches 2 à 4 du jalon 2, jamais vus sur la dalle, sont constatés en même temps que la couleur.

## 8. Constats reportés d'office (hors partie jouée, comportement actuel écrit tel quel)

- **`start-02` sans écran** : `auth_success` rend D4 (#81) ; la maquette `start-02` ne s'applique à aucun écran.
- **`start-03` joignable** : le hub émet `game_resumed` (`connection-session.ts:207`) ; le firmware rend « Partie en cours » puis « En attente d’une question » sur deux lignes (US-FW-010 CA-5, CA-6). Les mentions « non émis » de `README.md`, `DEBTS.md` et du jalon 2 sont corrigées ; `token_expiring_soon` et `token_expired` aussi.
- **`start-01`** : le logo est en dette ; les trois lignes de texte restent ; le bandeau or « Connexion… » en pied et son clignotement restent reportés (démarrage bloquant, US-FW-016).
- **`fail-03`** (démarrage) : les écrans de #87 à #89, inchangés sauf le fond (Q1) et la lavande (Q5).
- **Ligne « Tu es Ne sur M » et pastille du nom du podium** : le hub ne dit pas au buzzer quel participant il est (US-FW-018 constat 1) ; non dessinées.
- **Suite (2026-12-06, décision #137)** : `start-05` (D5, `game_started`) et `rank-01` (`intermediate_ranking`) sont visés par le jalon « ambiance de partie » ; la ligne « Hors jalon » du §1 et le tableau du §6 datent du 2026-12-05. Ils restent **non constatés** : le hub ne les émet pas.
- **Flash** : le build `esp32` de la CI à `cd23b5f` occupe 82,8 % (1 085 309 octets sur 1 310 720, run 47520727384). Le « environ 76 % » cité au cadrage ne se retrouve ni dans le dépôt ni dans la CI.

## 9. Dettes nommées par le jalon

Voir `DEBTS.md` : « Logo de l'init : format et poids non décidés » (condition : décision sur le format et le poids du logo) ; « Écrans maquettés pilotés par des messages non émis » (`start-05` et `rank-01*` visés depuis par le jalon « ambiance de partie » ; restent `rank-03` et `pre-*` ; condition : le hub émet `game_end`, `question_media`) ; « Réactions, animations et chrono inchangés par le jalon des maquettes » (US-FW-014, US-FW-016, #99) ; « Un seul vrai buzzer pour les smoke » (condition : un deuxième CrowPanel) ; « Écrans des maquettes : points de rendu à trancher (S1 à S9) » (§5) ; et les entrées « … : habillage de la maquette reporté », réduites à ce qui reste.

## 10. Lot

| # | Titre | CA visés | Smoke |
|---|---|---|---|
| 1 | `feat(rendering): paint the result and feedback screens with the mockup palette` | socle (US-FW-009 CA-6, CA-8 ; fond ; en-têtes ; US-FW-015 CA-11) ; US-FW-013 CA-2, CA-3, CA-4, CA-7 à CA-9, CA-11, CA-13, CA-14 ; US-FW-011 CA-11, CA-12 ; US-FW-012 CA-6, CA-10 ; US-FW-015 CA-2, CA-11 à CA-13 ; US-FW-018 CA-9 | oui |
| 2 | `feat(rendering): show the question and its choices like the mockup` | US-FW-011 CA-1, CA-2, CA-10, CA-14 ; US-FW-008 CA-6, CA-9 ; US-FW-013 CA-13 | oui |
| 3 | `feat(rendering): show too late under the question header` | US-FW-011 CA-9 ; US-FW-012 CA-12 ; US-FW-015 CA-2 | oui |
| 4 | `feat(rendering): show the speed opening, the turn and the lock like the mockup` | US-FW-012 CA-1, CA-5, CA-8, CA-9, CA-15 ; US-FW-015 CA-2 ; US-FW-016 CA-9 | oui |
| 5 | `feat(rendering): show the start and waiting screens like the mockup` | US-FW-010 CA-1, CA-4, CA-5, CA-7 ; US-FW-019 CA-1, CA-8 | oui |
| 6 | `chore(scripts): check the fine geometry of the target screens on the panel` | constat sur la dalle des CA d'adaptateur des tranches 1 à 5 ; dette « Rendu cible : géométrie fine à constater sur la dalle » | oui |
