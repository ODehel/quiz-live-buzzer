# Charte graphique de l'écran du buzzer

Règles visuelles de l'écran du buzzer (dalle 800 × 480). Elle fixe le **sens** de chaque couleur, de chaque taille et de chaque mouvement ; le comportement reste dans les US (`docs/specs/`). Les maquettes (`docs/mockups/`) la mettent en images ; l'implémentation se fait écran par écran dans des sessions suivantes (§ 9). Source : page « Charte du buzzer » et étude d'ergonomie du 2026-12-18 ; décision dans `docs/decisions/DECISIONS.md`.

## 1. Cinq règles

1. **Une couleur, un sens.** L'or veut dire « gagné » et rien d'autre.
2. **Chaque joueur a sa couleur**, celle de son buzzer dans l'appli du maître du jeu.
3. **Jamais la couleur seule.** Toujours un mot ou un signe : ✓, ✗, « Ton choix ».
4. **Un moment fort, un grand mot** : « À toi ! », « Bravo ! », « Trop tard » en taille « événement ».
5. **Le mouvement est rare** : trois battements pour attirer l'œil, puis l'écran se fige.

## 2. Palette, un rôle par teinte

| Teinte | Rôle | Jamais |
|---|---|---|
| Fond violet (`--night-*`, `--bar`, `--status`) | support de tout l'écran, fond uni | dégradé en LovyanGFX (bandes visibles en 16 bits) |
| **Or** `#ffd23f` | **juste** : bonne réponse, vainqueur, points gagnés, 1re place | « mon choix », attente, simple emphase |
| **Rose** `#ff8fa6` | **raté** : réponse fausse, temps écoulé | alerte |
| **Rouge** `#e8174f` | **alerte** et bouton rouge (coupure, refus, batterie faible) | verdict |
| Blanc | cartes, texte | — |
| **Couleur du joueur** | « c'est moi » (§ 3) | verdict, remplissage d'une carte entière |
| Lettres A à D (`--letter-*`) | identifier la proposition | marquer un état |

## 3. Couleur du joueur

- Les dix couleurs sont celles de l'appli Angular, `--buzzer-1` à `--buzzer-10` (design system) : cyan `#4dd4e8`, bleu `#5b8def`, violet `#9d6bff`, magenta `#ff4d8f`, corail `#ff7a59`, ambre `#fbbf24`, lime `#a3e635`, vert `#4ade80`, turquoise `#34d399`, indigo `#7c5cf5`.
- **Le buzzer la déduit seul de son compte** : `quiz_buzzer_NN` donne la couleur `NN` ; aucun message du hub n'est ajouté. Compte hors `quiz_buzzer_01..10` : pas de pastille, le nom à sa place habituelle (US-FW-009 CA-9, constat reporté, décision #240 : le hub ne crée que ces dix comptes).
- **Où** : une pastille devant le prénom (bandeau, tous les écrans) ; le **cadre épais et l'étiquette « Ton choix »** du vote et de la correction ; la ligne du joueur au classement et sa marche au podium ; le prénom de l'autre joueur dans « X a buzzé » (couleur de X, portée par `buzz_locked`).
- **Jamais** seule : elle accompagne un mot ou le prénom. **« Mon choix » n'est plus en or** : cadre + étiquette dans la couleur du joueur ; l'or n'apparaît que sur la bonne réponse. Rien ne s'estompe tant que le temps court.
- À confirmer sur la dalle : la couleur 4 (magenta) et la 8 (vert) touchent les pastilles B et D ; le cadre et le mot suffisent a priori. Étiquette en encre foncée sur la couleur du joueur (mesuré : encre `#1b1058` sur la couleur 3 = 4,7, suffisant ; sur la couleur 10 = 3,7, insuffisant pour du texte courant ; traité par la décision #241 : l'encre ou le blanc, celui qui contraste le plus, soit le blanc sur la couleur 10 : 4,46 contre 3,73).

## 4. Typographie : Oswald partout à l'écran

| Taille | Rôle | Police |
|---|---|---|
| 84 px | **événement** : « À toi ! », « Bravo ! », « Trop tard », chiffres du chrono (quelques mots, jamais une phrase) | Oswald SemiBold |
| 48 px | question, titre | Oswald Regular |
| 38 px | en-tête, réponses | Oswald Regular |
| 30 px | texte courant | Oswald Regular |
| 26 px | bandeau, rappel (plancher : rien en dessous, ≈ 3,5 mm de corps) | Oswald Regular |

- La maquette est la cible visuelle : ses tailles exactes (en `u`) font foi quand elles diffèrent de ce tableau (question 7 u, en-tête 3,75 u) ; l'écart est en dette.
- **Une seule taille par rôle sur un écran** (les quatre propositions : la plus grande qui tient pour toutes).
- **Oswald partout à l'écran** : les maquettes passent de Barlow Semi Condensed à Oswald. **Le logo du boîtier reste en Barlow Semi Condensed 800** (`.brand.box`, `hardware/enclosure/CDC-boitier.md` § 4.1), seul emploi de Barlow.
- **Place** : le firmware n'embarque qu'Oswald Regular (corps 30/38/48 px, `lgfx::GFXfont` 1 bit) et le Basic est à 75,2 % de sa partition (1 528 785 / 2 031 616 octets, décision #242) : la taille 84 px et la graisse SemiBold attendent l'Advance (16 Mo ; ≈ 100 à 150 Ko estimés). Sur le Basic, « À toi ! » reste à sa taille actuelle et les chiffres du chrono sont en 38 px (décision #246).

## 5. Composition : trois bandes

| Bande | Hauteur | Rôle |
|---|---|---|
| Bandeau du haut | 60 px | pastille + prénom · **où en est la partie** · points et rang, liaison, batterie |
| En-tête | 60 px | ce qui se passe maintenant, chrono à droite ; en vote, la question rappelée en 26 px |
| Contenu | 360 px | cartes, texte, podium ; marges 12 px, écart 6 px, coins 14 px |

- **Centre du bandeau** : en partie, **« Question 3/12 »** (`question_count` de `game_started`) ; **« Buzz’O’Live » seulement au démarrage et en attente** (`start-*`).
- Fond uni.

## 6. Icônes

- Une famille : anneau de 8 px, symbole plein au centre (horloge, lecture, cadenas, marche/arrêt). Les traits fins sortent crénelés.
- Deux signes de verdict partout, à la taille du texte : ✓ et ✗.
- Advance : icônes dessinées une fois en images lissées dans la flash.

## 7. Mouvement

- **Battement d'attention** : trois clignotements à 2 Hz, puis l'état allumé fixe (plus de clignotement sans fin).
- Alterner l'or avec le **fond violet** (contraste 5,6), pas avec le blanc (1,4).
- Aucun fondu ni glissement : la dalle RGB redessine par zones.

## 8. Ton

On tutoie (« Ton choix », « Tu es 5e sur 8 ») ; le verdict tient en un mot et un signe (« ✗ Raté · c'était A »). Les textes existants (« Votre réponse ») sont alignés en même temps que leur écran.

## 9. État : maquettes et implémentation

**Maquettes alignées par cette charte** : Oswald (tous les écrans) ; pastille de couleur (`--me`, Camille = `quiz_buzzer_02`) ; centre du bandeau « Question N/12 » hors `start-*` ; vote et correction du QCM (`qcm-03` à `qcm-08` : cadre et « Ton choix » en couleur du joueur, or sur la bonne réponse avec ✓, rien d'estompé pendant le vote) ; « À toi ! » et « Trop tard » en taille événement (10,5 u = 84 px, SemiBold).

**Restent à dessiner et à implémenter** (sessions suivantes) : bandeau de verdict plein or/rose avec points (QCM), « Tu es 5e sur 8 » sous le podium (`buzzer_username` est dans `game_completed` depuis le 2027-01-01, hub #465), liseré du joueur au podium et au classement, famille d'icônes, trois battements, chrono du SPEED (étude d'ergonomie F1 ; spécifié par la décision #246 ; celui des questions à choix multiples est **fait**, décision #247 : « N s » en Oswald 38 px à droite de l'en-tête avec l'anneau de 44 px, blanc, puis rose `#ff8fa6` à 5 s ou moins ; les chiffres en 84 px et les trois battements d'urgence restent à trancher). Ordre : `feat(rendering)` couleur du joueur (pastille du bandeau implémentée, décision #240), `fix(rendering)` choix en couleur du joueur (fait, décision #241 : l'étiquette est à cheval sur le bord haut de la carte, comme la maquette), `feat(rendering)` verdict et points du QCM.
