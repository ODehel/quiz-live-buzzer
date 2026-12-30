# Décisions de conception — quiz-live-buzzer

Journal append-only des décisions de conception tranchées en session, avec le fait qui les a forcées. Une décision revue donne une **nouvelle** entrée qui référence l'ancienne, jamais une réécriture. Seules les décisions de *conception* y figurent (contrat, emplacement, responsabilité) ; les leçons de méthode restent dans les récaps.

Format : **Contexte** (le fait qui a forcé le choix) · **Décision** · **Conséquences** (ce que ça engage, dettes créées).

L'en-tête de chaque décision porte le **titre du commit** qui l'a livrée, pas son hash : le titre est connu avant le commit, et `git log --grep` le retrouve.

Les décisions antérieures à ce journal sont consignées dans `docs/CDC-FIRMWARE-BUZZER.md` (machine à états §6, protocole §8.1, rendu §8.2, démarrage §9) ; elles n'y sont pas recopiées.

---

## #1 — docs(decisions): drop the physical A-D buttons

**Contexte** — Le matériel est une CrowPanel 5″ (DIS07050H). D'après le wiki d'Elecrow, un seul GPIO du connecteur est libre sans réserve, `GPIO_D` (38) ; les autres broches exposées servent l'I²C du tactile (19, 20), le haut-parleur I²S (17, 18, 42), l'UART de la console (43, 44) ou la carte SD (10 à 13). Les broches 6, 7, 8 et 9 de `ArduinoLocalFeedback` sont sur le bus RGB de la dalle. Olivier a décidé que le buzzer ne compterait plus qu'un bouton rouge pour les questions de rapidité (SPEED), tout le reste passant par l'écran, hors haut-parleurs. Ce bouton n'a pas de LED intégrée.

**Décision** — Le buzzer a **un seul bouton physique**, le bouton rouge (`ButtonInput::Buzz`, `GPIO_D` 38). Les réponses A, B, C et D du mode MCQ sont des **zones tactiles** de l'écran. Il n'y a ni boutons-poussoir A–D ni LED. Le feedback local immédiat d'un appui armé passe par **l'écran** et, éventuellement, le **haut-parleur** intégré.

**Conséquences** —
- Le CDC est aligné sur cette décision (§1, §2, §3, §4, §6). La colonne LED du §8.2 est signalée caduque ; sa réécriture et celle du rendu d'init (§9) restent à faire.
- Le code des boutons physiques A–D (`PhysicalButton` A à D et leur traduction) et `ArduinoLocalFeedback` (quatre broches) sont à retirer, avec leurs tests, dans un `refactor` dédié.
- La dette « pins 6/7/8/9 du retour local » disparaît avec ce retrait ; la dette « zones tactiles figées en 2×2 » devient centrale puisque le tactile porte désormais toutes les réponses MCQ.

## #2 — docs(rendering): move the LED states to the screen

**Contexte** — La décision #1 supprime les LED du buzzer. La colonne LED du CDC §8.2 exprimait pourtant des états utiles : les propositions actives, la bonne réponse, l'attente. Olivier a validé quatre effets d'écran pour les porter, un bandeau seulement (pas tout l'écran) pour le clignotement, et une durée égale à celle du message qui pose l'effet, « on changera si jamais ».

**Décision** — La colonne LED du §8.2 devient une colonne **effet écran**, au vocabulaire fermé : `Zones masquées`, `Zones actives`, `Mettre en évidence zone(x)` et `Bandeau clignotant`. Un effet dure jusqu'au message suivant qui change l'effet. Un effet d'écran porte aussi l'état des zones tactiles : les zones ne sont tactiles que sous `Zones actives`. Le son du feedback local reste un point ouvert (§10 #2).

**Conséquences** —
- La disposition des zones tactiles devient pilotée par le rendu, et non plus figée en 2×2. La dette « zones tactiles figées » est maintenant bornée par ce contrat.
- `DisplayState` devra porter l'effet d'écran en plus du texte LCD, dans une feature à venir (pas dans la session `refactor` suivante).

## #3 — docs(rendering): define the local feedback on the screen

**Contexte** — Le §8.2 ne décrivait que le rendu déclenché par un message du hub. L'appui armé est un déclencheur local (lock-first, §4.2) : entre l'appui et la réponse du hub, le CDC ne disait rien de l'écran, alors que la décision #1 en fait le support du feedback local. Le lock-first rend les zones inactives dès l'appui.

**Décision** — Deux lignes locales sont ajoutées au tableau du §8.2. Un appui sur la zone x (MCQ armé) donne `Mettre en évidence zone(x)` avec la lettre choisie, et le texte « Réponse envoyée ». Un appui sur le bouton rouge (SPEED armé) donne `Zones masquées` et le texte « Buzz envoyé », sans bandeau clignotant : le hub peut avoir accepté un autre buzzer d'abord, donc le bandeau n'est posé qu'à `buzz_accepted`. Le rendu local vaut jusqu'au message suivant du hub. Le son du feedback local reste ouvert (§10 #2).

**Conséquences** —
- `DisplayState`, qui ne reçoit aujourd'hui que des messages entrants, aura besoin d'une seconde entrée pour les appuis locaux (dette ajoutée).
- Pour SPEED, l'appui local n'a qu'un retour textuel ; si c'est trop pauvre à l'usage, une nouvelle décision pourra l'enrichir.

## #4 — fix(feedback): stop driving the display pins on an armed press

**Contexte** — En ouvrant la session de retrait des « boutons physiques A–D » (conséquence de la décision #1), la lecture du code a montré qu'il n'y en a pas : `ButtonInput` A à D est l'énumération partagée que produisent aussi les zones tactiles (`main.cpp`), et seul le bouton rouge est lu en physique. La décision #1 supposait à tort du code mort. Le vrai défaut est ailleurs : `ArduinoLocalFeedback::Acknowledge()` écrivait `HIGH` sur les broches 6, 7, 8 et 9, qui appartiennent au bus RGB de la dalle, sans `Begin()` préalable.

**Décision** — La décision #1 reste valable pour le matériel (un seul bouton physique, le rouge), mais sa conséquence « retirer le code des boutons physiques A–D » est **caduque** : `ButtonInput` A à D est conservé pour le tactile. `ArduinoLocalFeedback` est supprimé et remplacé dans `main.cpp` par `NoLocalFeedback` (implémentation vide). L'interface `LocalFeedback` et `BuzzerBehavior::Acknowledge()` sont conservés : c'est le point d'insertion du rendu local de la décision #3. Les tests de `PhysicalButtonReader` qui décrivaient plusieurs boutons physiques sont supprimés ; les deux tests à un seul bouton sont repris avec le bouton rouge.

**Conséquences** —
- L'appui armé ne touche plus aux broches du bus RGB.
- Le type du commit est `fix` et non `refactor` : l'effet observable change (plus d'écriture sur ces broches).
- La règle multi-boutons de `PhysicalButtonReader` n'est plus testée (dette ajoutée).

## #5 — docs(decisions): choose how the renderer learns the armed mode

**Contexte** — Le §8.2 rend `timer_end` de façon conditionnelle : « Trop tard » et zones masquées si un mode armé est en cours, rien si le buzzer est Inerte. `LcdRenderer.Apply` ne reçoit que le type du message et n'a ni mémoire ni accès au mode. Le mode vit dans `BuzzerBehavior`, et il change aussi sans message du hub : l'appui verrouille (`→ Inert`) avant tout retour du hub. `ConnectionEventHandler.OnMessageReceived` appelle `messageRenderer.Apply` **avant** `hubMessageDispatcher.Dispatch` : au moment du rendu, le mode est celui d'avant le message.

**Décision** — Un port en lecture, `ArmedModeReader`, est implémenté par `BuzzerBehavior` et injecté dans `LcdRenderer`. `BuzzerBehavior` reste la seule source de vérité du mode. Le rendu d'un message se fait **avant** son dispatch : cet ordre est un contrat, non un détail. Deux alternatives écartées : `DisplayState` déduisant le mode des messages vus (duplique la machine du §6 et diverge dès qu'un appui local verrouille) ; `BuzzerBehavior` déclenchant le rendu de `timer_end` via `LocalFeedback` (éclate la table §8.2 en deux chemins et change le sens de `LocalFeedback`).

**Conséquences** —
- Le CDC §8.2 n'est pas modifié : la condition « mode armé courant » y figure déjà.
- Session suivante : `feat(rendering): show "too late" only when a question was armed`, avec un test qui verrouille l'ordre rendu-puis-dispatch.
- Dette ajoutée : l'ordre rendu-puis-dispatch est un contrat implicite, non vérifié par un test existant.


## #6 — docs(decisions): choose how the renderer reads the message payload

**Contexte** — Six messages du §8.2 affichent des données du message, pas un texte fixe. Champs relevés dans les specs du hub (US-011 et US-012, `main` au 2026-11-02) :

| Message | Champs lus |
|---|---|
| `question_title` | `title`, `question_index` |
| `question_choices` | `choices` (tableau de 4 propositions) |
| `question_open` | `title` |
| `timer_tick` | `remaining_seconds` |
| `buzz_locked` | `buzzer_username` |
| `question_result` | `correct_answer`, `correct`, et `player_answer` (MCQ seulement) |

`MessageRenderer::Apply` ne reçoit que le type, et `MessageDeserializer` ne sait extraire que le type. `ConnectionEventHandler` extrait le type puis appelle `Apply(type)` et `Dispatch(type)` : le contenu du message n'est lu nulle part.

**Décision** — `ConnectionEventHandler` analyse le message **une seule fois** en un objet `HubMessage` (le type et l'accès en lecture à ses champs), construit par `MessageDeserializer`, et le passe à `MessageRenderer::Apply`. `LcdRenderer` et `DisplayState` lisent seulement les champs que la table §8.2 demande pour ce type. Le répartiteur (`HubMessageDispatcher`) garde le type seul tant qu'aucun rouge ne lui demande davantage. La dépendance à ArduinoJson reste dans `lib/serialization/`. Un champ requis absent ou de mauvais type laisse l'écran inchangé, comme un type inconnu. La forme exacte de `HubMessage` naît du premier rouge (`timer_tick`, un seul champ numérique), pas d'ici.

Deux alternatives écartées :
- **Passer le JSON brut à `Apply`** : le plus petit changement, mais le message est analysé deux fois et ArduinoJson entre dans `lib/rendering/`. Chaque consommateur répète sa gestion des champs absents.
- **Un second port qui lit « le dernier message reçu »** : crée un couplage temporel caché, du même ordre que celui que la décision #5 a dû rendre explicite.

**Conséquences** —
- La signature de `Apply` change : elle touche `MockMessageRenderer`, `LcdRenderer` et leurs tests. Ce changement mécanique se fait dans une session `refactor` à part, comportement inchangé (tous les rendus restent identiques), avant tout nouveau rouge.
- Ordre des sessions suivantes : `refactor(rendering): pass the whole message to the renderer`, puis `feat(rendering): show the remaining seconds on each timer tick`, puis un message par session.
- Deux points restent à trancher sous leur rouge, non ici : `question_index` est numéroté à partir de 0 dans les exemples du hub, alors que le §8.2 affiche « Question N » (à confirmer côté affichage) ; le texte de `question_choices` doit passer des mots « Question QCM en cours » aux quatre propositions.
- Le §8.2 n'est pas modifié.

## #7 — feat(rendering): wrap long texts on the screen

**Contexte** — `GfxScreen::Show` dessinait une seule ligne en taille 5 : environ 26 caractères tiennent sur les 800 px de la dalle. Le titre de `question_open` peut atteindre 250 caractères (US-005 CA-4), et le nom du buzzer n'a pas de borne relevée. Exigence posée par Olivier : le nombre maximal de caractères d'une question doit tenir sur l'écran, et la taille de la police s'adapte à la longueur du texte.

**Décision** — La mise en page est de la logique pure, dans `lib/rendering/TextLayout` (testée en natif). Elle choisit la plus grande échelle de 5 à 3 pour laquelle le texte, coupé aux espaces, tient en hauteur dans la zone de la dalle (marge de 10 px) ; un mot plus long qu'une ligne est coupé ; un caractère UTF-8 compte pour une colonne et n'est jamais coupé en deux. `GfxScreen` ne fait que mesurer la cellule de la police (`fontWidth()`, `fontHeight()` à l'échelle 1) et dessiner les lignes, centrées. `Screen::Show(text)`, `LcdRenderer` et `DisplayState` ne changent pas.

Garantie : un texte de 250 caractères au plus tient à l'échelle 3 ou plus, quelle que soit la longueur de ses mots. Deux lignes consécutives d'un texte coupé aux espaces contiennent plus de colonnes qu'une ligne (le premier mot de la seconde n'a pas tenu sur la première), soit au plus 2 × ⌈250 / 43⌉ + 1 = 13 lignes pour 19 disponibles ; un test l'éprouve sur des textes dont les mots font de 1 à 60 caractères. Au-delà de la capacité de l'échelle 3, le texte garde l'échelle 3 et déborde (dette).

Alternatives écartées :
- **Une taille unique réduite** : « Raté » ou « Connecté » s'afficheraient aussi petit qu'un titre de 250 caractères.
- **Tronquer avec « ... »** : perd une partie de la question, contraire à l'exigence.
- **Couper dans `GfxScreen`** : le découpage ne serait testable qu'au smoke test.
- **Mesurer la largeur en pixels (`lcd.textWidth`)** : inutile avec une police à chasse fixe, à rouvrir avec la police Latin-étendu.

**Conséquences** —
- L'échelle 3 (cellule de 18×24 px) est la plus petite acceptée : sa lisibilité sur la dalle se juge au smoke test.
- Dettes retirées : « Texte long hors de l'écran » et « Nom du buzzer non borné à l'écran » ; dette ajoutée : `TextLayout` suppose une police à chasse fixe.
- Le rendu de `question_title` (texte composé « Question N : … ») peut venir sans repasser par ce sujet.

## #8 — refactor(rendering): measure text in pixels instead of columns

**Contexte** — `TextLayout` raisonnait en colonnes d'une police à chasse fixe (6×8 px, échelles 5 à 3). Olivier veut remplacer `Font0` par une police de jeu télévisé avec accents (Oswald, graisse normale), dont les glyphes ont des largeurs différentes : le découpage doit se faire sur des largeurs en pixels. Changer la mesure et la police dans la même session mêlerait un refactor (comportement inchangé) et une feature (rendu différent, smoke test obligatoire).

**Décision** — Un port `TextMeasurer` (`SizeCount`, `Width(texte, taille)`, `LineHeight(taille)`, taille 0 = la plus grande) est injecté dans `TextLayout`, qui découpe aux espaces tant que `Width` tient dans la zone et choisit la plus grande taille dont `nombre de lignes × LineHeight` tient en hauteur. `MonospaceTextMeasurer` reproduit exactement l'ancien comportement (cellule × échelle, un caractère UTF-8 = une cellule). `GfxScreen` l'instancie avec `fontWidth()` et `fontHeight()` et dessine à `ScaleOf(taille)`. Le décompte des caractères UTF-8 passe dans `Utf8.h`.

Alternatives écartées :
- **Interroger `lcd.textWidth` depuis `TextLayout`** : la logique redeviendrait invisible aux tests natifs (injection de dépendance plutôt que dépendance à LovyanGFX, comme `Screen` côté C#).
- **Faire le refactor et la police dans une seule session** : un seul commit, mais un diff qui mélange « rien ne change » et « tout change à l'écran ».

**Conséquences** —
- Comportement inchangé : les 21 tests existants de `TextLayout` passent avec les mêmes attendus (le découpage en colonnes s'écrit avec une mesure d'un pixel par caractère) ; le smoke test de la PR #28 doit donner les mêmes écrans.
- Cinq tests sur une police proportionnelle fictive (et deux sur le mesureur à chasse fixe) prouvent que la largeur et la hauteur viennent bien du mesureur.
- Prochaine session : `feat(rendering): show accented characters in a quiz font` (adaptateur de mesure sur les glyphes réels, génération de la police, garantie des 250 caractères recalculée).

## #9 — chore(rendering): provide the quiz font and read its glyph widths

**Contexte** — Le port `TextMeasurer` et `ProportionalTextMeasurer` existent (décision #8) mais aucune police réelle n'est générée. Olivier veut Oswald Regular, lisible depuis 50 cm. Générer la police, la brancher et régler l'écran dans une seule session mêlerait du code dormant et un changement visible à l'écran : Olivier a coupé en deux (`chore` ici, `feat` ensuite).

**Décision** —
- Trois tailles d'Oswald Regular en `lgfx::GFXfont` à 1 bit, corps de 30, 38 et 48 px (cap-height de 24, 31 et 39 px, soit environ 3,3, 4,2 et 5,3 mm sur une dalle de 0,136 mm par pixel), U+0020 à U+00FF. Olivier a confirmé trois tailles. La plus petite vise la limite de lisibilité à 50 cm ; le smoke test de la session `feat` tranche.
- Un script Python (`scripts/generate-gfx-font.py`, FreeType) les génère dans `src/fonts/`, avec la licence OFL, le commit source et l'empreinte de la police (`src/fonts/README.md`).
- `ReadFontMetrics` (`lib/rendering/GfxFontMetrics.h`) remplit `FontMetrics` depuis tout objet qui expose `first`, `last`, `yAdvance` et `glyph[i].xAdvance` : `lgfx::GFXfont` en production, une fausse police dans les tests. Un code que la police ne dessine pas avance comme `?`. Un code de contrôle (0x7F à 0x9F) reçoit le glyphe de `?` à la génération, pour que la mesure et le dessin s'accordent.

Alternatives écartées :
- **`fontconvert` d'Adafruit** : il demande les en-têtes de FreeType, absents de l'environnement de session ; le script Python reproduit son format (bits empaquetés sans remplissage entre les lignes).
- **Police lissée (VLW)** : non évaluée (mesure, Flash) ; Olivier avait validé le GFXfont. À rouvrir si le smoke test juge le 1 bit trop crénelé.
- **Un type commun `GfxFont` dans `lib/`** : il faudrait recopier les données de LovyanGFX ou en dépendre dans les tests natifs ; le gabarit évite les deux.
- **Ajouter `œ`, `Œ`, `’`, `…` et `€` dès maintenant** : ils sont hors Latin-1, donc hors plage contiguë ; il faudrait une plage d'encodage LovyanGFX et étendre `FontMetrics`. Consigné en dette.

**Conséquences** —
- Rien dans `src/` n'inclut ces fichiers : le binaire `esp32` est inchangé (Flash de référence : 76,4 %, 1 001 393 octets sur 1 310 720, mesuré par Olivier sur `main` le 2026-11-03). Branchées, les trois polices ajoutent environ 38 Ko (30 499 octets de bitmaps et 8 064 de tables de glyphes), soit environ 79,3 %.
- `ReadFontMetrics` suppose des glyphes contigus de `first` à `last` (pas de plage d'encodage) et la présence de `?` : vrai pour les polices générées ici.
- Un code hors de la police (par exemple `œ`) n'est pas dessiné par LovyanGFX, qui avance de la largeur d'un espace (lecture de `GFXfont::updateFontMetric`). La mesure lui compte la largeur de `?` (14, 18 et 23 px contre 7, 9 et 11 pour l'espace) : elle surestime, donc le texte se coupe plus tôt et ne déborde jamais. Alignée sur l'espace, elle serait exacte, mais cela change `FontMetrics::Advance`, hors de cette session.
- `yAdvance` d'Oswald vaut environ 1,48 em (44, 56 et 71 px) : l'interligne se règle dans la session `feat`.
- Prochaine session : `feat(rendering): show accented characters in a quiz font` (brancher `ProportionalTextMeasurer` dans `GfxScreen`, recalculer la garantie des 250 caractères, smoke test).


## #10 — feat(rendering): show accented characters in a quiz font

**Contexte** — Les trois polices Oswald (décision #9) et `ProportionalTextMeasurer` (décision #8) existent mais `GfxScreen` dessine encore avec `Font0` agrandie, sans accents lisibles. Le `yAdvance` natif d'Oswald (environ 1,48 em) donne un interligne trop large pour un texte de quiz.

**Décision** —
- `GfxScreen` construit un `ProportionalTextMeasurer` avec `ReadFontMetrics` sur les trois polices (48, 38 et 30 px, de la plus grande à la plus petite), dessine avec la police de la taille que choisit `TextLayout` (`setFont`, échelle 1) et espace les lignes de la hauteur de ligne du mesureur. Son constructeur ne change pas : `main.cpp` est inchangé.
- L'interligne est réglé dans `ReadFontMetrics(font, lineSpacingPercent)` : hauteur de ligne = `yAdvance` × pourcentage, arrondie au pixel le plus proche. La constante `QuizLineSpacingPercent` vaut 90 %, soit 64, 50 et 40 px. Première valeur : 82 %, mais le smoke test du 2026-11-03 a montré les descendants (`q`, `g`, `y`) mordre sur les accents de la ligne suivante (dégagement mesuré de −2, −2 et −3 px) ; à 90 %, il est de 4, 2 et 1 px. Un test natif fige ce dégagement (hauteur d'accent et profondeur de descendant lues dans la police) pour la plus petite taille, la plus serrée.
- La garantie des 250 caractères (choix d'Olivier : un texte réaliste, pas le pire cas) est figée dans deux tests natifs de `TextLayout` : un titre français de 243 caractères, en minuscules et tout en majuscules, tient (4 lignes de 40 px) à la plus petite taille avec les largeurs réelles d'Oswald 30 px. Ces largeurs viennent de `test/fixtures/OswaldRegular30Advances.h`, extraites de l'en-tête de police par `scripts/extract-font-advances.py` (option A).

Alternatives écartées :
- **Fausses largeurs « réalistes » dans les tests (option B)** : plus simple, mais elles ne prouvent rien sur la vraie police.
- **Un interligne en paramètre de `TextMeasurer`** : le port ne gagne rien, la hauteur de ligne est déjà une donnée de `FontMetrics`.
- **Garantir le pire cas** : impossible à la plus petite taille. Mesuré : 250 `¼` ou des mots de 18 `W` donnent 13 lignes, soit 520 px pour 460 (voir `DEBTS.md`).

**Conséquences** —
- LovyanGFX centre, avec une police GFX, la boîte d'encre de toute la police (accents compris, 40, 50 et 62 px) sur le point donné, et non la hauteur de ligne : `fontHeight()` ne sert donc plus d'interligne. Les boîtes d'encre de deux lignes voisines se recouvrent de quelques pixels ; seul compte le dégagement entre l'encre, figé par le test ci-dessus.
- Le build `esp32` n'a pas été lancé dans la session (PlatformIO absent) : `GfxScreen.h` est vérifié en syntaxe contre les vraies structures `GFXfont` de LovyanGFX 1.2.36, et le Flash visé (environ 79,3 %) reste à mesurer au smoke test.
- `MonospaceTextMeasurer` n'est plus utilisé en production (dette).


## #11 — feat(rendering): show œ and typographic symbols in a quiz font

**Contexte** — Les polices Oswald ne couvraient que Latin-1. `Œ`, `œ`, `’`, `…` et `€` n'avaient pas de glyphe : LovyanGFX ne dessine rien pour eux et avance d'un espace (« cœur » s'affichait « c ur »), alors que la mesure leur comptait la largeur d'un `?` (décision #9).

**Décision** —
- Les cinq glyphes sont rangés après les 224 de Latin-1 (indices 224 à 228) et déclarés par cinq `lgfx::EncodeRange` (`{start, end, base}`) : Latin-1, U+0152-U+0153, U+2019, U+2026, U+20AC. La police porte `last` = 0x20AC, `range_num` = 5 et le tableau de plages. Lecture du source de LovyanGFX 1.2.36 (`GFXfont::getGlyph`, `getDefaultMetric`) : le code `start` + k dessine le glyphe d'indice `base` + k.
- `scripts/generate-gfx-font.py` génère ces glyphes (liste `EXTRA_CODES`) et les plages ; un code de la liste absent de la police arrête le script. Les trois polices sont régénérées : les bitmaps et les glyphes de Latin-1 sont inchangés, seuls des glyphes et des plages sont ajoutés.
- `FontMetrics` reçoit, en troisième paramètre optionnel, les avances des codes hors Latin-1 (code -> avance) ; tout autre code avance toujours comme `?`. `ReadFontMetrics` lit `range_num` et `range` comme LovyanGFX (`FindAdvance`) : les codes des plages au-delà de 0xFF gardent leur avance. Sans plage (`range_num` à 0), le comportement est celui de la décision #9.
- `scripts/extract-font-advances.py` copie aussi, dans la fixture de test, le code et l'avance des cinq glyphes (20, 21, 5, 17 et 15 px en Oswald 30 px).

Alternatives écartées :
- **Ne traiter que `œ` et `’`** : le mécanisme (plages) coûte pareil pour cinq glyphes, et la dette ne se solde qu'entière.
- **Une table de codes écrite en dur dans `ReadFontMetrics`** : la lecture des plages de la police suffit, sans liste à tenir en double.
- **Mesurer les codes absents comme un espace** : ne change pas, `?` reste une surestimation sans danger.

**Conséquences** —
- La boîte d'encre de la police ne change pas (33 + 7, 41 + 9 et 51 + 11 px, avec ou sans les cinq glyphes) : l'interligne à 90 % reste valable.
- Poids : les données ajoutées pèsent 1 034 octets (764 de bitmaps, 180 de glyphes, 90 de plages), mais le smoke test du 2026-11-04 a mesuré +3 196 octets au total : Flash 79,8 % (1 046 093 octets sur 1 310 720) contre 79,6 % (1 042 897) avant. Les 2 162 octets en plus de l'estimation s'expliquent à peu près (mesure x86 en `-Os`, indicative, non Xtensa) : environ 1,4 Ko pour la `std::map` de `FontMetrics` (487 octets dans le code de la police, environ 900 dans libstdc++ : `_Rb_tree_insert_and_rebalance`, `_Rb_tree_increment`, `_Rb_tree_decrement`) et environ 0,9 Ko pour le code de lecture des plages (`ReadFontMetrics` et `FindAdvance`, 874 octets), que l'estimation ne comptait pas. Remplacer la `std::map` par un petit vecteur gagnerait environ 1,4 Ko (0,1 point de Flash), comportement inchangé : `refactor` à faire au besoin, si le Flash devient serré. Sans conséquence à ce niveau de remplissage.
- Le générateur Python n'a pas de test : la lecture des plages a été recoupée à la main avec FreeType (avances concordantes pour 195 codes dans chacune des trois polices, aucun code hors plage résolu à tort).


## #12 — feat(rendering): show the four choices when a question is opened

**Contexte** — `question_choices` portait un texte provisoire (« Question QCM en cours »). Le §8.2 demande « les 4 propositions A/B/C/D » avec l'effet `Zones actives`, sans dire comment les composer en un seul texte LCD.

**Décision** —
- Le texte est composé : « A : … » à « D : … », une proposition par ligne (séparateur `\n`, que `TextLayout` coupe depuis la session `break a text at line feeds`).
- `HubMessage` porte `choices` comme un `std::vector<std::string>` ; `MessageDeserializer` le lit seulement si `choices` est un tableau **dont tous les éléments sont du texte**. Sinon le message n'a pas de `choices` et l'écran reste inchangé (règle de la décision #6).
- La cardinalité n'est pas vérifiée : le contrat du hub garantit quatre propositions (choix d'Olivier, « gravé dans le marbre pour l'instant »). `DisplayState` composera pourtant ce qu'on lui donne, avec les lettres A, B, C… selon la position, sans indexer en dur : un tableau plus court n'est pas un comportement indéfini.

Alternatives écartées :
- **Un rendu par zone** (une proposition dans chaque zone tactile) : relève de la feature « disposition dynamique des zones » (dette de `main.cpp`), pas de cette session.
- **Écran inchangé si le nombre de propositions n'est pas quatre** : une validation de plus que le contrat du hub ne demande ; à rouvrir si le hub cesse de garantir quatre.

**Conséquences** —
- `HubMessage::HasChoices()` n'a pas de consommateur de production : `DisplayState` s'en sert, mais le tableau vide donnerait le même texte vide (mutant équivalent). On le garde par cohérence avec les autres champs.
- L'effet `Zones actives` n'est pas porté par cette session (feature « effets d'écran »).
- Non vu à l'écran : le rendu de quatre lignes, et d'une proposition longue qui passe à la ligne, se juge au smoke test (`fake-hub.ps1`, entrées `d` et `f`).

## #13 — feat(rendering): show the result of a question

**Contexte** — Le §8.2 demande pour `question_result` un « Résultat (bonne réponse + réponse joueur) » en MCQ, « validé » ou « raté » en SPEED, sans en fixer les mots. La distinction MCQ/SPEED se déduit du contenu du message (§8.2). Le hub (US-011 CA-25, US-012 CA-31) envoie aussi `points_earned` et `cumulative_score`.

**Décision** (libellés choisis par Olivier à la porte 1) —
- **MCQ** (`correct_answer` est une seule lettre de `A` à `D`) : « Bonne réponse : B », puis, à la ligne suivante, « Votre réponse : C » seulement si `player_answer` est présent et textuel. Sans réponse du joueur, une seule ligne.
- **SPEED** (sinon) : « Validé » si `correct` est `true`, « Raté » s'il est `false`. La bonne réponse en clair n'est pas affichée.
- **Champ requis absent ou de mauvais type** : écran inchangé (décision #6) — `correct_answer` dans tous les cas, `correct` en plus en SPEED. `player_answer` est facultatif.
- `HubMessage` porte `correct_answer` (texte), `correct` (booléen, distinguant `false` d'absent) et `player_answer` (texte). `points_earned` et `cumulative_score` ne sont pas lus : aucun rendu ne les demande.

Alternatives écartées :
- **Afficher la bonne réponse en SPEED** (« Validé » puis « Réponse : Paris ») : le texte de la réponse peut être long et le §8.2 ne la demande pas.
- **Déduire MCQ/SPEED de `player_answer`** : absent aussi pour un MCQ sans réponse du joueur ; le §8.2 fixe la règle sur `correct_answer`.

**Conséquences** —
- Une réponse SPEED qui serait une seule lettre de `A` à `D` (« B ») serait prise pour un MCQ : le contrat du hub (SPEED renvoie un texte de réponse) l'exclut, la limite est assumée.
- `player_answer` à `null` (joueur sans réponse, enregistré avec `answer: null` côté hub, US-011 CA-34) est traité comme absent ; non vérifié contre le hub, qui n'émet pas encore ce message.
- Les effets d'écran (zone mise en évidence, bandeau clignotant, zones masquées) ne sont pas portés par cette session (feature « effets d'écran »).
- Non vu à l'écran : le rendu se juge au smoke test (`fake-hub.ps1`, entrées `g` à `j`).

## #14 — feat(rendering): show the four choices as tappable zones

**Contexte** — `question_choices` s'affichait comme un seul texte de quatre lignes (décision #12). Le §8.2 lui donne l'effet `Zones actives` : les zones A–D sont affichées. `Screen` ne savait que `Show(texte)`.

**Décision** (choix d'Olivier à la porte 1 : chaque quadrant contient la proposition entière) —
- `Screen` gagne `ShowZones(zoneTexts)` : un texte par zone, en grille 2×2 (A en haut à gauche, B en haut à droite, C en bas à gauche, D en bas à droite), le découpage des zones tactiles de `main.cpp`. Chaque texte est mis en page dans son quadrant (`TextLayout`), avec un cadre.
- `DisplayState::ZoneTextsFor(message)` donne les textes (« A : … » à « D : … », lettre selon la position) pour `question_choices`, une liste vide pour tout autre type de message ou sans `choices`. Il reste sans état.
- `LcdRenderer` appelle `ShowZones` quand la liste n'est pas vide, `Show` sinon. `question_choices` n'a plus de texte plat (`LcdTextFor` rend une chaîne vide).

Alternatives écartées :
- **Un paramètre d'effet sur `Show`** (`Show(texte, effet)`) : un seul effet existe ; un type d'effet se justifiera avec le deuxième (« Mettre en évidence »), pas avant.
- **La lettre seule dans le quadrant, le texte ailleurs** : le texte des propositions ne serait plus relié à la zone qu'on touche.

**Conséquences** —
- Le tactile reste actif sur tout l'écran (zones figées de `main.cpp`) : seul le dessin change. Les effets « Zones masquées » et « Mettre en évidence » restent à faire ; un appui MCQ affiche toujours « Réponse envoyée » en plein écran, ce qui efface les quadrants.
- Le découpage 2×2 vit à deux endroits (`GfxScreen`, `main.cpp`) : noté dans `DEBTS.md`.
- Non vu à l'écran : une proposition de 40 caractères dans un quadrant de 400×240 px (zone de texte 380×220), à juger au smoke test (`fake-hub.ps1`, entrées `d` et `f`).

## #15 — feat(rendering): highlight the correct answer in the result

**Contexte** — `question_result` MCQ affichait « Bonne réponse : B » en texte plein écran (décision #12), alors que le §8.2 lui donne l'effet `Mettre en évidence zone(correct_answer)`. Le message ne porte pas les propositions : pour garder les quadrants visibles, quelqu'un doit les retenir.

**Décision** (choix d'Olivier à la porte 1 : texte dans un bandeau en haut, quadrants rétrécis dessous, mise en évidence statique) —
- `Screen` gagne `HighlightZone(zoneIndex, text)` : le texte dans un bandeau (le quart de la hauteur), les quadrants des dernières propositions dessous, la zone `zoneIndex` en blanc plein.
- `DisplayState::HighlightedZoneFor(message)` donne l'indice (0 à 3) pour un `question_result` dont `correct_answer` est une lettre A–D, `DisplayState::NoZone` (−1) sinon. Il reste sans état. Un entier plutôt qu'un `std::optional` : le build `esp32` a refusé `<optional>` (le toolchain n'est pas en C++17), alors que les tests natifs le compilaient.
- `LcdRenderer` appelle `HighlightZone(zone, texte)` quand une zone est désignée, sinon l'ancien chemin (`ShowZones`, `Show`).
- `GfxScreen` retient les textes du dernier `ShowZones` (`lastZoneTexts`) et les redessine.

Alternatives écartées :
- **`DisplayState` retient les propositions** : il deviendrait à état, et les deux instances (`LcdRenderer`, `ScreenLocalFeedback`) devraient être partagées ; c'est la feature « effets d'écran », pas cette tranche.
- **Un seul `ShowZones(textes, zone, bandeau)`** : paramètres facultatifs sur un contrat qui n'a qu'un appelant par cas, YAGNI.
- **Rétrécir aussi les quadrants de `question_choices`** : le tactile couvre 800×480 en dur (`main.cpp`) ; des quadrants dessinés plus petits que les zones tactiles se liraient de travers à l'appui. `question_choices` reste plein écran.

**Conséquences** —
- Le clignotement n'est pas porté (horloge absente) : dette au `DEBTS.md`. La mise en évidence de la lettre choisie à l'appui local non plus (`AcknowledgeAnswer` sans lettre) : elle reste dans « Table de rendu §8.2 incomplète ».
- L'état des propositions vit dans l'adaptateur, non testable nativement, et peut être périmé : voir `DEBTS.md`.
- Non vu à l'écran : la hauteur des quadrants rétrécis (180 px) avec une proposition de 36 caractères, et le contraste du texte noir sur la zone blanche (`fake-hub.ps1`, entrées `d`, `f`, `g`, `h`, `i`).


## #16 — feat(rendering): highlight the chosen answer when the player taps

**Contexte** — La décision #3 donne à l'appui MCQ l'effet `Mettre en évidence zone(x)` et le texte « Réponse envoyée ». Le firmware n'affichait que le texte, en plein écran, ce qui effaçait les quadrants : `AcknowledgeAnswer()` ne portait pas la lettre choisie.

**Décision** (choix d'Olivier à la porte 1 : mise en évidence en plein écran, **sans texte**, « plus proche du rendu final ») —
- `LocalFeedback::AcknowledgeAnswer(char)` porte la lettre ; `BuzzerBehavior::OnMcqPressed` la transmet.
- `Screen` gagne `HighlightChosenZone(zoneIndex)` : les dernières zones affichées, en plein écran (le découpage de `ShowZones`, donc celui des zones tactiles), la zone touchée en blanc plein, aucun texte ajouté.
- `DisplayState::ZoneIndexForAnswer(letter)` (statique, sans état) donne l'indice 0 à 3, `NoZone` hors A–D ; `HighlightedZoneFor` et `IsLetterAnswer` s'appuient sur lui (un seul endroit définit l'intervalle A–D). `ScreenLocalFeedback` ne fait rien pour une lettre inconnue.
- Le texte « Réponse envoyée » est retiré (`LcdTextForAnswerSent` supprimé). Cette décision remplace la partie « texte » de la #3 pour l'appui MCQ ; le texte de l'appui SPEED (« Buzz envoyé ») est inchangé.

Alternatives écartées :
- **La lettre en paramètre avec `HighlightZone` et son bandeau** : ajoute un second écran au dessin rétréci, à 40 % de la hauteur près des zones tactiles ; le texte aurait gardé une place que le rendu final n'a pas.
- **`DisplayState` retient la zone choisie, instance partagée** : YAGNI, aucun rouge ne l'exige. Les deux instances restent sans état.

**Conséquences** —
- Avec le vrai hub, `answer_received` arrive juste après l'appui et affiche « Réponse enregistrée » en plein écran (§8.2) : la mise en évidence ne dure que jusqu'à ce message. Voir `DEBTS.md`.
- `HighlightChosenZone` redessine les textes retenus par `GfxScreen` (`lastZoneTexts`) : périmés si l'appui suit une `question_choices` dont les propositions étaient inexploitables (le buzzer est armé, l'écran n'a pas été redessiné).
- Non vu à l'écran : le blanc plein sous la zone touchée, texte noir (`fake-hub.ps1`, entrée `d`, puis un appui par quadrant).


## #17 — feat(rendering): keep the chosen answer visible when the hub acknowledges it

**Contexte** — `answer_received` affichait « Réponse enregistrée » en plein écran (§8.2 : `Zones masquées`), ce qui effaçait la zone mise en évidence par l'appui local (#16) presque aussitôt avec le vrai hub : le retour visuel du choix ne durait pas.

**Décision** (choix d'Olivier à la porte 1 : zones conservées, texte dans un bandeau **en haut**) —
- Le CDC §8.2 gagne l'effet `Zones conservées` et l'applique à `answer_received` : zones inactives sous un bandeau, zone choisie toujours en évidence. Déroge à la ligne précédente du tableau (`Zones masquées`).
- `Screen` gagne `ShowBanner(text)`. `DisplayState::KeepsZonesFor(message)` (sans état) dit quels messages gardent les zones (aujourd'hui : `answer_received`) ; `LcdRenderer` appelle `ShowBanner` au lieu de `Show`.
- `GfxScreen` retient la zone touchée (`lastChosenZone`, posée par `HighlightChosenZone`, effacée par `ShowZones`) et redessine le même écran que `question_result` (`HighlightZone`) : bandeau en quart de hauteur, quadrants rétrécis dessous.

Alternatives écartées :
- **Bandeau posé par-dessus l'écran courant, sans redessiner** : il aurait recouvert la moitié haute des zones A et B (texte centré à mi-hauteur).
- **`DisplayState` retient la lettre choisie** : YAGNI, aucun rouge ne l'exige ; l'état reste au bord, déjà porteur des textes de zones.

**Conséquences** —
- Les quadrants rétrécissent quand l'accusé arrive (plein écran → sous le bandeau) : saut de mise en page assumé, identique à l'écran de résultat.
- `answer_received` sans appui local préalable (hub qui répond à un `answer` venu d'ailleurs) : aucune zone en évidence, bandeau + zones seulement.
- Un `answer_received` reçu sans `question_choices` préalable redessinerait les propositions de la question précédente (`Show` ne les efface pas) : voir `DEBTS.md`.
- Non vu à l'écran : le bandeau au-dessus du quadrant touché, après un appui puis `a` du faux hub.


## #18 — fix(input): ignore touches on answer zones that are not displayed

**Contexte** — La décision #2 pose que les zones ne sont tactiles que sous `Zones actives`. Le firmware gardait pourtant quatre zones codées en dur (800×480, `main.cpp`), actives sur tous les écrans : seul l'armement de `BuzzerBehavior` empêchait de lire un appui sur une zone absente de l'écran. Le découpage vivait en deux endroits (`main.cpp` pour le tactile, `GfxScreen::DrawZones` pour le dessin, qui divisait `lcd.width()` par deux).

**Décision** (cadrage validé par Olivier à la porte 1, 2026-11-09) —
- `ZoneGrid` (`lib/rendering`) : la grille 2×2 (largeur, haut, hauteur de l'aire → rectangle de chaque zone), pure et testée. `GfxScreen::DrawZones` et les zones tactiles s'en servent : un seul découpage.
- `TappableZonesScreen` décore `Screen` : `ShowZones` pose une zone tactile par texte affiché (quatre au plus, comme le dessin) sur la grille plein écran ; `Show`, `HighlightZone`, `HighlightChosenZone` et `ShowBanner` les retirent. `LcdRenderer` et `ScreenLocalFeedback` reçoivent le décorateur ; `TouchZoneReader` lit son vecteur, inchangé.
- `PanelWidth` et `PanelHeight` (`main.cpp`) : source unique de la configuration LGFX et des zones tactiles.

Alternatives écartées :
- **`DisplayState` porte l'état tactile (effet d'écran)** : il deviendrait à état et les deux instances devraient être partagées, c'est la feature « effets d'écran » (décision #2), pas cette tranche.
- **Zones tactiles sous le bandeau** (`HighlightZone`, `ShowBanner`) : sans objet, les zones y sont inactives (§8.2).
- **Lire la taille par `lcd.width()`** : `lcd` est construit comme global et initialisé dans `setup()` ; non vérifié que la taille est déjà connue à la construction, d'où des constantes partagées avec la configuration.

**Conséquences** —
- Un appui sur une zone qui n'est pas à l'écran est ignoré. Le comportement change dans deux cas limites, acceptés (voir `DEBTS.md`) : `timer_tick` pendant un MCQ armé (`Show` efface les zones et le tactile ; l'appui sur l'écran vide marchait avant) ; `question_choices` aux propositions inexploitables (écran et zones tactiles inchangés).
- Zones retirées : un doigt resté posé sur un quadrant pendant qu'un nouveau `ShowZones` arrive déclencherait un appui (`lastButton` repassé à `Unknown`). Improbable, non vu.
- Non vu à l'écran : tout le smoke test (`TappableZonesScreen`, `GfxScreen::DrawZones` refactoré et `main.cpp` ne sont validés que par lui et par une vérification de syntaxe `gnu++11` sur stub).

## #19 — docs(mockups): draw the MCQ question screens

**Contexte** — Les écrans du buzzer ont été construits un effet à la fois (décisions #2 à #17), en noir et blanc, sans vue d'ensemble. Olivier juge le rendu actuel « pas beau » et veut un rendu cible à mi-chemin entre un jeu télévisé et un écran de smartphone en paysage ; il envisage aussi de changer l'écran pour un plus puissant, voire plus grand, et d'utiliser LVGL pour le rendu (rien n'est décidé).

**Décision** (cadrage validé par Olivier à la porte 1, 2026-11-09 ; le détail visuel est une **proposition de Claude, à valider à la revue de PR**) —
- Les maquettes sont des pages HTML statiques, **une par écran**, dans `docs/mockups/` (`index.html` les montre toutes). Elles représentent le rendu **cible**, pas l'existant, et ne changent ni le CDC ni le code.
- Dimensions en unités relatives à la largeur (1u = 1 % ; 8 px à 800 px), ratio 5:3 : la maquette suit un changement de taille d'écran.
- Formes simples seulement (rectangles arrondis, cercles, arcs, aplats, opacité), réalisables en LVGL comme en LovyanGFX ; le fond est un dégradé vertical à deux teintes, natif en LVGL.
- Police : Barlow Semi Condensed (OFL), graisses 600, 700 et 800, fichiers `woff2` versionnés dans `docs/mockups/fonts/`.
- **Bandeau du haut sur chaque écran** (demande d'Olivier, 2026-11-09) : le nom du joueur à gauche, ses points puis son classement (« 2e/6 ») juste après, « Buzz’O’Live » au centre, à droite une icône d'état de la liaison avec le hub (blanche si la connexion fonctionne, barrée et rouge sinon) puis le taux de charge de la batterie avec une icône dont le remplissage suit la charge. Le bandeau de texte LCD et le chrono passent dessous. Proposés en plus : nom tronqué par « … » pour ne pas toucher le titre, pourcentage et icône en rouge à 20 % ou moins.
- Langage visuel (charte plus gaie, demandée par Olivier le 2026-11-09 : moderne, mais proche des jeux télé) : fond de plateau violet vif en dégradé vertical, bandeau du haut violet foncé ; **un en-tête unique** qui réunit le bandeau du CDC (texte LCD) et le chrono (anneau + secondes) ; réponses en cartes blanches arrondies 2×2, texte indigo, la lettre dans une pastille de couleur propre (A cyan, B rose, C orange, D vert) ; **le jaune doré est le seul marqueur d'état** (choisie, bonne réponse, points), le rouge marque l'erreur (réponse fausse du joueur cerclée, temps écoulé, batterie faible), les autres cartes s'estompent.

**Conséquences** (si la proposition est validée) —
- Le CDC §8.2 n'est **pas** modifié par cette session : voir `DEBTS.md`, « Rendu cible des maquettes non reporté ». Écarts à arbitrer : l'appui local ne se fait plus « en plein écran » mais sous l'en-tête ; le chrono vit dans l'en-tête (le CDC ne dit pas où il va quand les zones occupent l'écran) et passe au rouge sous 5 s (seuil proposé) ; « Question N » reste affiché dans l'en-tête pendant les propositions ; les propositions n'ont plus le préfixe « A : » (la lettre est dans la pastille).
- **Le bandeau du haut demande des données que le firmware n'a pas, sauf l'état de la liaison** : le nom du joueur (le firmware ignore son participant, CDC §8.1 ; `auth_success` porte un `username`, dont on ne sait pas s'il désigne le compte du buzzer ou le joueur), ses points et son classement (aucun message du protocole n'en porte ; à définir côté hub, avec le nombre de joueurs) et le niveau de batterie (mesure matérielle non vérifiée sur la CrowPanel 5″ ; un buzzer sans batterie n'aurait rien à afficher). Aucune n'est spécifiée ni vérifiée ici. L'état de la liaison existe déjà côté firmware (`ConnectionEventHandler`, `ReconnectionPolicy`) ; l'icône reflète la liaison avec le hub, pas seulement le Wi-Fi, et son état « en cours de reconnexion » n'est pas maquetté. Le comportement des zones pendant une coupure n'est pas spécifié (CDC §5).
- Pire cas de texte (`qcm-02e`) : une proposition de 40 caractères (maximum du hub) ne tient pas en trois lignes à 40 px (essai : quatre lignes, qui touchent les bords de la carte). La maquette réduit donc le texte à 30 px, avec **une seule taille pour les quatre cartes**, choisie sur la plus longue ; `GfxScreen` choisit aujourd'hui une taille **par texte** (`TextLayout`), ce qui donnerait des cartes de tailles différentes. Le titre de 250 caractères n'est pas maquetté.
- `DisplayState` ne peut plus se limiter à un texte : l'en-tête demande un modèle (titre de question retenu, chrono, texte d'en-tête, zones, zone choisie). C'est la sum-type déjà prévue pour les messages à contenu variable.
- Candidat pour une session ultérieure : un prototype LVGL (empreinte Flash mesurée : le firmware est à 80,2 %, la dalle et la version de LVGL restent à choisir). Il remplacerait `GfxScreen` et probablement la couche tactile, le port `Screen` restant la couture. Ses animations natives pourraient dispenser du port `Clock` prévu pour le clignotement. Non décidé : le changement d'écran peut le rendre caduc.

## #20 — docs(mockups): show a character reacting to the result

**Contexte** — Olivier veut rendre le quiz plus drôle : à la révélation de la réponse, un petit personnage à son image est heureux si la réponse est bonne, déçu ou en colère si elle est fausse. Il veut un avatar par joueur et une dizaine de réactions, au choix de Claude parmi celles d'un jeu télé. Suite de la décision #19 (maquettes).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Emplacement** : une réaction plein écran d'environ 1,5 s avant l'écran de résultat, le personnage en grand à gauche dans un médaillon, un libellé à droite. Le bandeau du haut reste. Écartés : un médaillon dans l'en-tête (trop petit pour lire l'émotion à 50 cm), une colonne à gauche de l'écran de résultat (rétrécit les cartes, déjà justes au pire cas de texte).
- **Dix réactions**, tirées au hasard dans la catégorie de la situation, sans état côté firmware : bonne réponse (Ravi, Hilare, Amoureux, Malin, Taquin), mauvaise réponse (Déçu, En colère, Dépité, Sonné), sans réponse (Endormi). Chacune a son libellé (« Bravo ! », « Raté… », « Pas de réponse »…) ; le fond du médaillon dit la situation (or, rose, lavande).
- **Style** : avataaars (Pablo Stanley) généré avec DiceBear, d'après les photos d'Olivier (cheveux courts, barbe légère, lunettes). Choisi contre Lorelei (CC0) dont les expressions étaient trop discrètes. Hilare est modifié à la main (larmes de joie) : sa première version, bouche ouverte, était la moins lisible, la barbe cachant la bouche.
- **Format** : une page par réaction (`reaction-NN-*.html`), dix SVG transparents dans `docs/mockups/avatars/` avec leurs paramètres et la licence (`README.md`).

**Conséquences** (si la proposition est validée) —
- Un avatar par joueur ne tient pas dans le Flash : le hub les générerait (DiceBear tourne en Node), le buzzer les téléchargerait au démarrage (précédent : `play_sound_url`) pour les garder en PSRAM. À 300 px en RGB565, une image pèse environ 176 Ko, soit environ 1,76 Mo les dix (1,15 Mo à 240 px). La taille de la PSRAM n'est pas vérifiée. Le protocole (message ou champ d'avatar), le choix de l'avatar dans Angular et la génération côté hub restent à définir : voir `DEBTS.md`.
- La réaction suppose une temporisation (port `Clock`, comme le clignotement) et un tirage au hasard. Le CDC §8.2 ne la décrit pas : elle s'ajoute à `question_result`.
- Licence : avataaars est « libre pour usage personnel et commercial », pas CC0. Le dépôt est public et le personnage reprend le visage d'Olivier, ce qu'il a accepté.
- « Dépité » (yeux au ciel) reste la réaction la moins lisible ; Olivier l'a gardée.

## #21 — docs(mockups): add a female character to the reactions

**Contexte** — Olivier veut aussi un avatar féminin avec les mêmes dix réactions (suite de #20), d'après trois photos qu'il a fournies.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- Un second personnage avataaars, mêmes dix réactions, mêmes libellés, mêmes fonds de médaillon, mêmes larmes de joie dessinées à la main pour Hilare ; dix SVG `*-f.svg` et **dix pages de plus** `reaction-NN-*-f.html` (vingt pages de réaction au total). Écarté : un paramètre `?avatar=f` en JavaScript sur les dix pages existantes, qui aurait cassé le « HTML statique sans script ».
- Traits retenus : lunettes `prescription02`, peau brune, haut clair à encolure ronde (choix d'Olivier). **Chevelure dessinée à la main** à sa demande (châtain clair, bouclée, mélange de `curly` et `curvy`, raie sur le côté) : la première version (`fro`, orange) ne lui plaisait pas, et aucune coiffure avataaars n'était à la fois longue, bouclée et avec une raie. Les teintes ont été ajustées après un premier essai où peau, cheveux et lunettes se confondaient. Paramètres dans `avatars/README.md`.
- Les pages existantes sont régénérées à l'identique (aucun diff).

**Conséquences** (si la proposition est validée) —
- Le firmware n'a plus « un avatar » mais **un catalogue de personnages** : ce qui est choisi par joueur n'est plus seulement une image mais un modèle de personnage. Cela renforce la piste d'une génération côté hub (voir `DEBTS.md`, « Avatar par joueur sans source ni protocole »). Le coût PSRAM d'environ 1,76 Mo pour dix images concerne **un** joueur : le coût total dépend du nombre de joueurs et de la mise en cache.
- Limites : pas de collier ni de motif rayé ; la chevelure dessinée à la main sort du catalogue avataaars (licence de la partie générée inchangée, la surcouche est de Claude) et son style, plus rond, est un peu différent de celui du personnage masculin. Le personnage ressemble à l'esprit des photos, pas aux détails.
- Le dépôt est public et le personnage s'inspire du visage d'une proche d'Olivier. Aucun prénom n'est écrit dans le dépôt ; à confirmer : que la personne représentée est d'accord.
- Le zoom du médaillon rogne les côtés de la chevelure, plus large que le visage.

## #22 — docs(mockups): add the speed question screens

**Contexte** — Olivier veut modéliser les écrans des questions de rapidité (SPEED) sur le design system des maquettes QCM (suite de #19). Découpe choisie à la porte 1 (2026-11-09) : ouverture, appui local et « À toi ! » dans cette session ; le reste du parcours dans une suivante.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Ouverture** (`question_open`, aussi `buzz_unlocked` : même écran) : en-tête « Question N » et chrono comme en QCM ; le titre est la question, en grand ; en pied, un bouton rouge dessiné et « Appuie sur le bouton rouge », car le bouton physique n'a pas de LED et l'écran est le seul indicateur « tu peux buzzer ». Variantes : titre de 239 caractères (taille réduite) et chrono à 4 s (rouge, même seuil de 5 s que le QCM).
- **Appui local** : en-tête « Buzz envoyé » avec le chrono, le titre disparaît, le bouton rouge s'enfonce et « En attente de confirmation » (texte proposé). Pas de « À toi ! » ici : le hub a pu accepter un autre buzzer d'abord (CDC §8.2).
- **« À toi ! »** (`buzz_accepted`) : bandeau or à la place de l'en-tête (état allumé du clignotement, pas de page pour l'état éteint), la question reste affichée, « Réponds à voix haute ». Pas de chrono : la réponse se dit à l'oral et le maître du jeu tranche.
- **Capsules** (précision d'Olivier, 2026-11-09, valable MCQ et SPEED) : sur l'écran où l'on voit l'intitulé de la question, trois capsules au-dessus du titre : thème, points à gagner (en or), temps imparti. MCQ : `qcm-01-title`, après la pastille « Question N » ; SPEED : `speed-01*`. La capsule du temps reste fixe, seul le chrono de l'en-tête décroît. Non appliquées à « À toi ! » (`speed-03`), où la question n'est qu'un rappel.
- **Pages** : `speed-01-open`, `speed-01b-open-long`, `speed-01c-open-urgent`, `speed-02-pressed`, `speed-03-accepted`, section « Questions de rapidité » dans `index.html`, styles ajoutés à `mockup.css`.

**Conséquences** (si la proposition est validée) —
- Le CDC §8.2 ne change pas dans cette session. Le thème, les points et le temps imparti ne figurent dans aucun message du CDC §8.1 ; non vérifié contre les specs du hub : voir `DEBTS.md`. Écarts à arbitrer au report : le titre persistant sous « À toi ! » et le bouton rouge dessiné ne sont pas dans le CDC ; « En attente de confirmation » et « Réponds à voix haute » sont des libellés proposés.
- Restent à maquetter, avec ce qu'Olivier a déjà dit : `buzz_locked` et `buzz_invalidated` nettement distincts (le second avec une réaction du personnage), `question_result` SPEED avec la réponse attendue et la réaction. Ce dernier contredit la décision #13 (« Validé » / « Raté » seuls) : à trancher au report dans le CDC.
- Le titre de la maquette longue fait 239 caractères (pas 250) et tient sur quatre lignes à 3,5 u de corps ; le maximum exact de 250 n'a pas été rendu, et il n'y a pas de défilement prévu.

## #23 — docs(mockups): add the speed question passive screens

**Contexte** — Suite de #22. Olivier a choisi deux sessions pour finir le parcours SPEED : les écrans passifs (celle-ci), puis le résultat (à venir).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **« Un autre a buzzé »** (`buzz_locked`, `speed-04-locked`) : bandeau violet sobre « Julien a buzzé », nom en or, la question atténuée dessous ; sans chrono ni bouton rouge ; le nom seul, sans avatar (l'avatar par joueur n'a ni source ni protocole, voir `DEBTS.md`). Le bandeau n'est pas or, pour se distinguer de « À toi ! ».
- **« Éliminé pour la question »** (`buzz_invalidated`, `speed-05-invalidated`) : « Raté… » du CDC §8.2 avec la précision « Éliminé pour cette question » (proposée), et le personnage déçu en plein écran, fond rose. Distinction forte demandée par Olivier le 2026-11-09, avec une réaction.
- **`timer_end` SPEED** : pas de page, « Trop tard » est identique au QCM (`qcm-05`) ; précisé dans l'index.

**Conséquences** (si la proposition est validée) —
- Le CDC §8.2 ne change pas : il décrit « Zones masquées » avec le texte « Raté » pour `buzz_invalidated`, sans personnage ni précision.
- `buzz_invalidated` utilise une réaction fixe (« Déçu », R6), alors que la décision #20 tire la réaction au hasard à la révélation. À trancher : réaction fixe ou tirage parmi les quatre mauvaises réponses.
- Un nom de joueur très long n'a pas été rendu : le bandeau le tronquerait (comportement du bandeau du haut), non vérifié sur cette page.

## #24 — docs(mockups): add the speed question result screens

**Contexte** — Fin du parcours SPEED (suite de #22 et #23). La décision #13 prévoit pour un SPEED « Validé » ou « Raté » seuls, sans la bonne réponse.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Validé** (`speed-06-result-right`) : bandeau or « Validé » avec une coche, capsule or « +10 pts » (le gain), « Bonne réponse » et la réponse attendue en grand. **Raté** (`speed-07-result-wrong`) : bandeau rose « Raté », « Bonne réponse » et la réponse attendue ; **pas de points perdus**. Variante `speed-07b` : réponse de 40 caractères (maximum choisi par Olivier, comme les propositions du QCM), taille réduite sur deux lignes.
- Le verdict est précédé de la réaction du personnage (R1 à R5 si validé, R6 à R9 si raté), déjà maquettée ; seul le joueur qui a buzzé reçoit un verdict.
- Écarté : la réponse seule sans le libellé « Bonne réponse » (Olivier a validé le libellé).

**Conséquences** (si la proposition est validée) —
- **Contredit la décision #13** (verdict seul) pour le SPEED : à reporter dans le CDC §8.2 et dans le code (`LcdTextFor` : « Validé » / « Raté » aujourd'hui), session `docs(rendering)` à part. #13 n'est pas modifiée ici (le fichier est en ajout seul).
- Le gain et la réponse attendue du SPEED sont des données que le CDC §8.1 ne cite pas pour `question_result` : non vérifié contre le hub (US-011 CA-25, US-012 CA-31).
- Le bandeau du haut garde les points d'avant la question (comme `qcm-07`) : sa mise à jour au gain n'est pas spécifiée.
- Le tronquage des réponses de plus de 40 caractères n'est pas traité.

## #25 — docs(rendering): report the QCM mockups in the render table

**Contexte** — Olivier veut reporter les maquettes validées dans le CDC §8.2, en trois sessions (QCM, SPEED, réactions). Avant d'écrire, les specs du hub (US-009, US-011, US-012) ont été relues pour savoir quelles données existent.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Trois sessions** : QCM (celle-ci), SPEED, puis réactions du personnage.
- **Habillage commun** ajouté au CDC §8.2 : bandeau du haut, en-tête avec chrono, capsules du titre. Le nom du joueur, ses points et son classement sont inscrits « à définir » ; la charge de la batterie est du code interne au firmware. Le thème et les points à gagner des capsules sont « à définir » côté hub ; le temps imparti vient de `time_limit`.
- **Arbitrages de #19 reportés tels que validés** : appui local sous l'en-tête (plus en plein écran), chrono dans l'en-tête et rouge à 5 s ou moins, « Question N » persistant, propositions sans préfixe « A : ».
- **Lignes QCM modifiées** : `question_title` (MCQ), `question_choices`, `timer_tick`, `timer_end`, `answer_received`, `question_result` MCQ et l'appui local MCQ.

**Correction de #24** — #24 affirmait que seul le joueur qui a buzzé reçoit un verdict. C'est faux : US-012 CA-31 envoie `question_result` à chaque buzzer, avec `correct: false` pour un joueur invalidé ou qui n'a pas buzzé. Le libellé « Raté » pour un non-buzzeur est à trancher à la session SPEED (choix d'Olivier). #24 n'est pas modifiée (le fichier est en ajout seul).

**Conséquences** (si la proposition est validée) —
- Le code ne change pas : `LcdTextFor`, `GfxScreen` et le rendu noir et blanc restent tels quels (voir `DEBTS.md`) ; le CDC décrit désormais une cible que le code n'atteint pas.
- Le décompte local du chrono entre deux `timer_tick` est une déduction de Claude (le hub n'en envoie qu'un toutes les 5 s) : à confirmer à l'implémentation.
- Le vocabulaire « Mettre en évidence » parle toujours d'une zone qui clignote, alors que les maquettes montrent une mise en évidence statique (dette « Zone en évidence sans clignotement ») : non touché ici.
- Les lignes SPEED du tableau (`question_open`, `buzz_*`, `question_result` SPEED, appui local SPEED) et la ligne d'init gardent leur ancien libellé jusqu'aux sessions suivantes.

## #26 — docs(rendering): report the speed question mockups in the render table

**Contexte** — Suite de #25. Deuxième des trois sessions de report : les écrans SPEED. Le hub envoie `question_result` à tous les buzzers, avec `correct: false` pour un joueur invalidé, un joueur qui n'a pas buzzé ou un joueur dont un autre a gagné (US-012 CA-31).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Le firmware retient « ce buzzer a buzzé pendant cette question »** (option C) : posé à l'appui local sur le bouton rouge, remis à faux à `question_open`. Avec `correct: false` : s'il a buzzé, bandeau rose « Raté » et réaction « mauvaise réponse » ; sinon, bandeau sobre « Question terminée » et réaction « Endormi ». Écartés : « Raté » pour tous (faux pour qui n'a pas buzzé) ; un libellé neutre pour tous (la réaction déçue y serait étrange).
- **Un écran de plus** : `speed-08-result-no-buzz` (« Question terminée »), ajouté à cette session pour que le CDC et les maquettes restent cohérents.
- **Lignes SPEED du CDC §8.2 réécrites** : `question_open`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked` (même écran que l'ouverture, chrono repris à `remaining_seconds`), `question_result` (validé, raté, sans avoir buzzé) et l'appui local.
- **La décision #13** (« Validé » / « Raté » seuls) est dépassée pour le SPEED : réponse attendue et gain affichés (choix d'Olivier, #24).
- La réaction de `buzz_invalidated` est mentionnée sans trancher « fixe » ou « tirée au hasard » : renvoi à la session des réactions.

**Conséquences** (si la proposition est validée) —
- **Un état mémorisé de plus dans le rendu** : le CDC distinguait MCQ et SPEED par le contenu du message, sans état ; l'exception est écrite dans la note de §8.2. Limites : un buzzer qui a appuyé trop tard voit « Raté » ; une reconnexion en cours de question efface l'état (écran « Question terminée »).
- Le code ne change pas : voir `DEBTS.md`.
- Les libellés « Appuie sur le bouton rouge », « En attente de confirmation », « Réponds à voix haute » et « Éliminé pour cette question », proposés dans #22 et #23, sont repris dans le CDC.

## #27 — docs(rendering): report the character reactions in the render table

**Contexte** — Suite de #26. Dernière des trois sessions de report : les réactions du personnage (#20, #21). Deux points laissés ouverts : la réaction de `buzz_invalidated` (« fixe ou tirée au hasard », #26) et l'avatar par joueur, sans source ni protocole (`DEBTS.md`).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **`buzz_invalidated` : R9 « Sonné » (yeux en croix), fixe**, puis l'écran « Raté… / Éliminé pour cette question » qui reste. **R9 est réservée à cet écran** (option « réserver ») : le tirage « mauvaise réponse » se fait parmi R6, R7 et R8, pour qu'un joueur éliminé ne revoie pas les yeux en croix au résultat qui suit. Cela corrige #20 (quatre réactions de mauvaise réponse tirées au hasard) et la proposition « Déçu (R6) » de la maquette `speed-05`.
- **Durée : 2000 ms**, dans le CDC, en colonne d'un sous-tableau « Réactions du personnage », la même pour les dix réactions (#20 disait « environ 1,5 s »). Valeur indicative : la colonne permet d'en changer une seule.
- **Avatar** : la table décrit des expressions appliquées au « personnage du joueur » ; son origine n'est pas définie et reste en dette.
- **Port `Clock` et source aléatoire : non cités** dans le CDC (YAGNI) ; ils naîtront sous le premier rouge du `feat(rendering)`.
- **Lignes du §8.2** : `question_result` QCM scindé en trois cas (bonne réponse, mauvaise réponse, sans réponse), chacun précédé de sa réaction ; `buzz_invalidated` réécrit ; la note « Reporté » mise à jour.
- **Maquettes alignées** : 20 pages `reaction-*` (durée de 2 s ; trois réactions au tirage de mauvaise réponse ; R9 fixe), `speed-05` et l'index, dans le même commit.
- Écarté : laisser R9 dans le tirage (simple, mais la même tête deux fois de suite sur un joueur éliminé).

**Conséquences** (si la proposition est validée) —
- Le code ne change pas : voir `DEBTS.md`.
- **Déduction de Claude à confirmer** : la situation d'une réaction QCM se lit dans `correct` et `player_answer`. Le désérialiseur du firmware et le faux hub portent ces champs pour un QCM ; le contrat du vrai hub n'a pas été relu pour ce cas.
- **Non tranché** : un message du hub reçu pendant les 2000 ms (interrompt-il la réaction ou attend-il ?) : dette ajoutée.
- Fin du report des maquettes dans le CDC §8.2 (#25, #26, #27) ; restent sans maquette l'init, le buzz refusé, l'élimination par reconnexion et la connexion perdue.

## #28 — docs(mockups): add the start-up and waiting screens

**Contexte** — Après #27, il restait des écrans du CDC §8.2 sans maquette : l'init (logo et bandeau clignotant, §9), les deux attentes (`auth_success`, `game_resumed`) et les trois écrans de coupure (connexion perdue, mode Éliminé, login refusé). Olivier a validé un découpage en trois sessions : ces trois écrans de démarrage, puis les coupures, puis le report dans le CDC.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Trois pages** : `start-01-init` (D1), `start-02-connected` (D2), `start-03-resumed` (D3), même habillage et même police que les autres maquettes ; index mis à jour (section « Démarrage et attente », en tête).
- **Le bandeau du haut est présent dès l'init**, notamment pour la charge de la batterie (choix d'Olivier) ; au démarrage le nom, les points et le classement sont vides et la liaison au hub est barrée en rouge.
- **D1** : le bouton rouge dessiné au-dessus du logo « Buzz’O’Live », bandeau « Connexion… » en pied d'écran, montré dans son état or (l'autre état est la teinte du bandeau du haut).
- **D2 et D3** : un anneau or avec une coche (« Connecté ») ou un triangle de lecture (« Partie en cours »), le titre en grand, « En attente d’une question » en dessous.
- Lecture de la dette : le « buzz refusé » n'est défini nulle part dans le CDC ; il est lu comme « login refusé (`401`) », avec la dette voisine « Login refusé : arrêt silencieux ».

**Conséquences** (si la proposition est validée) —
- **Libellés proposés par Claude, absents du CDC** : « Connexion… » et « En attente d’une question » ; le CDC ne dit que « Logo », « Connecté » et « Partie en cours ».
- Le logo est un dessin provisoire (le bouton rouge et le nom) : aucune charte de logo n'existe.
- Le nom « Buzz’O’Live » apparaît deux fois à l'init (bandeau du haut et logo), le bandeau étant identique sur tous les écrans.
- Le code ne change pas ; le CDC §8.2 ne décrit pas encore ces écrans (report à la troisième session) : voir `DEBTS.md`.

## #29 — docs(mockups): add the connection failure screens

**Contexte** — Après #28, restaient sans maquette les trois coupures du CDC §8.2 : connexion perdue (reconnexion, §5), mode Éliminé (§4.4) et login refusé (`401`, dette « Login refusé : arrêt silencieux »). La maquette 2d du QCM ne montrait la coupure que par l'icône de liaison barrée.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Reconnexion : un bandeau rouge sous la barre du haut, à la place de l'en-tête** (option B), plutôt qu'un écran plein qui remplace la question : la question reste lisible, atténuée et inactive. Texte « Connexion perdue » et « Tentative N/3 » avec trois points. N est la tentative **en cours** (la perte initiale n'en compte pas ; l'échec de la 3ᵉ mène à l'écran hors jeu). Pages `fail-01-lost` (QCM, 2/3) et `fail-01b-lost-speed` (SPEED, 3/3).
- **Perte définitive : `fail-02-out`**, « Hors jeu », avec la seule sortie (redémarrer le buzzer). Le mot « éliminé » est évité : il désigne déjà l'élimination pour la question (`buzz_invalidated`, R9).
- **Login refusé : `fail-03-refused`**, « Connexion refusée » et « Préviens le maître du jeu » ; bandeau du haut sans nom ni points, comme à l'init.
- Index : section « Coupures » ; même police et même habillage que les autres maquettes.

**Conséquences** (si la proposition est validée) —
- **Libellés proposés par Claude, absents du CDC** : tous (« Connexion perdue », « Tentative N/3 », « Hors jeu », « Redémarre le buzzer pour revenir », « Connexion refusée », « Préviens le maître du jeu »).
- **Déduit par Claude, non spécifié au CDC §5** : pendant la coupure les zones et le bouton rouge sont inactifs, et le chrono disparaît (plus de resynchronisation par `timer_tick`).
- **Le compteur « N/3 » n'existe pas côté rendu** : `ReconnectionPolicy` le porte, aucun message ni port ne l'expose au rendu.
- Le code ne change pas ; le CDC §8.2 ne décrit pas encore ces écrans (report à la session suivante) : voir `DEBTS.md`.

## #30 — docs(rendering): report the start-up and connection failure mockups in the render table

**Contexte** — Après #28 et #29, les maquettes de démarrage, d'attente et de coupure existaient sans report dans le CDC §8.2 (dernière session du découpage en trois, #28). Les coupures ne naissent d'aucun message du §8.1 : elles viennent de la couche réseau (§5, §9).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Trois lignes existantes mises à jour** : init (logo, bandeau « Connexion… », bandeau du haut dès la mise sous tension), `auth_success` (« Connecté » + « En attente d’une question »), `game_resumed` (« Partie en cours » + même précision).
- **Trois lignes ajoutées**, déclenchées par un événement réseau et notées `(réseau : …)` : connexion perdue (tentative N/3, N = tentative en cours, de 1 à 3), mode Éliminé après le 3ᵉ échec (« Hors jeu »), login refusé (`401`).
- Les deux maquettes de connexion perdue (F1 QCM, F1b SPEED) tiennent dans **une seule ligne** : l'effet est le même, seule la question atténuée change.
- Une note sous le tableau nomme les déclencheurs, le sens de N, et ce qui est déduit ou non spécifié.

**Conséquences** —
- **Déduit des maquettes, non spécifié au §5** : zones, bouton rouge et chrono inactifs pendant la reconnexion.
- **Non spécifié** : l'écran après une reconnexion réussie (`auth_success` ramène l'attente « Connecté » selon la table ; le retour à la question en cours n'est pas décrit).
- **Aucun port n'expose le compteur N/3 au rendu** : dette inchangée, voir `DEBTS.md`.
- Le code ne change pas.

## #31 — docs(mockups): add the interim ranking screen

**Contexte** — Olivier a constaté qu'aucun écran de classement n'était maquetté ni mentionné dans le CDC. Lecture du réel : le hub diffuse `intermediate_ranking` à tous les buzzers (US-014 CA-10, rang, nom, score cumulé, temps total) sans interrompre la question en cours (CA-13) ; ce message est absent du CDC §8.1 et §8.2. L'ancienne liste des états (`Liste des états.csv`) portait trois états de classement (`DisplayWinningRankingState`, `DisplayStandardRankingState`, `RevealWinnerState`), jamais repris. Aucun message du hub ne porte un classement définitif vers les buzzers (US-013 est une route REST).

**Décision** (cible et découpage validés par Olivier à la porte 1, 2026-11-09) —
- **Trois sessions** : cette maquette du classement provisoire, puis les écrans du classement définitif, puis le report dans le CDC (§8.1 et §8.2).
- **Trois pages** : `rank-01-interim` (K1, six joueurs, la ligne du joueur en blanc, cercles or, argent et bronze pour les trois premiers), `rank-01b-interim-leader` (K1b, « Tu es en tête ! », bandeau et ligne or, à la place du clignotement des LED du premier de l'ancienne liste), `rank-01c-interim-long` (K1c, plus de joueurs que de lignes : cinq premiers, « … », ligne du joueur avec son vrai rang) ; section « Classements » dans l'index.

**Conséquences** (si la proposition est validée) —
- **Confirmé par Olivier (2026-11-09)** : « provisoire » = « intermédiaire » ; dix joueurs au plus (six lignes tiennent à l'écran, K1c couvre de 7 à 10) ; la reconnaissance de sa propre ligne lui convient ; la durée d'affichage est décidée par le maître du jeu dans son animation (le firmware ne minute rien).
- **Proposé par Claude, non tranché** : l'écran remplace l'écran courant (zones masquées).
- **Libellés proposés par Claude, absents du CDC** : « Classement provisoire », « Tu es en tête ! », « N pts », temps total en secondes.
- **Le firmware reconnaît sa ligne** (principe validé) : par `participant_name` comparé au `username` d'`auth_success` ; la spec du hub ne dit pas qu'ils sont identiques, à garantir côté hub.
- **Non tranché** : ce que devient une question armée pendant que le classement est à l'écran (le hub ne l'interrompt pas, CA-13) ; même famille que la dette « Buzzer armé sans zone tactile à l'écran ».
- Le code ne change pas ; le CDC ne décrit pas encore ce message ni ces écrans : voir `DEBTS.md`.

## #32 — docs(mockups): add the final ranking screens

**Contexte** — Après #31 (classement provisoire), restait le classement de fin de partie. Aucun message du hub ne le porte vers les buzzers : la partie passe en `COMPLETED` sans diffusion, le classement final n'existe qu'en REST (US-013).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Un podium** : les trois premiers, le premier au centre et plus haut, avec **la place du candidat en dessous** ; le classement complet n'est pas affiché, le maître du jeu le donne à voix haute.
- **Deux pages** : `rank-02-final` (K2, le candidat n'est pas sur le podium : « Tu es 5e sur 8 » et son score sur une ligne blanche) et `rank-02b-final-podium` (K2b, il est sur le podium : sa marche est cernée de blanc et son nom passe en pastille blanche) ; section « Classements » de l'index complétée.
- Pas de révélation du gagnant de l'ancienne liste des états (`RevealWinnerState`) : hors périmètre.

**Conséquences** (si la proposition est validée) —
- **Proposé par Claude, non tranché** : la ligne du bas reste la même quand le candidat est sur le podium (le firmware dessine toujours la même chose) ; la couronne sur le premier ; les libellés « Classement final » et « Tu es 5e sur 8 ».
- **Aucun message du hub ne déclenche cet écran** : hypothèse d'un message du même corps que `intermediate_ranking` envoyé à la fin de la partie, à décider côté hub.
- **Non spécifié** : une partie à moins de trois joueurs ; l'effet « gagnant » pour le premier (non demandé).
- La durée est celle du maître du jeu, comme pour le classement provisoire ; la reconnaissance de la ligne suit la décision #31.
- Le code ne change pas ; le CDC ne décrit pas encore ces écrans (report à la session suivante) : voir `DEBTS.md`.

## #33 — docs(mockups): add the waiting and game presentation screens

**Contexte** — Après #32, Olivier a demandé deux écrans absents du CDC §8.2 : « en attente du maître du jeu » et une présentation de la partie (« Quiz #08 », son thème, le nombre de questions et de joueurs). Il a aussi demandé un écran de configuration initiale avec un QR code destiné à l'application mobile ; il a d'abord dit « on verra plus tard », puis a validé un aperçu sans consigne.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Deux pages** : `start-04-waiting-master` (D4) et `start-05-game-intro` (D5), même habillage que D1 à D3 ; index mis à jour (section « Démarrage et attente »). Trois règles nouvelles dans `mockup.css` (`.wait-title.md`, `.intro-title`, `.cap.mid`).
- **D4** : anneau or avec une horloge, « En attente du maître du jeu » sur deux lignes, « La partie va bientôt commencer » en dessous.
- **D5** : « Quiz #08 » en grand, le thème en capsule or, puis le nombre de questions et le nombre de joueurs en capsules ; valeurs d'exemple (Cinéma, 12, 6).
- **L'écran de configuration (QR) est une session séparée** : le canal d'appairage (BLE, point d'accès temporaire, autre) et l'application mobile ne sont pas décidés. Règle déjà tranchée : **aucune consigne à l'écran**, seul le maître du jeu paramètre le buzzer avec son téléphone ; l'aperçu validé montre un engrenage or, « Configuration » et le QR.

**Conséquences** (si la proposition est validée) —
- **Libellés proposés par Claude, absents du CDC** : « En attente du maître du jeu », « La partie va bientôt commencer », « Quiz #08 » ; le bandeau du haut affiche « 0 pt » sans classement avant la première question (le rang n'existe pas encore).
- **Aucun message du hub ne déclenche D4 ni D5** : à définir côté hub (numéro et thème de la partie, nombre de questions et de joueurs). **Non spécifié** : si D4 remplace « Connecté » (D2) ou lui succède, ce que « #08 » numérote (partie globale ou de la soirée), et si le nombre de joueurs se met à jour pendant l'attente.
- Le code ne change pas ; le CDC ne décrit pas encore ces écrans : voir `DEBTS.md`.

## #34 — docs(mockups): add the photo and sound screens

**Contexte** — Après #33, Olivier a indiqué que le déroulé d'une partie permet d'afficher une photo avant une question, ou de faire écouter un son. Aucun de ces deux écrans n'était maquetté ni décrit au CDC §8.2 ; `play_sound_url` et `play_system_sound` y laissent l'écran inchangé.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Deux pages** : `pre-01-photo` (P1) et `pre-02-sound` (P2), même habillage que le reste ; index mis à jour (section « Avant la question »). Quatre règles nouvelles dans `mockup.css` (`.photo`, `.photo .meta`, `.photo .cap`, `.sound-art`), aucune couleur nouvelle.
- **P1** : photo en grande carte arrondie sous le bandeau du haut (marges des cartes de réponse, cadre blanc), capsules « Question N » et thème en surimpression en bas à gauche, sur fond opaque. Pas de points ni de temps : la question n'est pas ouverte. L'image d'exemple est dessinée.
- **P2** : haut-parleur or dans un anneau, barres d'égaliseur symétriques, « Écoute bien ! » (libellé d'Olivier), capsules au-dessus comme à l'écran du titre.
- **Seule la lecture du son est maquettée** : le chargement du fichier et son échec vont en dette (choix d'Olivier, recommandation de Claude).

**Conséquences** —
- **Aucun message du hub ne déclenche P1 ni P2** : à définir côté hub. Pour le son, `play_sound_url` laisse l'écran inchangé (§8.2) : il faudra un message ou un champ qui dise « affiche l'écran Écoute avant la question ».
- **Non spécifié** : ce qui met fin à l'écran (le message suivant, la fin du son, ou les deux) ; si la photo reste visible pendant la question ; la source de l'image (URL à télécharger, comme le son, ou fichier embarqué) et son format.
- Le code ne change pas ; le CDC ne décrit pas ces écrans : voir `DEBTS.md`.

## #35 — docs(mockups): add the game-ordered screen overview

**Contexte** — Après #34, les 59 maquettes existent mais `index.html` les groupe par famille (démarrage, coupures, QCM, rapidité…), pas dans l'ordre où un joueur les voit. Olivier a demandé une plaquette complète des écrans, dans l'ordre d'une partie.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Une page séparée** `docs/mockups/plaquette.html`, imprimable (A4 paysage, export PDF par le navigateur), `index.html` inchangé (option B ; réordonner `index.html` lui-même avait été proposé et écarté).
- **Ordre** : démarrage, attente et présentation, avant la question, question à choix multiple, question de rapidité, réactions, classements, puis les coupures « à tout moment ».
- **Variantes en miniature** à droite de l'écran principal (recommandation de Claude acceptée) ; les réactions en planche compacte (masculin et féminin côte à côte).
- **Écrans manquants en cartes « À maquetter »** : la configuration initiale (QR code) en tête, la fin de partie après le classement final.

**Conséquences** —
- **Choix d'ordre de Claude** : F3 (login refusé) est une variante de D1 ; « bonne réponse » est l'écran principal du résultat, « fausse » et « sans réponse » ses variantes ; le classement provisoire (K1) est rangé avec le classement final, alors qu'il tombe entre deux questions.
- **Non tranché** : la répartition des réponses par proposition (« nombre de personnes par réponse », CSV d'origine) n'a ni maquette ni carte ; la question a été posée à Olivier sans réponse.
- La plaquette est une seconde liste à tenir à jour à côté de `index.html` : voir `DEBTS.md`.

## #36 — docs(mockups): add the configuration screen

**Contexte** — La décision #33 renvoyait l'écran de configuration à une session séparée et citait un aperçu validé (engrenage or, « Configuration », QR). Aucun fichier n'avait été commité, et Olivier n'en avait pas non plus en local : la plaquette (#35) l'affichait donc comme « À maquetter ». Olivier a demandé de le refaire.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Une page** `start-06-config` (D6) ; index mis à jour (section « Démarrage et attente »). **Code D6 plutôt que D0**, pour ne pas renuméroter D1 à D5, déjà cités dans le CDC et les décisions ; la plaquette la place en tête du démarrage.
- **Mise en page** : engrenage plein or dans l'anneau (même gabarit que D2 à D4), « Configuration » à la taille des titres d'attente, QR code dans une carte blanche à droite ; **aucune consigne** (règle de #33 : seul le maître du jeu paramètre le buzzer avec son téléphone). Quatre règles nouvelles dans `mockup.css` (`.center.config`, `.config .side`, `.qr`, `.qr svg`), aucune couleur nouvelle.
- **Bandeau du haut** comme à l'écran de démarrage (D1) : sans joueur, hub injoignable (pas encore configuré), batterie.

**Conséquences** —
- **Le QR est une valeur d'exemple** (`buzzolive://setup?b=7F3A91`, 25 modules, généré avec `segno`) ; son contenu réel dépend du canal d'appairage.
- **Non décidé** : le canal d'appairage (BLE, point d'accès temporaire, autre), le déclencheur de l'écran (premier démarrage, appui long, absence de configuration), l'application mobile, et la sortie de l'écran une fois configuré. Aucun message du §8.1 ne le concerne : l'écran est local, avant toute connexion au hub.
- Le code ne change pas ; le CDC ne décrit pas cet écran : voir `DEBTS.md`.

## #37 — docs(mockups): add the end of game screen

**Contexte** — La plaquette (#35) gardait une dernière carte « À maquetter » : ce que voit le joueur après le classement final. Olivier avait choisi, avant la session, que le personnage de son avatar dise au revoir (version B) avec une réaction à trancher selon le rang.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **Une réaction unique, toujours heureuse** : `ravi`, quel que soit le rang du joueur ; jamais de réaction négative (écartées : une réaction selon le rang, une réaction négative pour les derniers). Libellé « Merci d'avoir joué ! », sans sous-texte (« À bientôt ! » n'est pas retenu).
- **Deux pages** : `rank-03-end` (K3, avatar masculin) et `rank-03-end-f` (K3b, avatar féminin, demandée par Olivier dans la même session) ; index et plaquette mis à jour (K3b en miniature à droite de K3), la carte « À maquetter » retirée.
- **K3 vient à la suite de K2** : le maître du jeu décide quand on passe de l'un à l'autre, le firmware ne minute rien (comme pour les classements).
- **Habillage des réactions** : `.react.good`, médaille et `.say` ; aucune règle ni couleur nouvelle dans `mockup.css`.

**Conséquences** —
- **Aucun message du hub ne déclenche K3** : la partie passe en `COMPLETED` sans diffusion (#32) ; à définir côté hub, avec le classement final.
- **Libellé proposé par Claude, validé par Olivier** : « Merci d'avoir joué ! » ; effet écran « Zones masquées » proposé par Claude, non tranché.
- **Non spécifié** : ce que devient l'écran ensuite (retour à l'attente, extinction, nouvelle partie) et la durée d'affichage.
- Le code ne change pas ; le CDC ne décrit pas cet écran (report à la session des classements) : voir `DEBTS.md`.

## #38 — docs(decisions): render the screens through a passive view

**Contexte** — Les maquettes (#19 à #37) fixent un rendu cible (bandeau, capsules, quadrants, personnages) que le code ne reflète pas encore. Avant d'y porter ce design system, Olivier a demandé s'il fallait un équivalent de MVVM ou de MVP sur le firmware. Le découpage existe déjà en partie : `DisplayState` (`lib/rendering/`) calcule ce qu'il faut afficher à partir d'un message, `LcdRenderer` l'applique, et l'interface `Screen` (`Show`, `ShowZones`, `HighlightZone`, `HighlightChosenZone`, `ShowBanner`) est la couture vers `GfxScreen` (adaptateur de `src/`) et vers le décorateur `TappableZonesScreen`. Trois contraintes pèsent sur la suite : le moteur de rendu n'est pas tranché (LovyanGFX aujourd'hui, LVGL candidat, écran peut-être remplacé, #19) ; le build `esp32` a refusé `<optional>` (#15), `platformio.ini` ne fixe aucun `-std` pour cet environnement ; la Flash est à 80,2 %.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **MVP en passive view, pas de MVVM.** Le flux est événementiel (un message du hub, un rendu) : un modèle poussé suffit, sans mécanisme de liaison. Seule exception à envisager, quand le bandeau du haut sera posé : la batterie et l'état du lien avec le hub, sources continues, par un petit mécanisme d'observation limité à ces deux valeurs.
- **Modèle d'écran sémantique, dans `lib/`.** Il décrit *quoi* montrer (tons, réactions, textes, zones), jamais des pixels ni des couleurs.
- **Presenter dans `lib/`** : message et état → modèle d'écran, en suivant la table du CDC §8.2. Il se teste en natif par comparaison de valeurs.
- **La couture vers l'écran existe déjà : `Screen`.** Elle est impérative (une méthode par effet) ; son évolution vers « afficher un modèle d'écran » est à décider à la session qui la touche, avec son nom. Aucune nouvelle interface n'est créée avant qu'un rouge la demande.
- **Tokens, composants et moteur de rendu côté `src/`** (couleurs, espacements, tailles, bandeau, capsules, quadrants, avatars), pour que changer de moteur reste un changement d'adaptateur.

**Conséquences** —
- **Ordre des sessions annoncé** : `chore(rendering)` de vérification de `std::variant` sur l'env `esp32` ; `refactor(rendering)` qui place les écrans existants derrière la couture, comportement inchangé, les 76 tests natifs restant verts ; puis `feat(rendering)` du bandeau du haut sur tous les écrans, première brique du design system.
- **YAGNI sur les composants** : bandeau et un seul écran d'abord, on généralise au deuxième écran qui en a besoin.
- **`std::variant` non vérifié** : probablement absent (`<variant>` est du C++17, comme `<optional>`). Repli prévu : un enum et une structure. Voir `DEBTS.md`.
- Le code ne change pas.

## #39 — chore(rendering): check that the esp32 toolchain supports std::variant

**Contexte** — La décision #38 prévoit un modèle d'écran qui est naturellement une somme de types (`std::variant`). Le build `esp32` avait refusé `<optional>` (#15) et `platformio.ini` ne fixait aucun `-std` pour cet environnement. Les tests natifs compilent en C++17 et ne pouvaient pas révéler le problème.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09) —
- **L'env `esp32` compile en `-std=gnu++17`** : `build_unflags = -std=gnu++11` et `-std=gnu++17` dans `build_flags` de `[env:esp32]`. Le changement vaut pour toute la cible (code du projet et libs), pas pour les seuls fichiers qui utilisent `<variant>`.
- **`std::variant` est utilisable sur le firmware.** Le repli enum + structure prévu par #38 n'est plus nécessaire.

**Preuves** (smoke tests lancés par Olivier, 2026-11-09) —
- Sans le flag, une sonde `#include <variant>` avec `std::variant<int, char>` échoue : « `std::variant` is only available from C++17 onwards ».
- Avec le flag, la sonde compile et le build `esp32` est en `SUCCESS`, sans `error:` ni `warning:` relevé.
- Flash : 80,3 % (1 051 905 octets) contre 80,2 % (1 051 433 octets) avant le changement, soit +472 octets.
- La sonde n'est pas commitée : test né rouge, preuve de contrat et non cycle TDD.

**Conséquences** —
- **Le refus de `<optional>` (#15) avait vraisemblablement la même cause** (standard C++ trop bas, pas un manque de la toolchain ; `<optional>` n'a pas été resondé) : sa justification est à considérer comme obsolète. La décision #15 n'est pas réécrite (le fichier est en ajout seul) ; le code concerné est en dette dans `DEBTS.md`.
- **Non prouvé** : le comportement à l'exécution sur la carte (smoke test matériel non lancé) ; le changement n'affecte que la compilation, les 76 tests natifs ne sont pas concernés.
- **Ordre des sessions inchangé** : `refactor(rendering)` qui place les écrans existants derrière la couture, puis `feat(rendering)` du bandeau du haut.

## #40 — refactor(rendering): describe each screen before drawing it

**Contexte** — La décision #38 laissait à cette session la forme de la couture `Screen` : rester impérative (cinq méthodes, une par effet) ou devenir « afficher un modèle d'écran ». Le dispatch message → effet vivait dans `LcdRenderer`, celui de l'appui local dans `ScreenLocalFeedback`.

**Décision** (choix d'Olivier à la porte 1, 2026-11-09, option A) —
- **`Screen` n'a plus qu'une méthode : `Display(const ScreenModel &)`.** `ScreenModel` (`lib/rendering/ScreenModel.h`) est un `std::variant` de valeurs comparables : `TextScreen`, `ZonesScreen`, `HighlightedZoneScreen` (bandeau et évidence de la bonne réponse), `ChosenZoneScreen` (zone touchée), `BannerScreen` (bandeau, zones et zone choisie conservées) et `ScreenUnchanged` (rien à redessiner).
- **`ScreenPresenter` (`lib/rendering/`)** : message et état armé → `ScreenModel` ; `ScreenForTappedAnswer` et `ScreenForBuzzSent` pour le retour local. Il compose `DisplayState` pour les textes et les zones.
- **`LcdRenderer` et `ScreenLocalFeedback` délèguent au presenter** et n'appellent `Display` que si le modèle n'est pas `ScreenUnchanged`.
- **`TappableZonesScreen` et `GfxScreen` visitent le modèle** (`std::visit` avec `Overloaded`). `GfxScreen` est exhaustif : une variante sans dessin ne compile pas.

**Écarts à la proposition de la porte 1** (choisis par Claude, à relire en PR) —
- Cinq variantes d'écran plus `ScreenUnchanged`, et non quatre : `BannerScreen` reste distinct de `HighlightedZoneScreen` parce que la zone choisie qu'il garde en évidence vit dans l'adaptateur (`lastChosenZone`, dette « Textes des zones retenus par l'adaptateur »).
- « Rien à redessiner » est une variante du modèle plutôt qu'un `std::optional` : `std::variant` est prouvé sur l'env `esp32` (#39), `std::optional` n'a pas été resondé.

**Conséquences** —
- **Comportement voulu inchangé.** Les attentes des tests de `LcdRenderer`, `ScreenLocalFeedback`, `TappableZonesScreen` et `test_connection` sont traduites vers `Display(...)` ; le presenter naît sous 19 tests, dont 6 mutations ciblées toutes tuées.
- **`IsArmed()` est lu à chaque message** (avant : seulement sur `timer_end`). C'est un getter `const` sans effet de bord, lu au même instant (avant le traitement du message par le comportement).
- **Non prouvé** : le build `esp32` (Flash, `std::visit` sans exceptions) et le rendu à l'écran, laissés au smoke test d'Olivier ; `GfxScreen` n'a été compilé qu'à blanc contre des stubs LovyanGFX.
- **Ordre des sessions inchangé** : `feat(rendering)` du bandeau du haut sur tous les écrans vient ensuite.

## #41 — feat(rendering): show the player name in a top bar once connected

**Contexte** — La décision #38 place le bandeau du haut après la couture `Screen` (#40). Ses quatre données n'ont pas toutes une source : points et classement sont « à définir côté hub », la charge de la batterie n'est pas mesurée (non vérifié sur la CrowPanel), l'état du lien exige un redessin hors message. Une seule arrive par message : l'`username` d'`auth_success` (US-009 CA-6 du hub).

**Décision** (choix d'Olivier à la porte 1, 2026-11-09, option A ; bandeau à côté du modèle) —
- **`TopBar` (`lib/rendering/TopBar.h`)** : valeur comparable (`visible`, `playerName`), construite par `Hidden()` ou `ForPlayer(nom)`. Elle dit *quoi* montrer, jamais comment.
- **`Screen::Display(const TopBar &, const ScreenModel &)`** : le bandeau vit à côté du modèle, pas dans chaque variante, pour valoir sur tous les écrans sans toucher aux six variantes.
- **`ScreenPresenter::TopBarFor(message)`** : `auth_success` donne `ForPlayer(username)` (champ absent ou non textuel : nom vide, bandeau visible), tout autre message `Hidden()`. Sans état. `ScreenLocalFeedback` passe toujours `Hidden()`.
- **`HubMessage::Username()`**, lu par `MessageDeserializer` ; chaîne vide si absent ou non textuel, sans `HasUsername` (l'absence ne change aucun comportement).
- **`GfxScreen`** dessine le bandeau avec un `TextScreen` : nom à gauche, « Buzz’O’Live » au centre, trait dessous, 60 px de haut ; le texte est centré dans le reste de l'écran. Les autres modèles ignorent le bandeau.

**Choix de Claude, à relire en PR** —
- Le nom affiché est l'`username` du buzzer (« quiz_buzzer_01 »), pas un nom de joueur : le hub n'en fournit pas.
- Aucun état retenu : le bandeau disparaît à l'affichage suivant. Le retenir demande de partager l'état entre `LcdRenderer` et `ScreenLocalFeedback` (dette « Deux instances de `DisplayState` ») ; cela attend le deuxième écran qui le porte.
- Un test de bout en bout (`test_connection`) couvre le trajet JSON → désérialiseur → presenter → `Display`, que ni le test du désérialiseur ni celui du renderer ne couvrent seuls (mutation du désérialiseur : le test du renderer reste vert).

**Conséquences** —
- Tous les écrans existants sont inchangés (`Hidden()`) ; les attentes de test sont traduites vers la nouvelle signature.
- **Prouvé au smoke test d'Olivier (2026-11-09, faux hub)** : build `esp32` SUCCESS (Flash 80,4 %) et bandeau affiché sur la dalle, emplacement des textes conforme ; le design system n'est « pas du tout respecté » (déjà en dette). **Non prouvé** : un nom long qui chevauche le titre.
- Ordre suivant : à choisir (bandeau sur un deuxième écran, avec l'état partagé, ou autres données du bandeau).

## #42 — feat(startup): show why the login was refused

**Contexte** — Sur un `401` au login, `setup()` écrivait une ligne sur le port série puis `loop()` ne faisait plus rien : le buzzer paraissait figé sans cause visible. Le CDC §8.2 décrit l'écran (ligne « réseau : `401` au login ») et la maquette F3 le montre ; il n'était pas affiché.

**Décision** (cadrage validé par Olivier à la porte 1, 2026-11-10, première de trois cibles proposées) —
- **`ScreenPresenter::ScreenForLoginRefused()`** : un `TextScreen` de trois lignes (« Connexion refusée », « Le hub n’a pas accepté ce buzzer », « Préviens le maître du jeu »), libellés de la maquette F3 et du CDC, texte tenu par `DisplayState` comme les autres.
- **`LoginOutcomeDisplay` (`lib/startup/`)** : reçoit le `LoginResult` et n'affiche l'écran que pour `InvalidCredentials`, avec `TopBar::Hidden()`. `Success` et `Failed` ne changent rien à l'écran.
- **`main.cpp`** : un appel `loginOutcomeDisplay.Show(login)` avant l'arrêt, par `tappableZonesScreen` pour que les zones tactiles restent masquées. `startupHalted` est inchangé.

**Choix de Claude, à relire en PR** —
- Un objet dédié plutôt qu'un faux `HubMessage` (`auth_failed`) passé à `LcdRenderer` : ce démarrage n'a pas de message du hub, et en fabriquer un ferait entrer un type inexistant dans le protocole.
- Texte plein écran, sans bandeau ni anneau ni cadenas : un seul rendu `TextScreen` existe aujourd'hui ; le reste de la maquette F3 est consigné en dette (« Écran de login refusé en texte seul »).
- Le CDC n'est pas modifié : sa ligne décrit déjà le rendu cible et les libellés.

**Conséquences** —
- Un `401` n'est plus silencieux. Le comportement « pas de réessai, écran jusqu'au redémarrage » est inchangé.
- **Non prouvé** : le rendu des trois lignes sur la dalle, le build `esp32` et l'appel dans `setup()` (compilé à blanc seulement) ; à prouver par le smoke test d'Olivier avec un hub qui répond `401`.
- Olivier veut aussi un écran d'init avec le logo en grand pendant l'attente du Wi-Fi et du login : session à cadrer ensemble (le logo n'est pas encore dans le dépôt).

## #43 — docs(specs): split the firmware specification into user stories

**Contexte** — Le hub et Angular travaillent par user stories numérotées à critères d'acceptance ; le firmware n'a qu'un cahier des charges en sections (`docs/CDC-FIRMWARE-BUZZER.md`). Sans US, l'ordre numérique n'a pas de sens pour ce dépôt, et la matrice CA × couches des handoffs ne peut pas être produite.

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- Le firmware est spécifié en **user stories `US-FW-001` à `US-FW-022`**, une par fichier dans `docs/specs/`, avec un index et une table de correspondance CDC → US dans `docs/specs/README.md` (principes directeurs et matériel y vivent aussi).
- Ordre : numérique, la logique et la connexion (001 à 007) avant le rendu (008 à 016) ; les US vides (017 à 022, dépendant du hub ou d'un choix matériel) ont un titre, un périmètre et un blocage, et sont sautées tant qu'elles n'ont pas de CA.
- Les US sont **complètes même pour ce qui est déjà implémenté** (CA rédigés depuis le réel, constat de couverture) ; une session `docs(specs)` par US, cadrée par interview.
- Le CDC est **supprimé quand son contenu est dans les US**, avec `docs/Quiz Buzzer Game - Liste des états.csv` (son origine), dans une session dédiée ; il reste en lecture seule d'ici là.

**Choix de Claude, à relire en PR** —
- 22 US, dont 4 couches de rendu fines (bandeau, init, coupure, animations) gardées séparées plutôt que fondues dans les US de question : une session chacune.
- Les principes et le matériel (§1, §2) vont dans le `README` de `docs/specs/` plutôt que dans une US.

**Conséquences** —
- Les numéros d'US du hub cités sont tirés du CDC et de `DEBTS.md` ; à confirmer à la rédaction de chaque US.
- À la suppression du CDC, la phrase de l'en-tête de ce journal (« consignées dans `docs/CDC-FIRMWARE-BUZZER.md` ») sera à rediriger vers les US, par une nouvelle entrée.
- Ordre suivant : à choisir ensemble, en commençant par US-FW-001 (ordre numérique).

## #44 — docs(specs): write US-FW-001, detect a press

**Contexte** — La détection d'appui est répartie sur `lib/input/` (détecteur, lecteurs, traducteur), `src/` (GPIO, GT911) et `main.cpp` (deux détecteurs). Le CDC §3 la décrit en une page, cite un anti-rebond que le code n'a pas, et laisse ouverts le glissement d'un doigt, le multi-touch et la frontière avec le filtrage par mode (`BuzzerBehavior`).

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Frontière** : US-FW-001 s'arrête à l'appel de `OnMcqPressed` ou `OnBuzzPressed`. L'appui d'une famille non armée ou en mode Inerte, ignoré par `BuzzerBehavior`, relève de US-FW-002 et US-FW-003 ; l'activation des zones tactiles seulement quand elles sont affichées (décision #18), de US-FW-011.
- **Anti-rebond du bouton rouge** : constat reporté. Ni CA ni code avant branchement du bouton et smoke test ; dette dans `DEBTS.md`.
- **Glissement A→B sans lever le doigt** : le réel est décrit et assumé. Chaque changement de zone est un appui (CA-6).
- **Multi-touch** : le réel est décrit, seul le premier point du GT911 compte (CA-7).
- **Doigt posé à l'apparition des zones** : constat reporté, déjà en dette (décision #18).

**Choix de Claude, à relire en PR** —
- 8 CA, tous « logique » : le CA-8 (deux détecteurs indépendants dans `loop()`) est ajouté pour fixer le câblage réel, alors qu'aucun test ne le couvre.
- Les écarts de preuve (bords inclus, milieu de la projection, source tactile du détecteur) sont regroupés dans une dette plutôt que dans autant de CA.

**Conséquences** —
- Sous le lock-first, le glissement envoie la **première zone effleurée**, pas la zone visée : acceptable tant qu'un appui franc tombe sur la bonne zone ; à rouvrir si le smoke test tactile montre des appuis involontaires.
- Le CDC §3 est migré pour la détection ; les règles « ignoré » restent à rédiger dans US-FW-002, US-FW-003, US-FW-004 et US-FW-011 avant sa suppression.
- Deux dettes ajoutées : anti-rebond du bouton rouge, preuves manquantes de la détection.

## #45 — docs(specs): write US-FW-002, answer a multiple-choice question

> **Remplacée en partie par #101** (2026-11-30) : l'armement hors Inerte n'est plus ignoré pour `question_open` (il désarme puis arme). Reste valable pour `question_choices` et `buzz_unlocked`.

**Contexte** — Le CDC §8.1 n'arme un mode que depuis Inerte (colonne « Mode(s) pertinents » de `question_choices`, `question_open`, `buzz_unlocked`) et le §6 n'a de transition d'armement que depuis Inerte. Le code, lui, écrase le mode sans condition (`OnQuestionChoices` pose `McqArmed` quelle que soit la source). La lecture du code a aussi montré que `BuzzerBehavior::OnEliminated()` n'a aucun appelant hors tests : le mode Éliminé du §4.4 n'est pas tenu en production.

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Armement hors Inerte** : un message d'armement reçu alors que le buzzer est déjà armé est **ignoré** (US-FW-002 CA-2), comme le dit le CDC. Vaut pour les trois messages, donc pour US-FW-003. Le code ne le fait pas encore : écart consigné en dette, correctif à venir.
- **Éliminé** : un CA « Éliminé ignore tout appui » (CA-9) est écrit dans US-FW-002, testé dans `BuzzerBehavior` mais non câblé ; le câblage et le passage en Éliminé restent à US-FW-006. Écart consigné en dette.
- **Appui pendant une coupure** : constat reporté en dette (envoi sans contrôle du retour de `sendTXT`), pas de CA : le hub ne gère pas encore la reprise (US-021) et le CDC est muet.
- **Périmètre** : les règles communes aux deux modes armés (Inerte, `timer_end`, Éliminé, armement hors Inerte) sont dans US-FW-002, formulées pour « tout mode armé » ; US-FW-003 y renvoie et ne garde que le propre au bouton rouge.

**Choix de Claude, à relire en PR** —
- 9 CA, tous « logique » : le feedback local n'est ici qu'un appel (`AcknowledgeAnswer`), son contenu relève de US-FW-011.
- Les écarts de preuve (verrou avant feedback, lettres `B` et `D`, réarmement, `timer_end` en Inerte, assertions manquantes) sont regroupés dans une dette, comme la décision #44, sauf le verrou avant feedback qui garde son propre CA (CA-3) parce que c'est le cœur du lock-first.
- Statut de US-FW-002 passé de « Implémentée » à « Partielle », à cause de CA-2 et CA-9.

**Conséquences** —
- Avec CA-2, l'écran et le mode divergent : `LcdRenderer` rend le message avant le dispatch (décision #5), donc un `question_choices` reçu pendant un SPEED armé afficherait des zones sur lesquelles les appuis seraient ignorés. Le rendu conditionnel au mode n'est pas décidé ; à trancher avec US-011 et US-012.
- Un hub qui n'enverrait pas `timer_end` avant la question suivante laisserait le buzzer bloqué sur l'ancien mode (voir la dette).
- Quatre dettes ajoutées : armement depuis un mode déjà armé, Éliminé jamais propagé, envoi sans contrôle pendant une coupure, preuves manquantes de la réponse MCQ.
- Le CDC §4.1, §4.2 et §6 sont migrés pour la part MCQ, Inerte et Éliminé-appui ; la part SPEED reste à US-FW-003.

## #46 — docs(specs): write US-FW-003, buzz on a speed question

> **Remplacée en partie par #101** (2026-11-30) : « `question_result` ne désarme pas » est remplacé (il désarme). `buzz_locked`, `buzz_accepted` et `buzz_invalidated` gardent leur effet décidé ici.

**Contexte** — Le CDC §8.1 donne à `buzz_locked` « aucun effet sur le mode (un autre a buzzé ; ce buzzer est déjà passif) ». C'est vrai du buzzer qui a appuyé (il est Inerte par le lock-first), faux des autres : le hub envoie `buzz_locked` à tous les autres buzzers (US-012 CA-16), qui sont encore SPEED armés, et n'envoie pas `timer_end` aux buzzers pendant `QUESTION_BUZZED` (CA-11). Le code ignore `buzz_locked` dans `HubMessageDispatcher`.

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **`buzz_locked` désarme un SPEED armé** (US-FW-003 CA-8) : le buzzer passe en Inerte, `buzz_unlocked` le réarme ensuite (CA-2), comme le §6 le décrit (Inerte → SPEED armé). Écart assumé avec le CDC §8.1, qui reste inchangé jusqu'à sa suppression.
- **`buzz_locked` hors SPEED armé est sans effet** (CA-9) : Inerte reste Inerte, un MCQ armé reste armé (message hors contexte, CDC §3).
- **`question_result` ne désarme pas** : pas de filet de sécurité commun aux deux modes (YAGNI). Un `buzz_locked` ou un `timer_end` perdu relève de la reprise de connexion (US-FW-006, US-021).
- **`buzz_accepted` et `buzz_invalidated` restent sans effet sur le mode** (CA-10) : le buzzer concerné est déjà Inerte.

**Choix de Claude, à relire en PR** —
- 10 CA, tous « logique » ; le bouton rouge physique n'a pas de CA (détection dans US-FW-001, matériel non branché), il est en constat reporté avec sa preuve attendue (smoke test d'Olivier).
- Le perdant d'une course (il appuie en même temps qu'un autre) reste Inerte et affiche « Buzz envoyé » jusqu'à son `buzz_locked` : consigné en constat, sans CA, parce que c'est le lock-first voulu.
- Statut de US-FW-003 passé d'« Implémentée (matériel non testé) » à « Partielle », à cause de CA-8.

**Conséquences** —
- Écart de code : `HubMessageDispatcher` n'aiguille pas `buzz_locked` vers `BuzzerBehavior`. Consigné en dette (« Non-buzzeurs restés armés sur `buzz_locked` »), correctif `fix(game)` à grouper avec l'armement hors Inerte (#45).
- Sans ce correctif, un non-buzzeur reste armé après une question SPEED validée et, avec #45, n'est pas armé par la question MCQ suivante.
- L'écran et le mode restent cohérents : `buzz_locked` est rendu avant le dispatch (#5), le désarmement suit.
- Le hub n'émet pas encore ces messages ; le comportement repose sur US-012 du hub, lu le 2026-11-22.
- Deux dettes ajoutées : non-buzzeurs restés armés, preuves manquantes du bouton rouge SPEED.
- Le CDC §4.1, §4.3, §6 et §8.1 sont migrés pour la part SPEED ; il reste à rédiger US-FW-004 (reste du §8.1), US-FW-005, 006 et 007 avant sa suppression.

## #47 — docs(specs): write US-FW-004, dialogue with the hub

**Contexte** — Le dialogue avec le hub est réparti sur `lib/connection/` (événements, aiguillage session), `lib/dispatch/` (répartiteur), `lib/serialization/` (lecture et écriture JSON) et l'adaptateur `src/WebSocketEventListener`. Le CDC §3 dit qu'un message « non reconnu / invalide / hors contexte » est ignoré, et le §8.1 liste les messages. Une sonde de `MessageDeserializer` (compilée hors dépôt, 2026-11-22) a montré que seul le premier cas est tenu : un `type` absent ou non textuel devient la chaîne « null » ou « 42 » (ignoré par hasard), mais un JSON tronqué ou suivi de texte parasite est accepté et arme le buzzer. Le firmware n'a aucun état « authentifié », alors que le hub n'émet rien avant `auth_success` (US-009 CA-22).

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **JSON invalide ignoré en entier** (US-FW-004 CA-7) : tout texte qui n'est pas un objet JSON complet à `type` textuel est ignoré, ni rendu ni aiguillage ni envoi. Le CDC §3 fait foi ; le code ne le tient pas, écart consigné en dette, correctif à venir.
- **Message de jeu avant `auth_success`** : constat reporté, ni CA ni code. À rouvrir avec la reprise de connexion (US-FW-006, US-021) ; il faudrait alors un état « authentifié » remis à zéro à chaque reconnexion.
- **Frontière** : US-FW-004 spécifie le **format** des quatre messages émis (`auth`, `auth_refresh`, `answer`, `buzz`) ; quand `auth` part et avec quel token reste à US-FW-005, `auth_refresh` et `token_expired` à US-FW-007.
- **Messages sans effet** : deux CA, un pour les types connus qui ne changent jamais le mode (CA-5), un pour les types inconnus et les `error` du hub (CA-6). Les `error` du hub ne sont pas remontés (CDC §3, YAGNI).

**Choix de Claude, à relire en PR** —
- 12 CA, dont CA-12 (événements WebSocket non textuels ignorés) qui fixe le comportement d'un adaptateur de `src/` jamais testé en natif ; gardé à la demande d'Olivier plutôt que laissé en simple constat.
- CA-2 (rendu avant aiguillage, décision #5) et CA-8 (champ absent ou mal typé = absent, décision #6) sont repris tels quels depuis le code et les tests, sans nouvelle règle.
- Statut de US-FW-004 passé d'« Implémentée » à « Partielle », à cause de CA-7.

**Conséquences** —
- Écart de code : `MessageDeserializer` accepte un JSON incomplet ou suivi de texte et rend un type « null » ; consigné en dette (« JSON invalide accepté »), correctif `fix(serialization)` à faire avec ses neuf tests.
- Deux autres dettes ajoutées : preuves manquantes du dialogue (types sans effet, type inconnu, `error`, `answer` pour `C` et `D`, adaptateur), message de jeu avant `auth_success`.
- Le CDC §3 (règle « ignoré ») et §8.1 (lecture, aiguillage, messages émis) sont migrés ; il reste à rédiger US-FW-005, 006 et 007 avant sa suppression (§8.1 `token_*`, §5, §9).

## #48 — docs(specs): write US-FW-005, start up and authenticate

> **Remplacée en partie par #210 et #211** (2026-12-15) : au démarrage et à la reconnexion, un `400` arrête le login (statut `Rejected`). Reste valable pour les autres échecs.
>
> **Remplacée en partie par #266** (2026-12-29) : un seul login au démarrage, le premier `auth` part avec le jeton de `setup()`. Reste valable pour toute ouverture suivante (login frais).

**Contexte** — Le démarrage vit dans `src/main.cpp` (`setup()` bloquant), `lib/startup/` (`TokenAcquisition`, `LoginOutcomeDisplay`), `lib/session/` (`TokenSessionMessageSender`) et l'adaptateur `src/HttpTokenFetcher`. Le CDC §9 dit « un token frais à chaque connexion, reconnexions comprises », « un seul essai : le dernier JWT connu sinon », et que le compteur est inactif avant `auth_success`. Le code obtient un premier token dans `setup()`, puis `SendAuth()` en redemande un à l'ouverture du WebSocket : deux logins au démarrage. Sonde de `LoginResponseDeserializer` (hors dépôt, 2026-11-22) : tout corps sans `token` texte donne un échec, un corps tronqué après un token complet est lu quand même. `LoginRequestSerializer` n'échappe pas les identifiants.

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Deux logins au démarrage** : décrits tels quels (US-FW-005 CA-9), conformes au CDC « à chaque connexion » ; pas de CA « un seul login ». La dette existante reste.
- **Échecs hors `401`** : tout échec du login (réseau, `400`, `429`, `5xx`, `200` sans token) est réessayé toutes les 5 s, sans plafond ni recul (CA-4), comme le CDC « tente indéfiniment ». Un `400` n'arrête pas le buzzer ; dette « Seul `401` arrête le login » conservée.
- **Échappement des identifiants** : CA-6, **non implémenté** ; le corps du login doit rester un JSON valide pour un `"` ou un `\`. Dette `fix(provisioning)` d'une ligne et deux tests.
- **`401` pendant une reconnexion** : constat reporté, ni CA ni code ; à rouvrir avec US-FW-006.
- **Mode Inerte** : le buzzer est Inerte dès la mise sous tension et `auth_success` ne change pas le mode (CA-11) ; le CDC §9 (« entrée en Inerte à `auth_success` ») est lu comme ce comportement, sans état d'init.

**Choix de Claude, à relire en PR** —
- 11 CA, tous « logique » ; trois (CA-1, CA-2, CA-8) n'ont comme preuve qu'un constat, car la séquence et l'adaptateur HTTP sont dans `src/`.
- Le CA-6 est une exigence que le CDC ne contient pas : elle vient d'un défaut de code observé (corps invalide, réessai à vie), pas d'une décision de produit.
- La frontière avec US-FW-010 (rendu d'init) et US-FW-015 (écran de refus) est celle de la décision #43 : ici, seul le fait que l'écran de refus est affiché compte.

**Conséquences** —
- Écart de code : identifiants non échappés (CA-6). Trois dettes ajoutées : identifiants non échappés, preuves manquantes du démarrage, `401` à la reconnexion.
- Le CDC §8.2 (logique du refus `401`) et §9 sont migrés ; il reste à rédiger US-FW-006 et US-FW-007 avant sa suppression (§4.4, §5, §6, §8.1 `token_*`).

## #49 — docs(specs): write US-FW-006, reconnect or be eliminated

**Contexte** — Le compteur d'élimination vit dans `lib/reconnection/ReconnectionPolicy.h` et reçoit `OnReconnectFailed` à chaque `WStype_DISCONNECTED` (`ConnectionEventHandler::OnConnectionLost`). Le CDC §5 compte « les tentatives de reconnexion infructueuses », perte initiale exclue, et parle de « reconnexion WiFi ». Lecture de `WebSockets` 2.7.1 : l'événement n'est émis qu'à la fermeture d'une connexion TCP ouverte, jamais sur un connect raté ; `setReconnectInterval` n'est pas appelé (500 ms par défaut), donc trois tentatives durent environ 1,5 s. `BuzzerBehavior::OnEliminated()` n'a aucun appelant en production et le client continue ses tentatives après l'élimination. Le hub ne ré-arme pas un buzzer à la reconnexion (`game_resumed` sans question : US-019 CA-17, CA-18).

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Échec compté** : chaque tentative de reconnexion qui n'aboutit pas à un `auth_success`, perte initiale exclue (CA-5 à CA-7). Le CDC est suivi ; l'écart du code (le compteur compte des fermetures, la première comprise, et ne voit pas un connect raté) est une dette `fix(reconnection)`.
- **Liaison** : le WebSocket vers le hub, Wi-Fi coupé et hub arrêté comptés pareil (CA-7). Le CDC §5 « reconnexion WiFi » est lu ainsi ; le CDC n'est pas modifié dans cette session.
- **Intervalle** : 5 s fixes, sans recul (CA-8), soit environ 15 s de panne avant l'élimination et 12 tentatives par minute au plus, sous la limite du hub (15 par minute).
- **Codes de fermeture** : 4001 à 4006 comptent pareil, aucun recul par code (CA-5).
- **Éliminé** : silence total, réseau compris (CA-9, CA-10) : plus d'appui, d'armement, de rendu ni de message émis, plus de tentative ni de login ; seul un redémarrage physique reprend.
- **`401` en reconnexion** : arrêt comme au démarrage, hors compteur, écran « Connexion refusée » (CA-11), distinct de « Hors jeu ».
- **Mode armé pendant la coupure** : constat reporté, ni CA ni code ; dette conservée.

**Choix de Claude, à relire en PR** —
- 11 CA, tous « logique » : CA-1 à CA-5 sont tenus par des tests existants, CA-6 à CA-11 ne sont pas implémentés. CA-5 reste « testé » alors que son test compte aussi la perte initiale ; le défaut est porté par CA-6, pas par CA-5.
- Les CA-7, CA-8 et CA-10 reposent sur une lecture de la bibliothèque 2.7.1 et du code, pas sur le matériel ; la version 2.7.3 de `platformio.ini` n'a pas de tag dans le dépôt de la bibliothèque et n'a pas été lue.
- L'arrêt sur `401` (CA-11) et le silence de l'Éliminé (CA-9, CA-10) sont deux arrêts terminaux distincts : deux causes, deux écrans (US-FW-015), un seul redémarrage pour en sortir.
- Le statut de l'US dans l'index passe de « Implémentée » à « Partielle » : l'élimination n'était pas câblée.

**Conséquences** —
- Écarts de code : compteur de fermetures (CA-6, CA-7), intervalle (CA-8), propagation de l'élimination et réseau actif (CA-9, CA-10), `401` ignoré (CA-11). Deux dettes ajoutées (compteur de fermetures, preuves manquantes), quatre réécrites (Éliminé non propagé, `401` en reconnexion, reconnexion sans recul, envoi pendant la coupure) et une revue (message de jeu avant `auth_success`).
- Un hub injoignable plus de 15 s élimine les buzzers sans retour avant redémarrage physique : assumé, à rouvrir si le hub redémarre souvent pendant une partie.
- Le CDC §4.4, §5, §6 (passage en Éliminé) et §9 (articulation avec le compteur) sont migrés ; restent à rédiger US-FW-007 (§8.1 `token_*`) et les US de rendu avant la suppression du CDC.


## #50 — docs(specs): write US-FW-007, keep the session open

**Contexte** — Le CDC §8.1 dit que `token_expiring_soon` appelle `auth_refresh` « (renouvellement JWT) » et que `token_expired` est suivi de la fermeture par le hub. Le firmware envoie `auth_refresh` avec le dernier token, celui de la connexion en cours : même `exp`. US-021 du hub (CA-1 : délai ≤ 0 = envoi immédiat, CA-11 : reprogrammation des timers sur le nouvel `exp`) renverrait aussitôt `token_expiring_soon`, en boucle. Le rendu affiche « Connecté » et le bandeau à chaque `auth_success`, y compris celui qui répond à un `auth_refresh`. Le hub n'implémente pas US-021 (`quiz-live-server` à `ef57459`).

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Renouvellement** : un login frais avant chaque `auth_refresh`, qui porte ce token et jamais l'ancien (CA-2).
- **Échec du login** (réseau, `400`, `429`, `5xx`, `200` sans token) : aucun `auth_refresh`, aucune relance ; le token expire, `token_expired`, `4002`, reconnexion (CA-3). Différence voulue avec `auth` (décision #48, repli sur le dernier token).
- **`401` au login de renouvellement** : aucun `auth_refresh`, aucun arrêt ; la session continue jusqu'à `token_expired`, puis la reconnexion reçoit `401` et s'arrête par US-FW-006 CA-11 (CA-4).
- **Rafale de `token_expiring_soon`** : un renouvellement par message, sans filtre ni état (CA-5).
- **`auth_success` de réponse** : sans effet sur l'écran, le bandeau et le mode (CA-6), alors que celui d'une ouverture de connexion s'affiche (US-FW-010).
- **Token frais à chaque connexion** : hors périmètre, US-FW-005 CA-9 ; décision #48 inchangée.

**Choix de Claude, à relire en PR** —
- 7 CA, tous « logique » : CA-1 tenu par des tests, CA-5 et CA-7 implémentés sans test, CA-2, CA-3, CA-4 et CA-6 non implémentés.
- CA-6 n'était pas dans le CDC : il vient de la lecture de `DisplayState` et `ScreenPresenter`. Il impose un état « `auth_refresh` en attente » (ou équivalent) côté firmware ; la forme est laissée au `fix`.
- CA-4 dépend de US-FW-006 CA-11, non implémenté : sans lui, la reconnexion qui suit `token_expired` renvoie `auth` avec un token expiré et reboucle.
- Les CA reposent sur la lecture du hub, qui n'émet aucun message `token_*` : rien n'est vérifié de bout en bout.
- Le statut de l'US dans l'index reste « Partielle ».

**Conséquences** —
- Écarts de code : `SendAuthRefresh` sans login frais (CA-2, CA-3, CA-4), rendu de l'`auth_success` de réponse (CA-6). Une dette ajoutée (« Renouvellement du token : preuves manquantes »), une réécrite (« `auth_refresh` sur `token_expiring_soon` »), deux complétées (« Un `POST /api/v1/token` synchrone », « `401` au login pendant une reconnexion »).
- Une panne de login au moment du renouvellement coupe la connexion au plus 300 s plus tard (reconnexion de quelques secondes, message de jeu d'un mode armé perdu : décision #49).
- Le CDC §8.1 (`token_*`, `auth_refresh`) est migré ; restent à rédiger `play_*` (US-FW-021), §8.2 et les US de rendu avant la suppression du CDC.

## #51 — docs(specs): write US-FW-008, show readable texts

**Contexte** — Le rendu des textes (décisions #7 à #11) est livré et testé, mais deux choses n'étaient décidées nulle part. Les polices Oswald ne couvrent que Latin-1 et `Œ œ ’ … €` : LovyanGFX 1.2.36 dessine tout autre code comme un blanc de 7 px (glyphe espace) et ne dessine pas un code < 0x20, alors que la mesure compte 14 px (`?`, décision #9). Or le hub accepte les émojis dans un titre (US-005 CA-4, 10 à 250 caractères) ; une proposition ou une réponse fait 1 à 40 caractères (CA-9, CA-12). Un titre « Quel drapeau : 🇧🇷 ? » s'afficherait avec un trou invisible. Par ailleurs la règle « un signe de ponctuation ne commence pas une ligne » (`? ! : ; » )`, puis `«`) n'a été consignée dans aucune décision (ajoutée par les `fix(rendering)` des PR #35 et #36).

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Codes sans glyphe** : tout code d'un texte affiché que la police n'a pas est remplacé par un `?` visible, un par code, avant la mise en page ; les codes < 0x20 sont retirés, sauf `\n`. La mesure et le dessin comptent le même `?` (US-FW-008 CA-10).
- **Signes typographiques** : `–` (U+2013), `—` (U+2014), `“` (U+201C) et `”` (U+201D) rejoignent `EXTRA_CODES` et les trois polices (CA-12). Ils précèdent ou accompagnent CA-10.
- **Ponctuation** : la liste `? ! : ; » )` (mot fait seulement de ces signes) et le guillemet ouvrant `«` sont consignés tels quels (CA-4). `%`, `€` et `…` isolés par une espace restent hors liste (constat reporté).
- **Dessin** : seuls le centrage, la marge de 10 px, la plus grande taille qui tient et les trois corps 30, 38 et 48 px sont des CA (CA-11, CA-13). Le blanc sur noir et l'effacement avant chaque texte n'en sont pas : le rendu cible des maquettes les remplace.
- **Vue passive** (décisions #38, #40) : contrainte de conception notée au périmètre, sans CA.
- **Taille commune aux quatre zones** : renvoyée à US-FW-011. La maquette (décision #19) la veut, le code choisit une taille par texte.

**Choix de Claude, à relire en PR** —
- 13 CA : 8 « logique » tenus par des tests (CA-1 à CA-8), 1 « logique » implémenté sans test (CA-9), 1 « logique » non implémenté (CA-10), 2 « adaptateur » implémentés sans test (CA-11, CA-13), 1 « adaptateur » non implémenté (CA-12). Le statut de l'US passe de « Implémentée » à « Partielle ».
- Un accent décomposé s'affichera « e? » : le remplacement ne normalise pas, par YAGNI (le hub envoie vraisemblablement du NFC, non vérifié). Les marques combinantes ne sont donc pas retirées en silence.
- CA-7 (débordement sans rognage) et CA-9 (zone sous bandeau, 160 px) décrivent le code tel qu'il est, sonde à l'appui ; ni l'un ni l'autre n'a été vu sur la dalle.
- Le CA de lisibilité à 50 cm (CA-11) s'appuie sur les smoke tests d'Olivier des 2026-11-03 et 2026-11-04, non rejoués ici.
- Alternatives écartées au cadrage : tout en `?` sans toucher aux polices ; blanc actuel spécifié tel quel ; demander au hub de refuser les émojis ; étendre la ponctuation à `% € …` ; CA sur le contrat du presenter ; CA sur les couleurs.

**Conséquences** —
- Écarts de code : aucun code sans glyphe n'est remplacé (CA-10), quatre signes manquent aux polices (CA-12). Dettes : une réécrite et renommée (« Codes sans glyphe : un blanc invisible à l'écran », ex-« Signes typographiques français encore absents »), une corrigée (« Garantie des 250 caractères : texte réaliste, pas pire cas » : le pire cas mesuré est 16 lignes, 640 px, avec des mots de 14 `¼`, et 13 lignes, 520 px, avec des mots de 18 `W`), deux complétées (« Largeurs de test copiées de la police », « Dépendances flottantes »), trois ajoutées (« Texte : preuves manquantes », « Une taille par texte, pas par jeu de zones », « Ponctuation `%` `€` `…` isolés »).
- Ordre des `fix` : `feat(rendering)` des quatre signes (CA-12, polices et fixture régénérées), puis `fix(rendering)` du remplacement par `?` (CA-10).
- Le CDC §8.2 (« 250 caractères au plus, taille réduite s'il est long », ligne `question_open`) est migré pour sa part « texte » ; restent à rédiger les US de rendu 009 à 016 avant la suppression du CDC.

## #52 — docs(specs): write US-FW-009, show the top bar

**Contexte** — Le bandeau du haut n'existe que sur l'écran « Connecté » : le nom y est l'`username` du compte buzzer (décision #41), sans état. Le CDC §8.2 et la maquette (#19) le veulent sur chaque écran avec nom, points, rang, liaison et batterie. Le hub n'envoie ni nom de participant (assignation au passage `PENDING → OPEN`, US-010 CA-65, sans message), ni rang ; `cumulative_score` arrive dans `question_result` et `game_resumed` (US-019 CA-18) ; la batterie n'est mesurée nulle part.

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Nom** : le bandeau montre le **nom du participant** (US-FW-009 CA-2, non implémentable : aucun message du hub). Tant qu'il n'est pas reçu, **repli sur l'`username` du compte** (CA-1, tenu). Cela remplace la décision #41 (« le nom est l'`username` du buzzer ») pour la cible.
- **Présence** : le bandeau, une fois `auth_success` reçu, reste sur chaque écran jusqu'au redémarrage, feedback local compris (CA-3, CA-7). Il suppose un état partagé entre `LcdRenderer` et `ScreenLocalFeedback`.
- **Liaison** : état « liée » ou « coupée », bandeau redessiné sans message (CA-4, CA-8).
- **Troncature** du nom par « … » dans la colonne de gauche, comme la maquette (CA-5).
- **Reportés** : points, rang, batterie, hauteur et habillage de la maquette, logo animé, variantes de l'init, du `401` et des coupures (US-FW-010, 015).

**Choix de Claude, à relire en PR** —
- 8 CA : 1 « logique » tenu par des tests (CA-1), 5 « logique » non implémentés (CA-2 à CA-5, dont CA-2 bloqué par le hub), 1 « adaptateur » implémenté sans test (CA-6), 2 « adaptateur » non implémentés (CA-7, CA-8). Statut de l'US : « Partielle ».
- La troncature (CA-5) n'a pas été posée en question : la maquette la propose (#19) ; la largeur de la colonne de gauche est un calcul de Claude, pas une mesure.
- La liaison « coupée » est définie sur la perte de la connexion établie : un hub arrêté après la perte ne produit pas d'événement (dette « Compteur d'élimination »), le CA n'est donc pas complet tant que cette dette tient.
- Le calcul « zone de 380 × 190 px sous le bandeau » (constat) n'a pas été sondé.
- Alternatives écartées au cadrage : nom de compte seul, nom absent ; points seuls depuis `cumulative_score`, points et rang avec un message hub à créer ; bandeau limité aux écrans de texte, présence en constat reporté ; liaison et batterie en CA, ou toutes deux reportées ; repli du nom vide ou en tiret.

**Conséquences** —
- Écarts de code : bandeau non retenu (CA-3), non dessiné hors texte (CA-7), liaison absente (CA-4, CA-8), troncature absente (CA-5), nom du participant sans source (CA-2). Dettes : une réécrite (« Bandeau du haut sur le seul écran « Connecté » »), une complétée (« Rendu cible des maquettes partiellement reporté »), trois ajoutées (« Nom du participant absent du protocole », « Bandeau : points, rang et batterie sans source », « Bandeau : preuves manquantes »).
- Les tests qui figent `Hidden()` hors `auth_success` (`MessageWithoutTopBarTest`, attentes de `test_lcd_renderer`, `test_local_feedback`, `test_connection`) contredisent CA-3 : à réécrire avec le `feat`, pas avant.
- Le bandeau de 60 px réduit les zones de US-FW-008 CA-9 (calcul : 380 × 190 px) : à mesurer avec US-FW-011.
- Le CDC §8.2 (habillage commun) est migré pour sa part « bandeau du haut » ; restent à rédiger les US de rendu 010 à 016 avant la suppression du CDC.


## #53 — docs(specs): write US-FW-010, show the start-up and waiting screens

**Contexte** — Le réel n'a ni écran d'init (`setup()` fait `lcd.fillScreen(TFT_BLACK)` puis attend le Wi-Fi et le login : écran noir), ni sous-titre d'attente : « Connecté » et « Partie en cours » sont des textes d'une ligne. Le CDC §8.2 et la maquette D1 (décision #28) veulent un logo, un bandeau « Connexion… » clignotant et le bandeau du haut dès la mise sous tension (batterie seule). US-FW-009 CA-3 et la décision #52 disaient le contraire : aucun bandeau avant le premier `auth_success`. `setup()` est bloquant (dette) : un clignotement exige une horloge et un démarrage non bloquant. Le hub envoie `auth_success` ; il n'envoie pas `game_resumed` (aucune occurrence dans `src/` à `ed6bd31`).

**Décision** (cadrage validé par Olivier, 2026-11-22) —
- **Écran d'init statique** (CA-1, CA-2) : dessiné une fois dans `setup()` avant l'attente du Wi-Fi, il reste jusqu'au premier `auth_success`, sans clignotement ni message d'erreur. Texte de trois lignes : « Buzz’ », « O’Live », « Connexion… ».
- **Bandeau dès la mise sous tension** (CA-1) : titre « Buzz’O’Live », nom vide, liaison « coupée », sans batterie. Cela **revoit** le « Présence » de #52 (bandeau à partir d'`auth_success`) : US-FW-009 CA-1, CA-3 et CA-4 sont corrigés dans la même PR.
- **Deux lignes** (CA-4) : « Connecté » ou « Partie en cours », puis « En attente d’une question », même taille. Anneau et icône en constat reporté.
- **`game_resumed`** (CA-5, CA-6) : texte fixe, champs du message ignorés ; l'enchaînement `auth_success` puis `game_resumed` donne deux rendus, décrits tels quels.
- **Reportés** : clignotement et habillage de D1 à D3, batterie, bandeau du `401`, mode armé pendant la coupure, `auth_success` de réponse à `auth_refresh`.

**Choix de Claude, à relire en PR** —
- 7 CA : 1 tenu (CA-3), 3 implémentés sans test de bout en bout ou de dessin (CA-5 à CA-7), 3 non implémentés (CA-1, CA-2, CA-4) ; 8 constats reportés. Statut de l'US : « Partielle ».
- « Connexion… » est écrit **sous** le logo, trois lignes de même taille, et non en pied d'écran comme la maquette : c'est la seule forme que permet le modèle `TextScreen` (taille unique, texte centré). Le logo en texte et les libellés viennent de #28, pas du CDC.
- US-FW-009 est corrigée sans changer la numérotation de ses CA ; `README` et dettes suivent. Les CA de liaison de US-FW-009 (CA-4, CA-8) restent non implémentés : la liaison « coupée » de l'init n'est qu'un texte de spécification tant que le port n'existe pas.
- Alternatives écartées au cadrage : init clignotant (démarrage non bloquant d'abord), constat reporté sans CA d'init ; pas de bandeau à l'init (US-FW-009 CA-3 inchangé) ; une ligne comme aujourd'hui, ou sous-titre avec anneau et icône ; numéro de question dans « Partie en cours », « Connecté » retenu quand `game_resumed` suit.
- Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun écran d'init (CA-1, CA-2), sous-titre absent (CA-4), `game_resumed` sans bandeau (CA-5, par US-FW-009 CA-3). Dettes : quatre complétées (« `setup()` bloquant pendant l'init », « Bandeau du haut sur le seul écran « Connecté » », « Écran de login refusé en texte seul », « Table de rendu §8.2 incomplète »), une complétée pour les messages jamais émis par le hub (`game_resumed`), une pour le rendu cible, deux ajoutées (« Écrans d'init et d'attente : preuves manquantes », « Écrans d'init et d'attente : habillage de la maquette reporté »).
- Les tests qui figent « Connecté » et « Partie en cours » seuls (`DisplayStateTest`, `ScreenPresenterTest`, `LcdRendererTest`, `ConnectionEventHandlerRenderingTest`) et `Hidden()` pour `game_resumed` (`MessageWithoutTopBarTest`) sont à réécrire avec les `feat`, pas avant.
- Le bandeau du refus `401` est tenu pour celui de l'init (nom vide, liaison « coupée ») : à confirmer par US-FW-015.
- Le CDC §8.2 (lignes init, `auth_success`, `game_resumed`) et §9 (rendu d'init) sont migrés ; restent à rédiger les US de rendu 011 à 016 avant la suppression du CDC.

## #54 — docs(specs): write US-FW-011, show a multiple-choice question on screen

> **Modifiée en partie par #246** (2026-12-21) : le chrono part de `remaining_seconds` s'il est présent, sinon de `time_limit` ; le recalage à chaque `timer_tick` est gardé mais dormant (le hub ne l'émet pas) ; il passe en rose, pas en rouge, à 5 s ou moins.

**Contexte** — Le réel affiche les quatre propositions plein écran, sans en-tête ni chrono ; un `timer_tick` y remplace tout par « N s » en plein écran, ce qui efface les zones et désactive le tactile alors que le buzzer reste armé ; un appui local affiche les zones plein écran sans en-tête (#16) et `answer_received` un bandeau de 1/4 de la hauteur avec des zones rétrécies, sans chrono (#17). Le CDC §8.2 et les maquettes `qcm-02` à `qcm-05` veulent un en-tête « Question N » avec chrono sous le bandeau du haut, un `timer_tick` à effet « inchangé » et des zones conservées. Le hub n'émet aucun de ces messages (aucune occurrence dans `src/` à `ed6bd31`) et `question_choices` ne porte pas `question_index` (US-011 CA-10). Le chrono « resynchronisé à chaque tick, décompte local à confirmer » (CDC §8.2) laissait le décompte à US-FW-016.

**Décision** (cadrage validé par Olivier, 2026-11-22, deux salves de questions) —
- **Chrono à chaque seconde** (CA-7, CA-8, CA-15) : « timer_tick ne sert qu'à resynchroniser les comptes à rebours, mais le but c'est qu'on affiche le compte à rebours à chaque seconde » (réponse libre d'Olivier). Le décompte local passe de US-FW-016 à US-FW-011 : départ à `time_limit` à la réception de `question_choices`, recalage à chaque `timer_tick`, arrêt à 0 s. Un tick ne remplace jamais l'écran.
- **`question_index` dans `question_choices`** (CA-3) : demandé au hub, plutôt que retenu par le firmware ; aucun code d'US-011 n'existe, le coût est une ligne de contrat. Champ absent : l'en-tête porte « Question » sans numéro.
- **Zones sous le bandeau et l'en-tête, 60 px chacun** (CA-4) : bande de 800 × 360 px, zones de 400 × 180 px (utiles 380 × 160 px), tactile aligné sur le même découpage. Corrige US-FW-008 CA-9 et le constat de US-FW-009.
- **Hors Inerte, écran inchangé** (CA-6) : `question_choices` n'est rendu que si le buzzer est Inerte (« zones affichées = zones actives »), cohérent avec #45.
- **Même mise en page après réponse** (CA-12) : l'appui local et `answer_received` gardent bandeau, en-tête, zones et chrono ; le texte de l'en-tête devient « Réponse enregistrée ». Cela **remplace** #16 (zones plein écran) et #17 (bandeau de 1/4, zones rétrécies) pour ces deux écrans ; `question_result` garde le bandeau de 1/4 jusqu'à US-FW-013.

**Choix de Claude, à relire en PR** —
- 15 CA : 6 tenus (CA-1, 2, 5, 9, 10, 13), 2 implémentés en partie (CA-11, CA-14), 7 non implémentés (CA-3, 4, 6, 7, 8, 12, 15) ; treize constats reportés. Statut de l'US : « Partielle ».
- Les CA tenus décrivent le réel (« A : x », « Trop tard » plein écran, zone choisie en blanc plein, statique) ; la pastille de lettre, la taille commune, les capsules, l'anneau et les teintes sont des constats reportés (décoration, comme à #53).
- Départ du chrono à `time_limit` à la réception, sans compenser la latence : le buzzer n'a pas d'horloge murale, `started_at` est inutilisable. Sans `time_limit` valide, pas de chrono tant qu'un tick ne l'amorce.
- À l'appui local l'en-tête garde « Question N » (maquette `qcm-03`) ; « Trop tard » reste un texte plein écran sans en-tête (maquette `qcm-05`).
- Les hauteurs (en-tête de 60 px, bandeau de réponse absent) et les chiffres de tenue des propositions viennent d'une sonde hors dépôt (`TextLayout`, largeurs réelles d'Oswald 30 px), pas du matériel.
- Alternatives écartées au cadrage : chrono dès le premier tick seulement, chrono reporté à US-FW-016 ; index retenu par le firmware, pas de numéro ; zones plein écran sans bandeau, constat reporté ; rendre `question_choices` hors Inerte, ou faire réarmer le MCQ (revoir #45) ; garder #16 et #17 avec chrono perdu, ou décrire le réel seulement ; en-tête de 72 px (maquette) ou non fixé.
- Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun en-tête, aucun chrono ni horloge (CA-3, CA-7, CA-15), zones plein écran (CA-4), `timer_tick` en plein écran (CA-8), rendu inconditionnel de `question_choices` (CA-6), mise en page après réponse inchangée (CA-12). Dettes : sept complétées (« Table de rendu §8.2 incomplète », « Buzzer armé sans zone tactile à l'écran », « Armement depuis un mode déjà armé », « Non-buzzeurs restés armés sur `buzz_locked` », « Titre de `question_open` remplacé par le premier `timer_tick` », « Bandeau : preuves manquantes », « Une taille par texte, pas par jeu de zones »), trois autres touchées (« Zone en évidence sans clignotement », « Rendu cible des maquettes partiellement reporté », messages jamais émis par le hub), quatre ajoutées (« Chrono : ni horloge ni rafraîchissement hors message », « Contrat hub : `question_index` absent de `question_choices` », « Écran de question : preuves manquantes et tests à réécrire », « Écran de question : habillage de la maquette reporté »).
- Les tests qui figent l'ancien rendu sont à réécrire avec les `feat`, pas avant : `TimerTickTest`, `DisplayStateTest.TimerTick*`, deux tests de `TappableZonesScreenTest` (zones touchées à y = 100), les modèles `ChosenZoneScreen` et `BannerScreen` de l'appui local et de `answer_received`.
- Hub : `question_index` à ajouter à `question_choices` (US-011 CA-10 et format du message), dans une session `docs(specs)` du hub ; CA-3 en dépend. Le hub reste à implémenter pour tous les messages de cette US.
- US-FW-016 perd le décompte local et ne garde que les clignotements ; US-FW-012 décide du chrono du SPEED et du `timer_tick` sur son écran ; US-FW-013 reprend le bandeau de 1/4 de `question_result` et ses zones de 380 × 130 px sous le bandeau.
- Un non-buzzeur d'un SPEED reste sur l'écran du titre pendant toute la question MCQ tant que le `fix(game)` de US-FW-002 CA-2 et de `buzz_locked` n'est pas livré.
- US-FW-008 CA-9, US-FW-009 (constat des zones), US-FW-016 (périmètre) et le `README` sont corrigés dans la même PR. Le CDC §3 (zones tactiles actives seulement si affichées), §7 (affichage progressif) et §8.2 (lignes `question_title`, `question_choices`, `timer_tick`, `timer_end`, `answer_received`, appui local MCQ ; en-tête et chrono MCQ) sont migrés ; restent à rédiger les US de rendu 012 à 016 avant la suppression du CDC.

## #55 — docs(specs): write US-FW-012, show a speed question on screen

> **Modifiée en partie par #246** (2026-12-21) : le chrono ne continue plus après l'appui local : il est figé sur « Buzz envoyé » à la valeur affichée au moment de l'appui ; départ à `remaining_seconds` s'il est présent, sinon à `time_limit` ; rose, pas rouge, à 5 s ou moins.

**Contexte** — Le réel affiche une question de rapidité en texte plein écran : le titre seul à `question_open` (rien si le titre est vide, alors que le buzzer s'arme), « N s » à chaque `timer_tick` (qui remplace le titre), « Buzz envoyé », « À toi ! », « X a buzzé », « Raté » et « À nouveau possible de buzzer » chacun en plein écran, sans en-tête, chrono, bouton rouge dessiné, ni titre. Le CDC §8.2 et les maquettes `speed-01` à `speed-05` veulent un en-tête « Question N » avec chrono, un bouton rouge dessiné, la question qui reste affichée sous « À toi ! » et « X a buzzé », une réouverture identique à l'ouverture, et un état « ce buzzer a buzzé » (#26). Les messages `buzz_*` ne portent pas le titre ; `buzz_locked` ne porte que `buzzer_username`. Le hub n'émet aucun de ces messages (aucune occurrence dans `src/` à `ed6bd31`) mais `question_open` porte déjà `question_index` et `time_limit`. US-FW-011 laissait à cette US la règle du `timer_tick` sur un écran SPEED, et la dette « Armement depuis un mode déjà armé » le rendu de `question_open` et de `buzz_unlocked` hors Inerte.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de deux questions) —
- **Pied de 80 px** (CA-5) : sous le bandeau du haut et l'en-tête de 60 px, la bande de 800 × 360 px se partage en une zone du titre de 800 × 280 px (utiles 780 × 260 px) et un pied de 80 px (bouton rouge dessiné et « Appuie sur le bouton rouge »). Mesuré hors dépôt (largeurs réelles d'Oswald 30, 38 et 48 px) : 40 caractères en 48 px sur 1 ligne, 121 caractères en 48 px sur 4 lignes, les 239 caractères de la maquette longue en 38 px sur 5 lignes (250 px sur 260). Écartés : 120 px (le titre de 239 caractères passe en 30 px) et 160 px (zone de 800 × 200 px, plus de place au bouton qu'au titre).
- **Hors Inerte, écran inchangé** (CA-13) : `question_open` et `buzz_unlocked` ne sont rendus que si le buzzer est Inerte, comme `question_choices` (#54) ; le message est ignoré en entier. Écartés : rendre toujours (écran SPEED sur un buzzer MCQ armé) ; reporter en dette.

**Choix de Claude, à relire en PR** —
- **Le rendu retient le titre, le numéro et « ce buzzer a buzzé »** (CA-7) : la maquette et le CDC gardent la question sous « À toi ! » et « X a buzzé » et `buzz_unlocked` redessine l'ouverture, or ces messages ne portent pas le titre. C'est un deuxième et un troisième état à côté du chrono (#54) et du nom du bandeau (#52), alors que #26 parlait d'« un seul état mémorisé » : état partagé par `LcdRenderer` et `ScreenLocalFeedback`, effacé à l'`auth_success` d'une connexion (limite de #26) et pas à celui de la réponse à `auth_refresh` (US-FW-007 CA-6). Écarté : écrans sans la question (bandeau seul), réouverture sans titre.
- **L'état « a buzzé » est posé ici, lu par US-FW-013** : le CDC le range dans la ligne de l'appui local ; la fiche de US-FW-013 le mettait dans son périmètre, elle est corrigée.
- **Un `timer_tick` ne remplace jamais l'écran** (CA-4), comme #54 ; le chrono continue après l'appui local (CDC, maquette `speed-02`) alors que le hub suspend le sien en `QUESTION_BUZZED` : seul `buzz_unlocked` recale. Il n'est pas affiché sur « À toi ! », « X a buzzé » ni l'élimination.
- **`question_open` sans titre s'affiche quand même** (CA-2) : le buzzer est armé, il doit voir le bouton ; cela contredit deux tests actuels.
- **`buzz_locked` affiche `buzzer_username` tel quel** (CA-9), repli de #52 : le joueur lit « quiz_buzzer_03 a buzzé » tant que le hub n'envoie pas le nom du participant ; sans troncature, contre la maquette.
- **`buzz_invalidated` : « Raté… » puis « Éliminé pour cette question »** sur deux lignes (CA-10), la réaction R9 restant à US-FW-014 ; **`buzz_unlocked` redonne l'écran d'ouverture** (CA-11), au lieu du libellé « À nouveau possible de buzzer », absent du CDC.
- Écrans monochromes comme #53 et #54 : disque blanc pour le bouton, bandeau d'état cadré, question non atténuée, bandeau « À toi ! » statique ; capsules, anneau, coche et couleurs sont des constats reportés. Les hauteurs et les chiffres de tenue viennent d'une sonde hors dépôt (`TextLayout`), pas du matériel ; les chiffres donnés à Olivier pendant le cadrage comptaient des octets (124 et 246) au lieu de caractères (121 et 239), sans changer les résultats.
- 16 CA : 2 tenus (CA-12, CA-14), 4 implémentés en partie (CA-1, CA-6, CA-8, CA-9), 10 non implémentés (CA-2, CA-3, CA-4, CA-5, CA-7, CA-10, CA-11, CA-13, CA-15, CA-16) ; douze constats reportés. Statut de l'US : « Partielle ».
- Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun en-tête, aucun chrono, aucun bouton dessiné, aucun état retenu (CA-1 à CA-3, CA-5 à CA-9, CA-11, CA-15, CA-16) ; `timer_tick` en plein écran (CA-4) ; titre vide qui laisse l'écran inchangé (CA-2) ; rendu inconditionnel de `question_open` et `buzz_unlocked` (CA-13). Dettes : deux ajoutées (« Écran de rapidité : preuves manquantes et tests à réécrire », « Écran de rapidité : habillage de la maquette reporté »), neuf touchées (« Table de rendu §8.2 incomplète », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Titre de `question_open` remplacé par le premier `timer_tick` », « Rendu local SPEED sans effet d'écran », « Armement depuis un mode déjà armé », « Non-buzzeurs restés armés sur `buzz_locked` », « Deux instances de `DisplayState` », « Nom du participant absent du protocole », « Chrono : ni horloge ni rafraîchissement hors message »).
- Les tests qui figent l'ancien rendu sont à réécrire avec les `feat`, pas avant : `TimerTickTest`, `DisplayStateTest.TimerTick*`, les cas `buzz_accepted`, `buzz_invalidated` et `buzz_unlocked` de `MessageWithFixedTextTest`, `QuestionOpenWithoutTitle…` et `LeavesTheScreenUnchangedWithoutTitle`, « Buzz envoyé » plein écran (`ScreenLocalFeedbackTest`, `ScreenPresenterLocalFeedbackTest`, `DisplayStateTest.BuzzSent…`).
- Tant que le `fix(game)` de US-FW-003 CA-8 (désarmer sur `buzz_locked`) n'est pas livré, un non-buzzer reste armé, garde « X a buzzé » et ignore `buzz_unlocked` ; de même, un `question_open` reçu pendant un MCQ armé laisse l'écran MCQ alors que le code passe en SPEED, tant que US-FW-002 CA-2 n'est pas livré.
- `LcdRenderer` lira l'état armé pour quatre messages (`timer_end`, `question_choices`, `question_open`, `buzz_unlocked`) ; l'état partagé (chrono, nom du bandeau, titre, numéro, « a buzzé ») se fait en un seul `feat`, avec le solde de « Deux instances de `DisplayState` ».
- Hub : aucun champ à ajouter pour cette US (`question_open` porte `question_index` et `time_limit`, `buzz_unlocked` porte `remaining_seconds`) ; le nom du participant dans `buzz_locked` s'ajoute à la décision attendue pour le bandeau du haut. `scripts/fake-hub.ps1` est à étendre (`question_index`, `time_limit`, `remaining_seconds`).
- US-FW-013 (périmètre : l'état « a buzzé » est lu, pas posé), US-FW-014 (R9 précède l'écran de CA-10) et le `README` sont corrigés ou renvoyés dans la même PR. Le CDC §8.2 (lignes `question_open`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked`, appui local SPEED ; en-tête et chrono SPEED ; « zones masquées » SPEED) est migré ; restent à rédiger US-FW-013 à US-FW-016 avant la suppression du CDC.

## #56 — docs(specs): write US-FW-013, show the result of a question

**Contexte** — Le réel affiche `question_result` en texte : un MCQ met en évidence la zone de la bonne réponse sous un bandeau de 1/4 de la hauteur, avec des zones rétrécies, sur deux lignes « Bonne réponse : B » et « Votre réponse : C » (décision #15) ; un SPEED n'affiche que « Validé » ou « Raté » en plein écran, sans réponse attendue ni gain, pour tout `correct: false`, que ce buzzer ait buzzé ou non. Le CDC §8.2 et les maquettes `qcm-06` à `qcm-08` et `speed-06` à `speed-08` veulent un en-tête sous le bandeau du haut, la réponse fausse du joueur cerclée, la réponse attendue, le gain et trois verdicts (#24, #26). Le hub n'émet pas ce message (aucune occurrence dans `src/` à `ed6bd31`) ; `player_answer` d'un joueur sans réponse n'est précisé ni en `null` ni en absent. La décision #54 laissait à cette US le bandeau de 1/4 de `question_result`.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions) —
- **MCQ : en-tête de 60 px sur une ligne** (CA-2, CA-5) : « Bonne réponse : B · Votre réponse : C » en 30 px (404 px mesurés), zones inchangées à 380 × 160 px, au même endroit que la question, sans saut. Cela **remplace** le bandeau de 1/4 et les zones rétrécies (#15, #17, clause de #54) pour `question_result`. Mesuré hors dépôt (`TextLayout`, largeurs réelles d'Oswald 30, 38 et 48 px) : 40 `W` préfixés « A : » tiennent pile (160 px). Écartés : un en-tête de 100 px sur deux lignes (zones de 380 × 140 px, 40 `W` débordent de 20 px), un bandeau de 120 px (zones de 380 × 130 px, débordement de 30 px).
- **Réponse fausse du joueur : double cadre blanc** (CA-4), à la place du cerclage rouge de la maquette (écran monochrome). Écartée : le texte seul, cerclage reporté avec les couleurs.
- **SPEED : le gain dans le bandeau d'état** (CA-7) : « Validé · +N pts » sur une ligne de 30 px (168 px) ; sans `points_earned` entier d'au moins 1 : « Validé ». Écartée : une ligne sous la réponse attendue.
- **Lettre de A à D : constat reporté** (CA-1) : la règle du CDC (une lettre = MCQ, décision #13) reste, la limite d'une réponse SPEED d'un seul caractère de A à D est consignée en dette. Écartés : un champ `question_type` dans `question_result` (une ligne de contrat côté hub), un type retenu par le firmware.

**Choix de Claude, à relire en PR** —
- **Le rendu retient les propositions** (CA-6) : celles de la dernière `question_choices` rendue, effacées à l'`auth_success` (pas à celui de `auth_refresh`, comme #55) et à chaque `question_open` rendu. Sans propositions, le résultat MCQ s'affiche **sans zones**, en deux lignes plein écran : l'adaptateur redessine aujourd'hui les propositions périmées, ce qui montrerait une bonne réponse fausse. C'est un état de plus à partager entre `LcdRenderer` et `ScreenLocalFeedback`, avec celui de #54 et #55.
- **Texte du résultat MCQ en une ligne avec « · »** (U+00B7, dans les 0x20 à 0xFF de la police) ; `player_answer` repris tel quel même hors A–D ; `correct` non lu en MCQ (US-FW-014 le lira pour la réaction).
- **SPEED sans `player_answer`** : le hub n'en envoie pas ; la mise en page est un bandeau d'état de 60 px, le libellé « Bonne réponse » (800 × 60 px) et la réponse dans le reste (800 × 300 px), mesurée à 220 et 240 px, donc a fortiori à 280 px utiles.
- **`correct: true` fait foi** : l'état « ce buzzer a buzzé » n'est lu que pour `correct: false` (« Raté » ou « Question terminée », limites de #26 reprises).
- **Pas de chrono sur l'écran de résultat** : le décompte de #54 s'arrête.
- 14 CA : 3 tenus (CA-1, CA-3, CA-10), 2 implémentés en partie (CA-2, CA-12), 9 non implémentés (CA-4 à CA-9, CA-11, CA-13, CA-14) ; douze constats reportés. Statut de l'US : « Partielle ». Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : bandeau de 120 px et zones rétrécies, sans bandeau du haut ni en-tête (CA-5, CA-13) ; deux lignes au lieu d'une (CA-2) ; aucun double cadre (CA-4), aucune proposition retenue (CA-6), aucun gain ni réponse attendue (CA-7, CA-11, CA-14), aucun état « a buzzé » donc « Raté » pour tous (CA-8, CA-9).
- Dettes : trois ajoutées (« Écran de résultat : preuves manquantes et tests à réécrire », « Écran de résultat : habillage de la maquette reporté », « Réponse SPEED d'un seul caractère de A à D prise pour un MCQ »), huit complétées ou touchées (« Table de rendu §8.2 incomplète », « jamais émis par le hub », « Dialogue avec le hub : preuves manquantes », « Deux instances de `DisplayState` », « Bandeau : points, rang et batterie sans source », « Rendu cible des maquettes partiellement reporté », « Zone en évidence sans clignotement », « Textes des zones retenus par l'adaptateur »).
- Les tests qui figent l'ancien rendu sont à réécrire avec les `feat`, pas avant (liste dans la dette). CA-8 et CA-9 attendent l'état « a buzzé » de US-FW-012 CA-7.
- Hub : aucun champ à ajouter ; `question_result` à implémenter (US-011 CA-25, US-012 CA-31) ; le format du message d'un joueur sans réponse est à préciser. `scripts/fake-hub.ps1` est à étendre (`points_earned`, SPEED après un appui, réponse de 40 caractères).
- US-FW-011 (CA-12, périmètre) et US-FW-008 (CA-9, géométrie) sont corrigées dans la même PR ; le `README` migre les lignes `question_result` du CDC §8.2. Restent à rédiger US-FW-014 à US-FW-016 avant la suppression du CDC.

## #57 — docs(specs): write US-FW-014, show the reactions of the character

**Contexte** — US-FW-014 était « À cadrer » : les maquettes `reaction-*` (décisions #20, #21, #27) et le CDC §8.2 veulent une réaction plein écran de 2000 ms avant le résultat, avec « le personnage du joueur », mais rien ne dit d'où il vient, ni ce qui arrive à un message reçu pendant la réaction. Le réel n'a ni horloge, ni source aléatoire, ni image, ni état « a buzzé » ; `buzz_invalidated` affiche « Raté » d'emblée. Le hub (`ed6bd31`) n'a aucun avatar : un participant n'est qu'un nom (US-010 CA-9) et les buzzers lui sont assignés par ordre de connexion (CA-65) ; il n'émet ni `question_result` ni `buzz_invalidated`. Le dernier handoff proposait US-FW-015 : la session a donc été un cadrage, limité à ce qui se décide.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de deux questions) —
- **Personnage fixé par buzzer, en firmware** (CA-9) : les deux modèles (vingt images) sont embarqués, une constante de configuration choisit masculin ou féminin ; aucun changement du hub, du protocole ni d'Angular. Le joueur voit le personnage du **buzzer** qu'il tient, pas « le sien » : cela **corrige** le CDC §8.2 (« celui du joueur »). Écartés : un seul personnage pour tous (modèle féminin inutilisé), un modèle fourni par le hub par participant (trois dépôts), un personnage généré par le hub et téléchargé (environ 1,8 Mo en RGB565 par joueur à 300 px).
- **Un message qui produit un écran interrompt la réaction** (CA-6), sans file d'attente : sa minuterie est annulée, l'écran en attente n'est pas posé ; un message sans écran ne l'interrompt pas. Cela **précise** le CDC §8.2 (« cet écran est posé à l'issue de la durée », vrai seulement si rien n'interrompt). Écartés : aller au terme et rendre tout dans l'ordre (file d'attente, l'état armé à lire à la réception, résultat après 4 s dans le cas réel), aller au terme en ne gardant que le dernier message (messages intermédiaires perdus). Cas réel : le dernier joueur invalidé reçoit `question_result` quelques ms après `buzz_invalidated` (US-012 CA-25) ; R9 est remplacée sans être vue (constat reporté).

**Choix de Claude, à relire en PR** —
- **Fond du médaillon blanc uni** (CA-10) : les fonds or, rose et lavande sont reportés avec le rendu cible, comme les couleurs de US-FW-011 à US-FW-013.
- **Pas de réaction sans situation exploitable** (CA-7) : `correct` absent ou non booléen en MCQ, ou résultat inexploitable (US-FW-013 CA-10) : l'écran de résultat s'affiche d'emblée ; on n'invente pas une situation.
- **Situation lue à la réception, écran de résultat calculé à la réception** (CA-2, CA-5) : l'état « a buzzé » et les propositions retenues sont ceux du message, pas ceux de l'échéance. La durée est mesurée depuis la réception du message.
- **Tirage sans mémoire** (décision #20) derrière un **port de source aléatoire** de `lib/`, et **port d'horloge partagé** avec le chrono (US-FW-011 CA-7, CA-15) ; ils naissent sous le premier rouge du `feat` (décision #27).
- **Géométrie** (mesurée hors dépôt, pas sur le matériel) : zone de réaction de 800 × 420 px sous le bandeau du haut, médaillon de 300 px à x 48, libellé en 48 px dans une colonne de 364 px (le plus large, « Pas de réponse », mesure 259 px).
- **Stockage des images en constat reporté** : PNG 24 bits à 300 px, 363 470 o les vingt, contre 3,6 Mo en RGB565 brut ; taille du firmware, partitions et PSRAM non lues.
- 11 CA : 0 tenu, 2 implémentés en partie (CA-1, CA-8), 9 non implémentés ; dix constats reportés. Statut de l'US : « Partielle » (les champs `correct` et `player_answer` sont lus et testés). Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucune horloge, aucune source aléatoire, aucune image, aucun état « a buzzé » (US-FW-012 CA-7) ; `buzz_invalidated` affiche « Raté » d'emblée ; `ScreenModel` n'a aucune variante pour une réaction.
- Dettes : deux ajoutées (« Réactions du personnage : preuves manquantes et tests à réécrire », « Réactions du personnage : stockage et décodage des images »), huit complétées ou touchées (« Avatar par joueur sans source ni protocole », « Réaction interrompue ou attendue », « Table de rendu §8.2 incomplète », « Rendu cible des maquettes partiellement reporté », « Écran de résultat : habillage de la maquette reporté », « Écran de rapidité : habillage de la maquette reporté », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Deux instances de `DisplayState` »).
- Les tests `MessageWithFixedTextTest` de `buzz_invalidated` figent l'ancien rendu : à réécrire avec les `feat`, pas avant.
- Hub : aucun champ à ajouter pour le personnage ; `question_result` et `buzz_invalidated` restent à émettre (US-011 CA-25, US-012 CA-23 et CA-31). `scripts/fake-hub.ps1` est à étendre (MCQ `correct: true`, SPEED après un appui).
- US-FW-012 (constat R9) et US-FW-013 (constat des réactions) sont corrigées dans la même PR ; le `README` migre les lignes `question_result`, `buzz_invalidated` et « Réactions du personnage » du CDC §8.2. Il reste US-FW-015 et US-FW-016 à rédiger avant la suppression du CDC.


## #58 — docs(specs): write US-FW-015, show the connection loss, elimination and refusal screens

**Contexte** — US-FW-015 était « Partielle » sans CA : le seul écran de coupure du code est le refus `401` en texte plein écran (décision #42). Les maquettes `fail-01` à `fail-03` (décision #29) et le CDC §8.2 (décision #30) décrivent trois écrans réseau. Le réel : aucun écran de coupure ni de « Hors jeu » (`ConnectionEventHandler::OnConnectionLost` ne fait qu'appeler le compteur, rien ne lit `IsEliminated()`), aucun port d'état de liaison, un refus affiché avec `TopBar::Hidden()`. Bibliothèque `WebSockets` lue à 2.7.2 (dernier tag ; `^2.7.3` épinglé, la version résolue peut différer) : `connectFailedCb` est vide et `connect()` bloque jusqu'à 5000 ms. Hub à `ed6bd31` : aucun message vers le buzzer à la perte ; le `401` est US-003 CA-8. Le dernier handoff annonçait US-FW-015 : confirmé par le `README` et `git log`.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de trois questions) —
- **Appuis ignorés pendant la coupure, mode conservé** (CA-4, CA-7) : ni `answer`, ni `buzz`, ni verrou, ni feedback local ; un buzzer armé le reste, les appuis reprennent à l'`auth_success`. Tranche le constat de la décision #49. Écartés : désarmer à la perte (un joueur coupé 1 s perd la question en cours, `game_resumed` ne réarme rien), reporter (le feedback local écraserait le bandeau et le message serait perdu).
- **Question atténuée en gris sous le bandeau rouge** (CA-1, CA-2, CA-11), comme la décision #29 : un décorateur de `Screen` retient le dernier écran affiché. Écartés : un bandeau superposé sans atténuation (la question reste en blanc vif alors qu'elle est inactive), un écran plein écran sans question (écarte la décision #29).
- **Anneau et icônes dessinés** (CA-12, CA-13) : anneau de 128 px, symbole marche/arrêt, cadenas. Écartés : du texte seul à tailles distinctes (la perte définitive et le refus se ressemblent), du texte seul à une seule taille (état actuel).

**Choix de Claude, à relire en PR** —
- **Écran retenu à la couture `Screen`** (CA-2), partagé par `LcdRenderer` et `ScreenLocalFeedback`, plutôt que dans `GfxScreen` (état non testable) ou dans `DisplayState` (deux instances, dette).
- **Coupure pendant une réaction** (CA-5) : elle remplace la réaction, et l'écran atténué est celui qui l'attendait (résultat ou élimination), pour ne griser aucune image. Confirme la règle d'interruption de la décision #57.
- **Les appuis reprennent à l'`auth_success`**, pas à l'ouverture de la connexion (CA-4, CA-7) ; **avant le premier `auth_success`, aucun écran de coupure** : l'init reste (CA-6, US-FW-010 CA-2).
- **Bandeau du refus identique au démarrage et en reconnexion** (CA-9, CA-10 : nom vide, liaison coupée, comme l'init) ; **« Hors jeu » garde le dernier nom**, liaison coupée (CA-8). Remplace le « sans bandeau » de la décision #42.
- **Géométrie** (mesurée hors dépôt en caractères, pas sur le matériel) : bandeau rouge de 60 px à y 60 (la place de l'en-tête de US-FW-011), texte en 38 px car la boîte de 48 px mesure 62 px ; pile des écrans à anneau de 362 px sur 420 ; gris `#666666` (40 % de blanc, l'opacité de la maquette).
- **Rouge et gris dérogent au monochrome** de US-FW-011 à US-FW-014, pour ces seuls écrans : le rouge dit « coupure ».
- 13 CA : 0 tenu, 5 implémentés en partie (CA-3, CA-6, CA-7, CA-9, CA-13), 8 non implémentés ; sept constats reportés. Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun port d'état de liaison (le même que US-FW-009 CA-4), aucun écran retenu, aucun écran de coupure ni de « Hors jeu », appuis non ignorés pendant la coupure, `401` de reconnexion ni affiché ni arrêté, refus sans bandeau ni icône.
- N de « Tentative N/3 » et le passage en « Hors jeu » dépendent des `fix(reconnection)` de US-FW-006 (CA-6, CA-7) : un hub arrêté laisserait « Tentative 1/3 » à vie.
- `LoginOutcomeDisplayTest.ShowsTheRefusalScreenWithoutTopBarWhenTheCredentialsAreRefused` et `ScreenPresenterStartupTest.ARefusedLoginPresentsTheReasonAndWhoToWarn` figent l'ancien rendu : à réécrire avec les `feat`, pas avant.
- Dettes : deux ajoutées (« Écrans de coupure : preuves manquantes et tests à réécrire », « Écrans de coupure : habillage de la maquette reporté »), douze complétées ou touchées.
- Hub : rien à ajouter. `scripts/fake-hub.ps1` est à étendre (arrêt du hub en cours de question, réponse `401`).
- US-FW-005, 006, 009, 010 et 014 sont corrigées d'une phrase dans la même PR ; le `README` migre les lignes « Lignes réseau », « Zones masquées » et §4.4. Il reste US-FW-016 à rédiger avant la suppression du CDC.

## #59 — docs(specs): write US-FW-016, animate the screen

> **Précisée par #246** (2026-12-21) : la région du chrono est bornée (environ 130 × 40 px dans l'en-tête, hors de la bande repeinte par le clignotement d'une carte du haut), redessinée au seul changement de seconde affichée (US-FW-016 CA-7, CA-8).

**Contexte** — US-FW-016 était « À cadrer » : le CDC §8.2 demande une zone qui clignote et un « bandeau clignotant » (« alterne entre deux teintes »), sans cadence, sans état éteint ni durée ; la maquette ne montre que l'état allumé (« 1 Hz proposé »). Le réel n'a ni horloge (aucune occurrence de `Clock` ni de `millis` dans `lib/` et `src/`), ni rafraîchissement hors message (`loop()` lit le WebSocket et deux appuis), ni écran retenu, et chaque dessin de `GfxScreen` commence par `fillScreen(TFT_BLACK)`. LovyanGFX 1.3.0 (lue hors dépôt, `Panel_RGB` et `Bus_RGB` seulement) donne à la dalle un tampon d'image unique en PSRAM. La décision #54 a retiré le décompte du chrono de cette US, mais les décisions #54, #55 et #57 attendent toutes la même horloge, « à définir une seule fois ». Le dernier handoff proposait cette session comme un cadrage seul.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions) —
- **Port d'horloge et animateur à la couture `Screen`** (CA-1 à CA-3, CA-7) : un port `Clock` de `lib/`, lu une fois par tour de `loop()` ; le décorateur de `Screen` de la décision #58 (dernier écran retenu) porte aussi la phase et sert d'animateur. Écartés : une horloge lue par chaque consommateur (la phase vivrait dans `GfxScreen`, non testable en natif), `millis()` appelé directement dans `GfxScreen` (la fin de réaction et le chrono n'auraient plus de test à horloge factice).
- **Clignotement à 1 Hz, 500 ms allumé et 500 ms éteint** (CA-4, CA-9), valeur du CDC et de la maquette. Écartés : 2 Hz (quatre redessins par seconde), 700 ms allumé et 300 ms éteint (écart au CDC).
- **Sans fin, jusqu'au message suivant** (CA-4), fidèle au CDC §8.2. Écartés : 5 s puis fixe, ou sans fin pour les bandeaux et 5 s pour les zones.
- **Init statique** (constat reporté) : le bandeau « Connexion… » clignotant et le démarrage non bloquant sortent de cette US (US-FW-010 CA-2, décision #53 inchangés). Écartés : un `Sleeper` qui rafraîchit l'écran pendant les pauses (l'écran se fige pendant l'appel HTTP), un `setup()` en machine d'états dans cette US.

**Choix de Claude, à relire en PR** —
- **Quatre écrans clignotent** (CA-5) : la zone de la bonne réponse d'un résultat MCQ, la zone choisie (appui local et `answer_received`), le bandeau « À toi ! », le bandeau « Validé ». « X a buzzé », « Raté », « Trop tard », le double cadre de la réponse fausse, les réactions et les écrans réseau restent fixes.
- **Monochrome** (CA-9) : allumé, blanc plein et texte noir (la mise en évidence actuelle) ; éteint, cadre blanc et texte blanc, l'aspect d'une zone ordinaire. Le cadre statique du bandeau d'état (US-FW-012 CA-15, US-FW-013 CA-7) devient l'état éteint : le premier affichage d'un bandeau passera du cadre au plein blanc avec le `feat`, les CA statiques restant vrais jusque-là.
- **Phase repartie de zéro à chaque écran affiché, départ allumé** (CA-3, CA-4), calculée sur l'heure et non comptée par tour ; un `timer_tick` ou un redessin du chrono ne la remet pas à zéro (CA-7).
- **Pas de clignotement pendant la coupure, « Hors jeu » ou le refus** (CA-6) : l'écran atténué de US-FW-015 CA-11 est figé à l'état allumé.
- **Redessin d'une région, sans `fillScreen`** (CA-8), à cause du tampon unique ; **aucune attente dans un tour de `loop()`** (CA-10). Durées par différence non signée (CA-1) : le cœur Arduino n'est pas lu.
- **Points de tentative animés et logo qui vibre : constats reportés**, faute de définition (maquettes statiques).
- 10 CA : 0 tenu, 2 implémentés en partie (CA-5, CA-9), 8 non implémentés ; sept constats reportés. Statut de l'US : « Partielle ». Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun `Clock`, aucun animateur ni écran retenu, aucun redessin de région, aucun bandeau d'état ni état éteint ; « À toi ! » et « Validé » sont du texte plein écran.
- Le temps de dessin d'une région et le noir visible sur un tampon unique ne sont pas mesurés ; LovyanGFX n'est pas épinglée (1.3.0 lue, version résolue possiblement différente).
- Dettes : deux ajoutées (« Animation : preuves manquantes et tests à écrire », « Animation : coût d'un redessin et tampon unique non mesurés »), onze complétées.
- Hub : rien à ajouter. `scripts/fake-hub.ps1` n'a rien à changer pour cette US.
- US-FW-009, 010, 011, 012, 013 et 015 sont corrigées d'une phrase dans la même PR ; le `README` migre les lignes « Vocabulaire des effets d'écran » et « Habillage commun » (chrono) du CDC §8.2. US-FW-016 est la dernière US de rendu à cadrer ; la suppression du CDC attend les lignes `play_*` (US-FW-021) et le paramétrage (US-FW-022), dans des US encore « Vides ».

## #60 — docs(specs): write US-FW-017, show the interim ranking

**Contexte** — US-FW-017 était « Vide » (décisions bloquantes) et le dernier handoff proposait une session de code, non cette US : session menée en **cadrage seul**. Le hub diffuse `intermediate_ranking` à tous les buzzers, identique pour tous (US-014 CA-10, CA-12), même pendant une question (CA-2, CA-13) ; le firmware n'en lit aucun champ (aucune occurrence de `ranking` dans `lib/`, `src/`, `test/`, `scripts/`) et le hub ne l'émet pas encore (aucune occurrence dans `src/` à `ed6bd31`). La décision #31 fondait la reconnaissance de la ligne du joueur sur `participant_name` = `username` d'`auth_success` ; le hub la contredit : noms de participants libres et uniques (US-010 CA-9, CA-9a), assignés par ordre de connexion (CA-65), `username` du compte (`quiz_buzzer_01`, US-009 CA-6), aucun message qui dise au buzzer quel participant il est (même blocage que #52). Mesures (hors dépôt, Oswald 30 px) : 7 lignes de 44 px tiennent dans les 340 px utiles de la bande de 800 × 360 px, 10 en demandent 476 ; colonne du nom de 470 px, 21 `W` ou 36 `e`.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de trois questions, les trois recommandations retenues) —
- **Reconnaissance de la ligne reportée** (constat 1) : le classement s'affiche sans ligne en évidence, sans « Tu es en tête ! », sans variante « plus de joueurs que de lignes », sans points ni rang au bandeau, jusqu'à un message du hub qui donne au buzzer son participant (il servirait aussi US-FW-009 CA-2 et US-FW-018). Remplace #31 pour la cible ; #31 et #32 ne sont pas réécrites. Écartés : garder l'égalité du nom et de l'`username` (aucune ligne reconnue, sans que rien le dise), un champ propre à chaque buzzer (contredit US-014 CA-12).
- **Sept premières lignes seulement** (CA-6, constat 2) : sans pagination ni « … ». Écartée : deux pages alternées toutes les 5 s (le classement bouge, une horloge est requise) ; écarté : aucune règle au-delà de 7.
- **Un buzzer armé ignore le classement en entier** (CA-4, constat 3) : « zones affichées = zones actives » reste vrai, comme `question_choices` reçu armé (US-FW-011 CA-6, US-FW-012 CA-13). Écartés : l'afficher en restant armé (MCQ : zones perdues, appuis ignorés jusqu'à `timer_end` ; SPEED : « Buzz envoyé » le remplace), l'afficher en désarmant (contredit le hub et US-FW-002).

**Choix de Claude, à relire en PR** —
- Message **inexploitable** (`ranking` absent, non tableau ou vide ; une ligne qui n'est pas un objet ou dont un champ n'a pas le bon type) : **écran inchangé en entier**, plutôt qu'un classement amputé de lignes (CA-1).
- `participant_order` n'est ni lu ni affiché ; ordre et rangs sont ceux du hub, jamais recalculés (CA-1).
- Temps arrondi au dixième le plus proche (demi vers le haut), virgule décimale, « 83,2 s » ; score « N pts » sans singulier ; classement sans question jouée affiché tel quel, « 0 pts » et « 0,0 s » (CA-3).
- En-tête de 60 px « Classement provisoire », bandeau du haut avec le nom retenu et sans points ni rang (CA-2) ; le classement **remplace** l'écran, **reste** jusqu'au prochain écran produit, sans minuterie (décision #31), **ne clignote pas** (US-FW-016 CA-5) (CA-2, CA-5).
- Un classement pendant une réaction de 2000 ms **la remplace** : l'écran de résultat en attente n'est pas posé (US-FW-014 CA-6) ; `timer_tick` sur un classement : inchangé (US-FW-011 CA-8, US-FW-012 CA-4) (CA-5).
- Dessin monochrome : 7 lignes de 44 px à 5 px d'écart (338 px), tout en 30 px, **temps à 30 px et non 24 px** (aucune police 24 px) ; couleurs reportées (CA-7, constat 4).
- 7 CA : 0 tenu, 1 en partie (CA-4, tenu par défaut, non testé), 6 non implémentés ; sept constats reportés. Statut de l'US : « Partielle ». Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun champ `ranking` lu, aucun modèle d'écran de liste, aucun dessin ; `LcdRenderer` lira l'état armé pour un cinquième message.
- Le hub n'émet ni `intermediate_ranking` ni `trigger_intermediate_ranking` ; `scripts/fake-hub.ps1` n'a aucune touche de classement : à étendre avec le `feat`.
- Hub : un message qui donne au buzzer son `participant_order` ou son nom de participant (une décision côté hub, à rouvrir avec US-FW-009 CA-2).
- Dettes : une ajoutée (« Classement intermédiaire : preuves manquantes et tests à écrire »), six complétées (« Classements maquettés sans report ni message pour le définitif », « Nom du participant absent du protocole », « Bandeau : points, rang et batterie sans source », « Buzzer armé sans zone tactile à l'écran », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Table de rendu §8.2 incomplète »).
- US-FW-009 (constat « Points et classement ») et US-FW-012 (CA-13 : cinq messages) sont corrigées d'une phrase dans la même PR ; le `README` passe US-FW-017 en « Rendu », « Partielle ». Les US-FW-018 à 022 restent « Vides ».

## #61 — docs(specs): write US-FW-018, show the final ranking and the end of the game

**Contexte** — US-FW-018 était « Vide » (décisions bloquantes) et le dernier handoff (`2026-11-22-1823`) proposait une session de code, non cette US : session menée en **cadrage seul**. Le hub n'a aucun message de classement final vers les buzzers : `intermediate_ranking` est refusé en `COMPLETED` (US-014 CA-4), `GET /api/v1/games/:id/results` est une route REST de l'administrateur (US-013 CA-1, CA-11, CA-12), et `play_system_sound` `GAME_END` (US-018 CA-8) ne porte ni classement ni effet d'écran. La dette disait « aucun message à la fin d'une partie » : ce son existe dans le contrat du hub, sans écran. Le hub accepte 1 à 10 participants (US-010 CA-8). La place du joueur dépend de l'identité du participant, que le hub ne donne pas (décision #60, constat 1). Mesures (hors dépôt, Oswald 30 et 48 px) : colonne du podium de 250 px, 230 px utiles, nom à 30 px 10 `W`, 17 `e` ou 32 `i` ; première colonne de 244 px sur 256 (pas de nom sur deux lignes) ; « Merci d’avoir joué ! » 327 px sur 344 à 48 px.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions, les quatre recommandations retenues) —
- **`final_ranking` : nouveau message** au corps de `intermediate_ranking`, diffusé à tous les buzzers ; le firmware réutilise la lecture de US-FW-017 CA-1 et n'affiche que les trois premières lignes (CA-1 à CA-4). Écartés : `intermediate_ranking` avec un champ `final` (rouvre US-014 CA-4, un message sans le champ afficherait « Classement provisoire »), rien côté firmware (US reste « Vide »).
- **Fin de partie : second message du hub**, nom `game_end` **proposé**, sans champ, sur décision du maître du jeu (CA-8) : le passage du podium à « Merci d’avoir joué ! » reste sa décision (#37), le firmware ne minute rien. Écartés : `play_system_sound` `GAME_END` comme déclencheur (arrive à la transition `COMPLETED`, couple l'écran à un son, adapte `MessageWithoutDisplayTest.LeavesTheScreenUnchanged`), une minuterie de 10 s au firmware (contredit #37).
- **Moins de trois joueurs : autant de marches que de lignes** (CA-4) : une ligne, la première seule au centre ; deux lignes, colonne de droite vide. Écartés : une liste à la place du podium (second modèle d'écran), le cas hors périmètre.
- **Buzzer armé : affiché et désarme** (CA-6), contrairement au classement provisoire (US-FW-017 CA-4, ignoré si armé) : la partie est finie. `LcdRenderer` ne lit pas l'état armé pour ces deux types, le dispatcher les aiguille par leur type seul. Écartés : ignoré si armé (un joueur resté armé ne voit jamais le podium), affiché en restant armé (zones perdues ou « Buzz envoyé » qui remplace le podium).

**Choix de Claude, à relire en PR** —
- **Place du joueur reportée** (décision #60 reprise, constat 1) : pas de « Tu es Ne sur N », pas de marche cernée, pas de pastille, pas de points ni de rang au bandeau ; la bande de 100 px du bas (y 380 à 480) est **réservée** et **laissée vide**, pour que la ligne s'y glisse sans refaire le podium. Aucune ligne « N joueurs » à la place.
- **Trois premières lignes lues dans l'ordre reçu** : première au centre, deuxième à gauche, troisième à droite ; le **rang affiché sur la marche est celui du hub**, jamais recalculé ; le temps est lu et **non affiché** (CA-1, CA-3).
- **Message inexploitable** : même règle que US-FW-017 CA-1 (écran inchangé en entier) ; il **désarme quand même**, car le dispatcher ne reçoit que le type (constat 5, comme `question_choices` aux propositions inexploitables).
- **Géométrie de la maquette reprise** (8 px l'unité) : marches de 128, 88 et 60 px, couronne de 32 × 28 px, nom et score à 30 px (aucune police entre 30 et 48 px ; la maquette met le nom à 35 px), nom tronqué par « … » à 230 px, **sans pastille** ; monochrome : marches blanches, rang en noir.
- **En-tête « Classement final »** de 60 px, comme US-FW-017 CA-2 ; le podium **ne clignote pas** (US-FW-016 CA-5) et reste jusqu'au prochain écran, sans minuterie.
- **Fin de partie** : personnage du buzzer en **R1** (« ravi »), sans tirage, une seule réaction quel que soit le rang (#37), géométrie de US-FW-014 CA-11 ; affichée même sans podium préalable. L'image est celle déjà embarquée (US-FW-014).
- **Aucun écran de transition** entre le podium et la fin, aucune suite après la fin (constat 4).
- 10 CA : 0 tenu, 1 en partie (CA-5), 9 non implémentés (2 adaptateur) ; sept constats reportés. Statut de l'US : « Partielle ». Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun champ `ranking` lu pour ce type, aucun modèle de podium ni de fin, aucun dessin, aucun aiguillage de fin dans `HubMessageDispatcher` ; `BuzzerBehavior` gagnera une transition vers Inerte à la fin.
- Hub : une session `docs(specs)` ajoute `final_ranking` et `game_end` (corps, deux déclencheurs Angular, état de la partie à l'émission) ; le firmware ne se smoke-teste qu'avec `scripts/fake-hub.ps1`, à étendre avec le `feat`.
- Hub, déjà noté : un message qui donne au buzzer son participant (US-FW-009 CA-2, US-FW-017, et la place du joueur ici).
- Dettes : une ajoutée (« Classement final et fin de partie : preuves manquantes et tests à écrire »), huit complétées (« Classements maquettés sans report ni message pour le définitif », « Nom du participant absent du protocole », « Bandeau : points, rang et batterie sans source », « Table de rendu §8.2 incomplète », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Non-buzzeurs restés armés sur `buzz_locked` », « Avatar par joueur sans source ni protocole », « Rendu cible des maquettes partiellement reporté »).
- Aucune US voisine à corriger : US-FW-017 renvoyait déjà le classement final et la fin de partie à US-FW-018 ; le `README` passe US-FW-018 en « Rendu », « Partielle », les US-FW-019 à 022 restent « Vides ».

## #62 — docs(specs): write US-FW-019, show the wait for the game master and the game introduction

**Contexte** — US-FW-019 était « Vide » (décisions bloquantes) et le dernier handoff (`2026-11-22-1840`) proposait une session de code, non cette US : session menée en **cadrage seul**. Les maquettes `start-04` (D4, attente du maître du jeu) et `start-05` (D5, présentation : « Quiz #08 », thème, questions, joueurs) viennent de la décision #33, qui laissait ouvert : D4 remplace-t-il « Connecté » ou lui succède-t-il, ce que numérote « #08 », la mise à jour du nombre de joueurs. Le hub n'envoie **rien** au buzzer au démarrage : `game_state_sync` part vers Angular (US-010 CA-61), US-019 CA-16 et CA-20 n'envoient aucun message pour une partie `PENDING` ou `COMPLETED`, et `game_resumed` n'est pas émis. Le hub n'a ni numéro de partie ni thème de partie ; il a le nom du quiz (3 à 40 caractères, US-008 CA-3), son nombre de questions (au moins dix, CA-1) et 1 à 10 participants (US-010 CA-8) ; il assigne les buzzers au `POST /start` (CA-65 à CA-67). Mesures (hors dépôt, `TextLayout` du dépôt, Oswald 48 px, zone 780 × 400 px) : D4 en deux lignes de 472 et 548 px, 128 px de haut ; D5 en trois lignes, 192 px, nom de 40 caractères 716 px (une ligne), 40 « W » sur deux lignes (256 px au pire) : tout tient à 48 px.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions, les quatre recommandations retenues) —
- **D4 remplace « Connecté »** : le texte de chaque `auth_success` (ouverture d'une connexion) devient « En attente du maître du jeu » puis « La partie va bientôt commencer » (CA-1). Aucun message hub à ajouter. Écartés : un message `game_pending` après `auth_success` (contredit US-019 CA-16 et CA-20, « Connecté » reste lisible un temps non mesuré), D4 reporté (« Connecté » resterait le seul écran d'attente).
- **D5 : nom du quiz, questions, joueurs**, par un nouveau message `game_started` (nom **proposé**), émis au `POST /games/:id/start` à chaque buzzer connecté, avec `quiz_name`, `question_count` et `player_count` (CA-2, CA-3). « Quiz #08 » et le thème sont abandonnés (aucune source côté hub). Écartés : le nom du quiz seul (le hub connaît les nombres), la maquette entière (le hub créerait un numéro et un thème de partie : D5 serait restée en constat).
- **`player_count` = buzzers assignés** : le plus petit du nombre de buzzers connectés et du nombre de participants (US-010 CA-65 à CA-67), donc ceux qui peuvent jouer. Écartés : le nombre de participants créés (« 6 joueurs » avec 4 buzzers), aucun nombre de joueurs.
- **`game_started` ne porte pas le nom du participant** : décision hub reportée (constat 4). Écarté : `participant_name` dans `game_started` (perdu à toute reconnexion, `game_resumed` n'en ayant pas ; trois US voisines à corriger).

**Choix de Claude, à relire en PR** —
- **`game_started` rendu dans tous les modes sauf Éliminé et remet le buzzer Inerte** (CA-4) : une nouvelle partie repart d'un état propre, comme `final_ranking` (#61) ; contraire du classement provisoire (#60, ignoré si armé). Un message inexploitable désarme quand même (constat 7).
- **Libellés de D4 repris de la maquette** (« En attente du maître du jeu », « La partie va bientôt commencer », décision #33, proposés par Claude, absents du CDC) ; « La partie va bientôt commencer » est optimiste hors partie (constat 5).
- **Écrans sans clignotement ni minuterie** (CA-5), restent jusqu'au prochain écran (#37, #61) ; retenus comme tout écran (US-FW-015 CA-2).
- **Bandeau sans points ni rang** (CA-7) : le « 0 pt » de la maquette n'a aucune source côté hub.
- **Monochrome, 48 px, trois lignes de même taille** (CA-3, CA-8) : ni anneau, ni capsule, ni couleur (constat 2). « questions » toujours au pluriel (au moins dix), « 1 joueur » au singulier.
- **Aucun nombre à tenir à jour** : D4 n'en montre pas, D5 est figé au démarrage (constat 5).
- **Les mentions de « Connecté »** des US-FW-011, 016, 017 et 018 ne sont pas réécrites : elles se lisent « D4 » (le `README` le dit à la ligne §8.2 init).
- 8 CA : 0 tenu, 4 en partie (CA-1, CA-6, CA-7, CA-8), 4 non implémentés (CA-2 à CA-5) ; 7 logique, 1 adaptateur ; huit constats reportés. Statut de l'US : « Partielle ». Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : `DisplayState::LcdTextFor` rend « Connecté » seul ; aucun champ de `game_started` lu (`HubMessage`, `MessageDeserializer`), aucun modèle ni texte de D5, aucun aiguillage ni transition `BuzzerBehavior` pour ce message, `ScreenPresenter::TopBarFor` ne montre le bandeau que pour `auth_success`. Quatre tests figent l'ancien « Connecté » : `DisplayStateTest.AuthSuccessShouldDisplayConnecteOnScreen`, `ScreenPresenterTest.AuthSuccessPresentsTheTextConnecte`, `LcdRendererTest.AuthSuccessMessageShowsConnecteOnScreen`, `ConnectionEventHandlerRenderingTest.AuthSuccessIsRenderedWithTheUsernameOfTheHubInTheTopBar`.
- Hub : une session `docs(specs)` ajoute `game_started` (corps, diffusion à tous les buzzers connectés, émission **après** l'assignation des buzzers) et tranche le chemin `PUT`/`PATCH` du statut vers `OPEN` (US-010 CA-23, CA-36, CA-42) ; le firmware ne se smoke-teste qu'avec `scripts/fake-hub.ps1`, à étendre avec le `feat`.
- Hub, déjà noté : un message qui donne au buzzer son participant (`game_started` en est le porteur naturel, avec `game_resumed`).
- Dettes : une ajoutée (« Attente du maître du jeu et présentation de la partie : preuves manquantes et tests à écrire »), sept complétées (« Table de rendu §8.2 incomplète », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Bandeau du haut sur le seul écran « Connecté » », « Nom du participant absent du protocole », « Écrans d'init et d'attente : preuves manquantes », « Rendu cible des maquettes partiellement reporté », « Attente du maître du jeu et présentation de la partie maquettées sans message ni report », recentrée sur le reste).
- Trois US voisines corrigées d'une phrase : US-FW-010 (CA-3, CA-4), US-FW-015 (CA-7), US-FW-007 (CA-6) ; le `README` passe US-FW-019 en « Rendu », « Partielle », les US-FW-020 à 022 restent « Vides ».

## #63 — docs(specs): write US-FW-020, show the photo or the sound before a question

**Contexte** — US-FW-020 était « Vide » (décisions bloquantes) et le dernier handoff (`2026-11-22-1855`) proposait une session de code (`fix(game): arm only from the inert mode`), non cette US : session menée en **cadrage seul**. Les maquettes `pre-01-photo` et `pre-02-sound` viennent de la décision #34, qui laissait ouvert : le message déclencheur, ce qui met fin à l'écran, la photo pendant la question, la source et le format de l'image. Le hub n'envoie **rien** au buzzer pour un média : `question_title` ne porte que l'index, le type, le titre et `time_limit` (US-011 CA-5), `play_sound_url` diffuse un jingle (US-017 CA-22, CA-29), `image_path` et `audio_path` ne sont que des colonnes de la question et des champs de `PATCH` (US-005, US-007 CA-14, CA-15) ; il **ne sert aucun fichier** (US-016 non implémentée à `ed6bd31`). Il accepte JPEG, PNG, GIF et WebP jusqu'à 10 Mo (US-016 CA-1, CA-11) ; LovyanGFX 1.3.0 (`dd228d1`) décode BMP, PNG et JPEG baseline.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions, les quatre recommandations retenues) —
- **Déclencheur : un message dédié `question_media`** (nom **proposé**), avec `question_index`, `media` (`image` ou `sound`) et `url` (CA-1). Écartés : des champs ajoutés à `question_title` (même instant que l'écran du titre, US-FW-011 et US-FW-012 à réécrire, une règle d'ordre pour deux médias), aucun déclencheur (deux CA seulement).
- **Photo : JPEG baseline et PNG**, sinon échec de chargement (CA-8, CA-9). Écartés : un hub qui convertit en JPEG baseline de 764 × 400 px (une dépendance et une session hub de plus), un format non fixé.
- **Pendant le chargement : l'écran « Question N » aussitôt**, la photo le remplace une fois décodée, un échec le laisse (CA-3, CA-8). Écartés : l'écran courant gardé jusqu'à la photo (le joueur ne comprend rien pendant l'attente), chargement et échec reportés.
- **Son : l'écran seul** ; la lecture (HTTP, décodage, haut-parleur) est celle de US-FW-021 (constat 8). Écartés : écran et lecture ici (CA non décidables : le haut-parleur reste un point ouvert, CDC §10 n°2), la photo seule.

**Choix de Claude, à relire en PR** —
- **`url` complète**, comme `play_sound_url` (US-017 CA-29), composée par le hub ; une question avec photo **et** son = deux messages, le second remplace le premier (CA-5).
- **Libellés** : photo « Question N » (une ligne), son « Question N » puis « Écoute bien ! » (deux lignes), N = `question_index` + 1 comme `question_title` (CA-2, CA-3, CA-10).
- **Un buzzer armé ignore le message** (CA-4, comme US-FW-017 CA-4) ; Éliminé : silence total ; il remplace une réaction ; le mode ne change pas (CA-4, CA-6). Contraire de `game_started` (#62) et de `final_ranking` (#61), qui désarment : ce message arrive entre deux questions, un buzzer armé est l'anomalie, et ne pas le désarmer protège la question en cours.
- **L'écran reste jusqu'au message suivant, sans minuterie** (CA-5, #37) ; la photo n'est pas gardée pendant la question (constat 6).
- **Abandon à 10 s** (CA-8, CA-9) : un tiers du ping du hub (30 s), valeur provisoire non mesurée ; une photo qui arrive après un autre écran n'est jamais dessinée (CA-8).
- **L'écran retenu est l'attente, pas la photo** (CA-5, constat 5) : le décorateur de US-FW-015 retient un modèle, une photo exigerait un nouveau téléchargement hors réseau.
- **Photo recadrée au centre dans 764 × 400 px, cadre blanc ; texte monochrome de 48 px** ; ni capsules, coins arrondis, thème, haut-parleur ni barres d'égaliseur (CA-9, CA-10, constat 7) ; bandeau sans points ni rang (CA-7).
- 10 CA : 0 tenu, 2 en partie (CA-6, CA-10), 8 non implémentés ; 8 logique, 2 adaptateur ; neuf constats reportés. Statut de l'US : « Partielle ». Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : `HubMessage` ne porte ni `media` ni `url` et `MessageDeserializer::Parse` ne les lit pas ; aucun modèle ni texte pour ces écrans ; `ScreenPresenter::ScreenFor` ne lit l'état armé que pour `timer_end` ; `HubMessageDispatcher` n'a rien à changer ; `GfxScreen` ne dessine aucune image et aucun `GET` d'image n'existe (`src/HttpTokenFetcher.cpp` : un `POST` seulement). Aucun test ne fige un ancien rendu à réécrire : les trois `MessageWithoutDisplayTest` ne portent que sur `play_sound_url` et `play_system_sound`, qui restent sans écran.
- Hub : une session `docs(specs)` ajoute `question_media` (corps, déclencheur Angular, composition de l'`url`) et implémente US-016 (service des fichiers) avant tout `feat` ; le firmware ne se smoke-teste qu'avec `scripts/fake-hub.ps1`, à étendre (touches et petit serveur de fichiers).
- Décision #34 : son « à définir côté hub » reste vrai côté hub ; côté firmware, le déclencheur, la fin de l'écran, la photo pendant la question et la source de l'image sont tranchés.
- Dettes : une ajoutée (« Photo ou son avant la question : preuves manquantes et tests à écrire »), huit complétées (« Photo et son avant la question maquettés sans message ni report », « Table de rendu §8.2 incomplète », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Un `POST /api/v1/token` synchrone à chaque connexion », « Dépendances flottantes », « `fake-hub.ps1` validé au smoke test seulement », « Rendu cible des maquettes partiellement reporté », « Bandeau du haut sur le seul écran « Connecté » »).
- Deux US voisines corrigées d'une phrase : US-FW-017 (CA-4 : « cinq » devient « six » messages lus avec l'état armé) et US-FW-012 (CA-13) ; le `README` passe US-FW-020 en « Rendu », « Partielle », les US-FW-021 et 022 restent « Vides ».

## #64 — docs(specs): write US-FW-021, play the sounds of the game

**Contexte** — US-FW-021 était « Vide » (le haut-parleur et le son du feedback local restaient ouverts, CDC §10 n°2) et le dernier handoff (`2026-11-22-1913`) proposait une session de code (`fix(game): arm only from the inert mode`), non cette US : session menée en **cadrage seul**. Le réel : aucun code audio (`lib/`, `src/`, `platformio.ini`), `HubMessage` sans `sound_id` ni `url`, `HubMessageDispatcher` à quatre branches, aucun `GET` de fichier (`src/HttpTokenFetcher.cpp` : un `POST` seulement). Le CDC §8.1 et §8.2 laissent l'écran inchangé pour `play_sound_url` et `play_system_sound` et les donnent valables en « tout » mode. Le hub **n'émet aucun son et ne sert aucun fichier** : `src/` n'a aucune occurrence de `SYSTEM_SOUNDS`, `sendSystemSound`, `play_system_sound`, `play_sound` ni de `uploads` à `ed6bd31` ; US-018 (dix `sound_id`, CA-17 « joue le son préchargé », CA-18 « séquentiel, file d'attente côté firmware ») et US-017 (jingles mp3, wav, ogg de 10 Mo au plus, CA-29 `url` absolue) ne sont pas implémentées. Le matériel (décision #1) : CrowPanel 5″, haut-parleur I²S sur les GPIO 17, 18 et 42 d'après le wiki d'Elecrow, schéma non lu. Mesures (hors dépôt) : WAV 16 bits mono, 31,2 Kio/s à 16 kHz, dix sons de 1,5 s = 469 Kio (646 Kio à 22,05 kHz, 1 292 Kio à 44,1 kHz) ; 253 Kio libres dans l'application, 1 408 Kio de partition de données supposés (`default.csv` 4 Mo, table non lue) ; PSRAM non lue (8 Mo supposés, tampon d'image 768 000 o) ; 10 Mo en mp3 à 128 kbit/s = 625 s. `ESP32-audioI2S` lue au tag 4.0.1 : wav, mp3, vorbis (ogg), flux HTTP ou fichier, tâche audio propre, PSRAM requise, GPL-3.0.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions, les quatre recommandations retenues) —
- **Sons système : un WAV 16 kHz mono par identifiant en LittleFS**, `<sound_id>.wav` (CA-11). Écartés : des tableaux C dans le binaire (469 Kio pour 253 Kio libres), un téléchargement au démarrage depuis le hub (aucun fichier servi, dix requêtes de plus à chaque démarrage).
- **Jingle : flux HTTP lu au fil du téléchargement** (CA-12). Écartés : un téléchargement complet en PSRAM (10 Mo contre 7,6 Mo libres supposés), un constat reporté sans lecture.
- **Aucun son local à l'appui armé** (CA-9) : le son vient du hub, après un aller-retour réseau non mesuré ; un appui MCQ reste muet. Tranche CDC §10 n°2. Écartés : un son local SPEED avec le doublon du hub ignoré (une règle de plus), un constat reporté.
- **Ambiance interruptible, file de quatre** (CA-3, CA-4) : `WAITING` et `SUSPENSE` sont coupés par tout autre son ; les autres restent séquentiels (US-018 CA-18). Écartés : séquentiel strict (un `SUSPENSE` de 20 s retarderait `BUZZ_LOCKED`), un nouveau son qui coupe toujours le courant (contredit CA-18).

**Choix de Claude, à relire en PR** —
- **Dans tout mode sauf Éliminé** (CA-1, CA-5) : colonne mode « tout » du CDC ; l'Éliminé coupe le son en cours et vide la file, comme le silence total de US-FW-006 CA-9.
- **Message inexploitable, échec ou abandon à 10 s : silence** (CA-2, CA-8), aucun écran d'erreur, aucune relance, la file passe au suivant ; 10 s reprend la valeur provisoire de US-FW-020 CA-9.
- **Perte de liaison : file vidée, flux coupé, son préchargé terminé** (CA-6) : un son d'événement passé est périmé.
- **Un jingle suit la file et n'est pas interruptible** (CA-3, constat 7) ; **sons lus une fois**, sans boucle ; **volume fixe et unique** (CA-13, constat 5).
- **Le son d'un `question_media` de type son est un jingle** (CA-7), muet si le buzzer est armé (US-FW-020 CA-4) ; l'écran « Écoute bien ! » n'attend pas le son (US-FW-020 CA-2).
- **Lecture non bloquante** (CA-10) : un appui armé pendant un son est pris comme sans son.
- **Bibliothèque candidate `ESP32-audioI2S` 4.0.1, hors CA** : GPL-3.0, PSRAM requise, non épinglée dans `platformio.ini`, mémoire et chemin réseau non mesurés (constat 4) ; à confirmer avant le `feat`.
- **Couche « Son », statut « Partielle »** ; 13 CA : 0 tenu, 2 en partie (CA-1, CA-9), 11 non implémentés ; 10 logique, 3 adaptateur ; huit constats reportés. Aucun test, aucun code, aucun smoke test dans cette session.

**Conséquences** —
- Écarts de code : aucun champ `sound_id` ni `url` lu (`HubMessage`, `MessageDeserializer::Parse`), aucun lecteur ni file, aucune branche pour les `play_*` dans `HubMessageDispatcher`, aucun appel dans `ConnectionEventHandler::OnMessageReceived`, aucune bibliothèque audio dans `platformio.ini`, aucun I²S dans `setup()`, aucun fichier audio, aucun port de liaison (US-FW-009 CA-4) pour vider la file. Aucun test ne fige un ancien rendu à réécrire : `MessageWithoutDisplayTest.LeavesTheScreenUnchanged` (`test_lcd_renderer`, `test_screen_presenter`) et `MessageWithoutDisplayTest.ShouldHaveNoTextToDisplay` (`test_rendering`) restent vrais, les sons n'ayant pas d'écran.
- Hub : US-018 et US-017 sont à implémenter avant tout `feat` ; US-018 CA-18 est précisée côté firmware (ambiance interruptible), à reporter au hub ; `question_media` reste à spécifier (décision #63) ; le firmware ne se smoke-teste qu'avec `scripts/fake-hub.ps1`, à étendre (touches de sons, petit serveur de fichiers audio).
- Dépôt : partition de données partagée avec les personnages (469 Kio de sons + 363 470 o d'images, environ 59 % de 1 408 Kio supposés) ; schéma de la carte à lire pour le haut-parleur et pour les broches du bus RGB.
- Dettes : une ajoutée (« Sons : preuves manquantes et tests à écrire »), sept complétées (« Dialogue avec le hub : preuves manquantes », « `buzz_locked`, `question_open`, `question_title` et `question_result` jamais émis par le hub », « Dépendances flottantes », « Réactions du personnage : stockage et décodage des images », « `fake-hub.ps1` validé au smoke test seulement », « Photo et son avant la question maquettés sans message ni report », « Bus RGB sur des broches à double rôle »).
- Trois US voisines corrigées d'une phrase : US-FW-004 (CA-5 : les `play_*` jouent un son), US-FW-006 (CA-9 : ni joué, son coupé) et US-FW-020 (constat 8 : lecture du son tranchée) ; le `README` passe US-FW-021 en couche « Son », « Partielle » ; seule US-FW-022 reste « Vide ».

## #65 — docs(specs): write US-FW-022, show the configuration screen

**Contexte** — US-FW-022 était « Vide, bloquée » (canal d'appairage, déclencheur et contenu du QR non décidés, application mobile inexistante) et le dernier handoff (`2026-11-22-1929`) proposait une session de code (`fix(game): arm only from the inert mode`), non cette US : session menée en **cadrage seul**. Le réel : `ScreenModel` à six variantes sans QR ni engrenage, aucune occurrence de `qrcode`, `nfc`, `nvs` ou `Preferences` dans `lib/`, `src/`, `test/`, Wi-Fi, compte et adresse du hub compilés (`secrets.h`, `main.cpp`) : un binaire par buzzer pour les dix comptes du hub (US-002 CA-1). Le hub (`ed6bd31`) n'a aucun point d'accès ni message de configuration ; sa VISION mentionne une application mobile Android et NFC. La CrowPanel 5″ n'a pas de NFC d'après Elecrow (carte TF, 2 GPIO, haut-parleur, UART0, 2 I²C, batterie), et l'I²C 19 et 20 sert au tactile. Mesures (hors dépôt, `segno`, niveau bas, en caractères) : QR de 26 caractères = version 2 (25 modules, 9 px dans les 248 px de la carte), 41 (`WIFI:`) = version 3 (8 px), 140 = version 7 (5 px), 239 = version 10 (4 px) ; version 11 = 321 octets au plus (61 modules, 4 px). `LGFXBase::qrcode` (`dd228d1`, 1.3.0) : niveau bas fixe, `alloca` à chaque version essayée, 2 541 octets cumulés jusqu'à la version 11, 59 700 jusqu'à la 40.

**Décision** (cadrage validé par Olivier, 2026-11-22, une salve de quatre questions, les quatre recommandations retenues) —
- **Périmètre : l'écran D6 dormant, le reste en constats reportés** (CA-1 à CA-6). Écartés : un dossier de décision sans CA (D6, pourtant décidé par #33 et #36, resterait non cadré), D6 plus des règles de déclencheur et de sortie (des CA sans stockage ni canal, non vérifiables).
- **Cible de la configuration : Wi-Fi, adresse du hub et compte du buzzer, reçus à l'exécution** (constat 3), pour un seul binaire pour les dix buzzers. Écartés : le Wi-Fi seul (la VISION du hub ; dix binaires), un report.
- **Canal d'appairage : reporté** (constat 1). Écartés : un point d'accès temporaire avec un QR `WIFI:` (le buzzer coupe son Wi-Fi station, serveur HTTP non mesuré en flash), le BLE (pile non mesurée, cohabitation avec le Wi-Fi non vérifiée), le NFC (absent de la carte).
- **Déclencheur et sortie de D6 : reportés** (constat 5). Écartés : l'absence de configuration enregistrée (exige un stockage, modifie US-FW-005 CA-1), l'appui long (l'init est bloquant, US-FW-005 CA-11), le `401` (modifie US-FW-015 CA-9 et US-FW-005 CA-5).

**Choix de Claude, à relire en PR** —
- **Borne de 321 octets** (CA-2) : version 11, 61 modules, 4 px par module ; au-delà, la pile de la tâche est exposée à l'`alloca` en boucle de LovyanGFX (59 700 octets cumulés au pire, pile non lue). Elle couvre le pire contenu mesuré (239 caractères).
- **Repli lisible** (CA-2) : une chaîne vide, de plus de 321 octets ou contenant un octet nul donne D6 **sans carte**, le titre seul, plutôt qu'un écran inchangé ou un QR partiel.
- **Rendu sans engrenage ni anneau** (CA-5, constat 6) : titre blanc de 48 px (la plus grande des trois polices embarquées, 235 px), comme l'habillage de D4 et D5 reporté par US-FW-019 constat 2. C'est un écart avec la maquette validée en #36.
- **Bandeau d'init sans batterie, de 60 px** (CA-1) : le réel gagne sur la maquette (batterie 78 %, 44 px).
- **Géométrie reprise de la maquette** (CA-5) : carte de 288 px, remplissage de 20 px, écart de 48 px, ligne de 571 px centrée.
- **D6 local et statique** (CA-1, CA-4) : aucun message, aucun mode, aucune animation.
- **Couche « Rendu », statut « Partielle »** ; 6 CA : 0 tenu, 1 en partie (CA-4), 5 non implémentés ; 4 logique, 2 adaptateur ; sept constats reportés. Aucun test, aucun code, aucun smoke test dans cette session. Le CDC §2 (module NFC) n'est pas modifié.

**Conséquences** —
- Écarts de code : aucune variante d'écran de configuration, aucune méthode de `ScreenPresenter`, aucun masquage des zones pour D6, aucun dessin de QR, aucun stockage de configuration. Aucun test ne fige D6 ; `LoginOutcomeDisplayTest.ShowsTheRefusalScreenWithoutTopBarWhenTheCredentialsAreRefused` fige encore un écran de refus sans bandeau (constat 5).
- Hub : aucun changement ; le point d'accès ou le message de configuration dépendent du canal. Le CDC §2 contredit le matériel (pas de NFC) : à corriger à la suppression du CDC.
- Dettes : une ajoutée (« Configuration (écran D6) : preuves manquantes et tests à écrire »), cinq complétées (« Paramétrage NFC non spécifié », « Configuration maquettée sans déclencheur, canal ni report », « Adresse du hub en dur, en HTTP clair », « Attente du maître du jeu et présentation de la partie… » dont la phrase « non maquetté » était fausse depuis #36, « Dépendances flottantes »).
- Aucune US voisine contredite ; le `README` passe US-FW-022 en couche « Rendu », « Partielle » : plus aucune US n'est « Vide ».

## #66 — feat(reconnection): show the out-of-game screen after the third failed reconnection

**Contexte** — Le smoke test du 2026-11-24 (C03) a constaté qu'après l'élimination (US-FW-006 CA-3, réseau arrêté par la décision de `fix(reconnection): stop all network activity once the buzzer is eliminated`) l'écran resté affiché était « Connecté » : `IsEliminated()` devenait vrai et `ConnectionEventHandler` arrêtait le réseau, mais rien ne dessinait l'écran « Hors jeu » de US-FW-015 CA-8 et CA-12 (décision #58). Le CDC §4.4 et §8.2 (ligne `(réseau : 3ᵉ échec consécutif…)`) donnent le contenu : anneau avec le symbole marche/arrêt, « Hors jeu », « Connexion perdue après 3 tentatives », « Redémarre le buzzer pour revenir », zones masquées, terminal. Un bandeau du haut sans état n'existe pas dans le code : `TopBarFor` ne le rend qu'avec `auth_success`, et aucun port d'état de liaison n'existe (US-FW-009 CA-4).

**Décision** (cadrage validé par Olivier, 2026-11-24) —
- **Bandeau de « Hors jeu » : le dernier nom connu, sans icône de liaison** : le nom est l'`username` du dernier `auth_success` (US-FW-009 CA-1), conservé jusqu'à l'élimination ; l'icône de liaison barrée n'est pas dessinée (US-FW-009 CA-8, hors périmètre, la dette « Bandeau du haut sur le seul écran « Connecté » » reste). Écarté : un port d'état de liaison dans cette session (c'est le port de la coupure, CA-1, à écrire avec elle).
- **Type de commit `feat`** : comportement observable modifié (un écran de plus à l'élimination).

**Choix de Claude, à relire en PR** —
- **Un port `OutOfGameDisplay` (`lib/connection/`, `ShowOutOfGame()`), séparé de `MessageRenderer`**, plutôt qu'une méthode de plus sur `MessageRenderer` : l'élimination n'est pas un message du hub et les doubles de `MessageRenderer` n'ont pas à la connaître. `LcdRenderer` réalise les deux interfaces ; `main.cpp` lui passe le même objet deux fois. `ConnectionEventHandler` prend le port en paramètre (avant `NetworkHalt`).
- **Le dernier nom est retenu par `LcdRenderer`** (`lastVisibleTopBar`, mis à jour à chaque message dont le bandeau est visible, donc aujourd'hui au seul `auth_success`), pas par `ConnectionEventHandler` ni par `ScreenPresenter` (sans état) : c'est lui qui connaît déjà le rendu des messages. Sans `auth_success` jamais reçu (impossible en production : la politique n'est armée qu'au premier), le bandeau est visible, nom vide (US-FW-009 CA-1). Le `feat` qui retient le nom pour tous les écrans (US-FW-009 CA-3) reprend cet état.
- **Le texte vit dans le modèle** : `OutOfGameScreen{title, cause, wayOut}`, rempli par `ScreenPresenter::ScreenForOutOfGame()` d'après `DisplayState` ; `GfxScreen` ne porte aucun libellé et reste un simple dessin. Les trois chaînes sont donc testées en natif. Écarté : un modèle sans champ avec les libellés dans `GfxScreen` (non testables).
- **Affichage une seule fois, jamais sur un réseau déjà arrêté** : `PropagateEliminationIfAny` n'appelle `ShowOutOfGame()` que si `NetworkHalt` n'est pas arrêté, avant d'arrêter le réseau. Une élimination repassée après l'arrêt (échecs reçus ensuite) ne redessine pas ; un réseau arrêté par un `401` en reconnexion (US-FW-006 CA-10, écran de refus, terminal) ne peut pas être recouvert par « Hors jeu » (US-FW-015 CA-10 : le refus ne passe pas par « Hors jeu »).
- **Zones masquées par le repli générique** de `TappableZonesScreen` (aucun code ajouté, un test le fige). Terminal : les messages ignorés (US-FW-006 CA-9) et le mode Éliminé qui ignore les appuis (US-FW-002 CA-9) suffisent ; rien n'est ajouté.
- **Dessin au pinceau rond** : anneau de 128 px = un disque rose et un disque noir de 9 px de moins (`fillCircle`, rayon 64 : 129 px au pixel près) ; symbole marche/arrêt de `fail-02-out.html` mis à l'échelle 128/36 (arc de rayon 29 px, centre 3 px sous celui de l'anneau, ouverture de 86° ; barre de 30 px), tracé par disques de 9 px plutôt que par `fillArc`, dont le sens des angles n'a pas pu être vérifié ici. Écart de 1 px sur l'anneau assumé, à voir au smoke test.
- **Mesures de la spec reprises telles quelles** (titre 62 px, lignes 50 px, écarts de 24 px, pile de 362 px) et non les hauteurs de ligne de `measurer` (64 et 50 px à 90 % d'interligne) : la pile ne ferait plus 362 px.

**Conséquences** —
- Écarts de code restants : pas de liaison barrée au bandeau, pas d'écran de coupure ni de remplacement d'une réaction, son non coupé (US-FW-021 CA-5).
- Le bandeau n'est dessiné par `GfxScreen` qu'avec un `TextScreen` et « Hors jeu » ; les autres modèles l'ignorent toujours.
- `LcdRenderer` a deux responsabilités de rendu (messages et élimination) : à rediscuter si la coupure (CA-1) ajoute un troisième port.
- Dettes : « Éliminé : écran « Hors jeu » et son coupé non implémentés » réduite au son coupé (renommée « Éliminé : son coupé non implémenté »), « Écrans de coupure : preuves manquantes et tests à réécrire » et « Bandeau du haut sur le seul écran « Connecté » » ajustées. Aucune dette ajoutée.
- Vérifié : suites natives (voir le handoff) ; `src/GfxScreen.h` et `src/main.cpp` non compilés en local (PlatformIO absent, registre bloqué) : la CI de la PR fait foi.

## #67 — feat(reconnection): show the cut-off screen when the established connection is lost

**Contexte** — Après #66 (« Hors jeu »), la perte de la connexion établie ne produisait toujours aucun écran : `ConnectionEventHandler::OnConnectionLost` n'appelait que le compteur, un buzzer armé envoyait encore `answer` ou `buzz` et affichait son feedback pendant la coupure, le bandeau du haut n'avait aucune liaison (US-FW-009 CA-4, CA-8) et `GfxScreen` gardait lui-même les propositions et la zone choisie (dette « Textes des zones retenus par l'adaptateur »). La décision #58 avait tranché le comportement (écran retenu à la couture `Screen`, appuis ignorés, mode conservé) ; la décision #66 avait écarté le port d'état de liaison « à écrire avec la coupure ».

**Décision** (périmètre fixé par la demande de session, 2026-11-24 ; les CDC font foi, aucun trou constaté sur les CA visés) —
- **Visés** : US-FW-015 CA-1, CA-2, CA-4, CA-6, CA-7, CA-11 ; US-FW-009 CA-4 et CA-8 ; la dette des textes de zones retenus par l'adaptateur. **Hors périmètre** : CA-5 de US-FW-015 (aucune réaction n'existe), le reste de US-FW-009, CA-3 et CA-8 à CA-10 de US-FW-015 (déjà faits ; la liaison barrée de « Hors jeu » vient avec la liaison du bandeau).
- **Type de commit `feat`** : comportement observable modifié (un écran de coupure, des appuis ignorés, une icône de liaison).

**Choix de Claude, à relire en PR** (aucun ne vient des CDC) —
- **Un port `LinkStateDisplay` (`lib/connection/`, `ShowLinkLost(int attempt)`)** réalisé par `LcdRenderer`, appelé par `ConnectionEventHandler` à la perte de la connexion établie et à chaque échec compté (jamais avant le premier `auth_success`, jamais une fois le réseau arrêté : l'élimination l'arrête, donc jamais « 4/3 »). **Un seul sens** : « liée » est l'`auth_success` lui-même (`TopBarFor`), un second appel de port n'aurait aucun effet visible. Écarté : un port à deux sens (mort aujourd'hui, à ajouter avec US-FW-009 CA-3 quand tout écran portera le bandeau).
- **`RetainingScreen` (`lib/rendering/`)** : décorateur de `Screen` entre les deux producteurs et `TappableZonesScreen`. Il retient le dernier écran affiché, ignore `ScreenUnchanged`, et complète le `ConnectionLostScreen` que `LcdRenderer` émet avec ce qu'il atténue (`dimmed`) et si la coupure était déjà à l'écran (`bannerOnly`). Il retient aussi les propositions et la zone choisie (la règle de l'ancien état de `GfxScreen`, déplacée telle quelle) et les met dans `HighlightedZoneScreen`, `ChosenZoneScreen` et `BannerScreen` : `GfxScreen` ne garde plus aucun état, ce qui traite la dette. Écartés : garder l'état dans `GfxScreen` et ne retenir que le modèle (la coupure d'après une reconnexion redessinerait les propositions de la question précédente), le mettre dans `DisplayState` (deux instances, #58). **Défaut assumé** : un même type de modèle est « partiel » côté producteur et « complet » après le décorateur (`zoneTexts`, `chosenZone`, `dimmed`, `bannerOnly` vides à la production) ; des types distincts auraient doublé le visiteur de `GfxScreen`.
- **`bannerOnly` décidé en logique** (testable) plutôt que par un état de `GfxScreen` : à chaque échec compté, seul le bandeau rouge est repeint (CA-11).
- **Sous la coupure, le texte d'en-tête d'un résultat n'est pas redessiné** : les propositions sont dessinées de y 120 à la fin de la dalle (380 × 180 px par zone, 380 × 160 px utiles, comme la spec) et le bandeau rouge prend la place de l'en-tête ; un texte plein écran est centré dans la même zone. La spec ne dit pas comment redessiner un écran qui portait un texte d'en-tête et des zones.
- **Icône de liaison** (US-FW-009 CA-8) : la maquette `qcm-02-choices.html` (viewBox 24 × 18) à l'échelle 1,5 (36 × 27 px), à 10 px du bord droit, tracée au pinceau rond (comme l'anneau de #66) ; coupée : **rose `#ff8fa6`**, arcs et point à 55 %, barrée. Le critère dit « rouge » ; la maquette (`.link.lost`) et la géométrie de US-FW-015 donnent ce rose aux icônes, le rouge `#e8174f` étant celui du bandeau de coupure. Taille et tracé sont des choix de session.
- **Couleurs en RVB 888 (`uint32_t`)** dans `GfxScreen` : lu dans les en-têtes de LovyanGFX (`LGFXBase.hpp`, `colortype.hpp`, dépôt cloné hors du dépôt, `dd228d1`), un `int` (`TFT_WHITE`) est lu en RVB 565 et un `uint32_t` en RVB 888 ; `DrawTextIn` et `DrawZones` prennent donc un `uint32_t`. Les constantes sont `static constexpr` (un `static const` lié à un `const T&` demanderait une définition hors classe).
- **Les appuis** : `BuzzerBehavior::OnLinkLost` / `OnLinkEstablished` (un indicateur `isLinkCut`, « liée » par défaut : aucune coupure avant le premier `auth_success`), joints par `HubMessageDispatcher` comme `OnEliminated`. La coupure commence à la perte de la connexion établie, **se rétablit à l'`auth_success`**, pas à l'ouverture de la connexion (CA-4, CA-7).
- **`ReconnectionPolicy` expose `IsArmed()` et `CurrentAttempt()`** (échecs comptés + 1). La garde `IsEliminated()` de `ShowLinkLostIfAny` a été retirée : le mutant qui la supprimait survivait (l'élimination arrête toujours le réseau avant, `networkHalt.IsHalted()` suffit).
- **`ArmedBuzzerStillAnswersAfterThreeDisconnections` réécrit** (`…OnceTheAuthSuccessIsReceived`) : il figeait l'appui qui part pendant la coupure, que CA-4 interdit. Les attentes de « Hors jeu » passent à la liaison coupée (CA-8), comme le dit l'US.
- **Les libellés sont dans le modèle** (`ConnectionLostScreen{title, attemptLabel, attempt, attemptCount, …}`, `DisplayState`), comme « Hors jeu » en #66 ; le « 3 » de « Tentative N/3 » est une constante de `DisplayState`, doublon assumé du seuil de `ReconnectionPolicy`.
- **Nouveau répertoire de test** `test/test_retaining_screen` (27 répertoires). `LoginOutcomeDisplay` reste branché directement sur `TappableZonesScreen` (écran de refus terminal).

**Conséquences** —
- US-FW-015 : CA-1, CA-2, CA-3, CA-4, CA-6 tenus par des tests natifs ; CA-7 en partie (l'écran de l'`auth_success` reste « Connecté » : D4 est US-FW-019) ; CA-8 et CA-12 en partie (liaison dessinée, non constatée) ; CA-11 implémenté, non constaté ; CA-5 inchangé. US-FW-009 : CA-4 en partie, CA-8 implémenté, non constaté.
- Dettes : « Textes des zones retenus par l'adaptateur » renommée « Propositions retenues jamais effacées (`RetainingScreen`) » et réduite ; « Envoi d'une réponse ou d'un buzz sans contrôle pendant une coupure » renommée « Retour de `sendTXT` non lu… » ; sept autres ajustées (bandeau, preuves, habillage, éliminé, reconnexion, instances de `DisplayState`, table de rendu, visiteur générique). Aucune dette ajoutée.
- Risque levé par le smoke test du 2026-11-24 (voir « Correction » plus bas) : la bibliothèque émettait bien un échec **et** une fermeture par tentative ; « Tentative N/3 » avançait de deux (1/3 puis 3/3) et « Hors jeu » arrivait à la 2ᵉ tentative.

**Correction du 2026-11-24 (second commit de la PR, `fix(reconnection): count a failed reconnection attempt once`)** —
- **Constat** (dalle, hub arrêté puis relancé, 5 coupures d'environ 12 s) : « Tentative 1/3 » puis directement « 3/3 », sans « 2/3 ». Le CDC (US-FW-015 CA-1 ; US-FW-006 CA-3, CA-6, CA-7, CA-8) veut N = échecs comptés + 1, un redessin à chaque échec compté, jamais « 4/3 ».
- **Cause établie par le code** (`WebSockets` 2.7.3, dépôt à `1c8b8de`, `WebSocketsClient.cpp` : `loop()` l. 238-340 dont le connect raté l. 338, `clientDisconnect` l. 554-610, `clientIsConnected` l. 616-640 dont le nettoyage l. 636) : un connect raté laisse un `WiFiClient` non nul et non connecté ; la lecture suivante de `clientIsConnected` appelle `clientDisconnect(…, "TCP connection cleanup")`, qui émet `WStype_DISCONNECTED`. `ObservableWebSocketsClient::LoopAndTellIfTheConnectFailed` appelait `clientIsConnected` dans son propre `return` : cette fermeture arrivait donc dans le même tour que le signal `ConnectionAttemptFailed`, avant lui. Deux échecs comptés pour une tentative : 2/3 redessiné puis aussitôt 3/3 (quelques millisecondes), et élimination à la 2ᵉ tentative au lieu de la 3ᵉ. Reproduit hors dépôt avec les sources réelles de la bibliothèque (réseau simulé) : 1/3, 2/3 et 3/3 dans le même tour, puis « Hors jeu » à la 2ᵉ tentative ; après correction : 1/3, 2/3, 3/3, « Hors jeu » à la 3ᵉ.
- **Décision** : une tentative ratée = la seule fermeture « TCP connection cleanup ». `ObservableWebSocketsClient` est supprimée (plus de lecture de l'état protégé) ; `WebSocketEventListener` transmet la raison de fermeture ; `BuzzerEventTranslator` traduit cette raison en `ConnectionAttemptFailed`, toute autre en `OnConnectionLost`. Les autres fermetures d'une tentative (« HTTP 4xx », « WebSocket handshake failed », délai d'en-tête) produisent déjà un seul événement et restent comptées par `OnConnectionLost` (perte établie consommée).
- **Écarté** : ne garder que la fermeture et supprimer `BuzzerEventType::ConnectionAttemptFailed` (une soixantaine d'appels de tests à migrer, et le nom d'un échec de tentative disparaîtrait du modèle) ; filtrer le signal côté adaptateur (la fermeture arrive de toute façon au `loop()` suivant) ; relire `_lastConnectionFail` autrement (même dépendance à l'état protégé).
- **Preuves** : 3 tests natifs ajoutés dans `test_connection` (le premier était rouge avant la correction) ; 5 mutants sur le traducteur et 1 sur la politique, tous tués. Aucun test natif ne peut reproduire la chaîne réelle (bibliothèque et adaptateur) ; ni compilée pour l'`esp32` ici, ni constatée sur la dalle après correction. À challenger : la dépendance à la chaîne « TCP connection cleanup » (dette « L'échec d'une tentative se lit dans la raison de fermeture de la bibliothèque »).
- **Autre constat de la dalle, non lié** : `connect()` bloque jusqu'à 5000 ms quand l'hôte ne répond pas et l'intervalle de 5 s court depuis la fin de la tentative (`_lastConnectionFail`) : jusqu'à 10 s entre deux comptes, ce qui laisse « 1/3 » à l'écran plus longtemps que prévu par US-FW-006 CA-8 ; déjà dans la dette « Reconnexion : preuves manquantes ».
- Vérifié (voir le handoff) : les 27 répertoires natifs compilés à la main ; 57 mutants sur la logique ajoutée, tués sauf un équivalent (retiré) ; `src/GfxScreen.h` contrôlé en syntaxe contre les en-têtes réels de LovyanGFX (backend framebuffer Linux), **ni compilé pour l'`esp32`, ni vu sur la dalle** ; `src/main.cpp` non compilé. La CI de la PR fait foi pour `pio test -e native`.

## #68 — refactor(startup): make the start-up sequence testable

**Contexte** — La séquence de démarrage vivait dans `setup()` et `loop()` de `src/main.cpp`, avec la globale `startupHalted` : ni l'arrêt de `loop()` après un `401` (US-FW-005 CA-5), ni l'absence de lecture d'appui pendant le démarrage (CA-11), ni l'ordre « token, intervalle de reconnexion, ouverture du WebSocket » n'avaient de test natif (dette « Démarrage : preuves manquantes »). Le comportement est tranché par US-FW-005 et ne change pas.

**Décision** (périmètre fixé par la demande de session, 2026-11-24 ; aucun trou du CDC ni des US constaté sur CA-5 et CA-11) —
- **Type de commit `refactor`** : comportement observable inchangé. Les tests ajoutés caractérisent le comportement existant ; ils sont nés rouges (API absente, échec de compilation) puis verts.
- **Extraire vers `lib/startup/`** la séquence d'après le Wi-Fi et le tour de `loop()` ; `main.cpp` ne fait plus que câbler. Hors périmètre, intacts : l'attente du Wi-Fi et l'init matérielle dans `setup()` (dette « `setup()` bloquant »), l'écran d'init statique, « un seul statut arrête le login », tout comportement observable.

**Choix de Claude, à relire en PR** (aucun ne vient des CDC) —
- **`StartupSequence::Run()`** (login, écran, puis token, intervalle et ouverture du WebSocket, ou arrêt) rend un `StartupOutcome` (`Started` ou `Halted`) et porte l'état d'arrêt (`IsHalted()`), à la place de `startupHalted`. Elle dépend de `TokenAcquisition` et de `LoginOutcomeDisplay` **concrets** (déjà testés avec leurs faux de dessous : `MockTokenFetcher`, `MockSleeper`, `MockScreen`), pas d'interfaces de plus. Écarté : un port « connexion Wi-Fi » dans la séquence (de la logique en moins, un port en plus : la dette « `setup()` bloquant » est à part) ; fondre l'arrêt du démarrage dans `NetworkHalt` (il fermerait un client jamais ouvert : un appel de plus à `disconnect()`, ce n'est plus un refactor).
- **`BuzzerLoop::Tick()`** reprend `loop()` à l'identique (réseau, lecteur physique, lecteur tactile ; rien si le démarrage ou le réseau est arrêté). Il lit `StartupSequence` et `NetworkHalt` directement et prend les deux `ButtonPressDetector` **concrets** : c'est le lecteur d'appui (`ButtonReader`) qui prouve qu'aucune lecture n'a lieu. Écarté : un port « état d'arrêt » unique (un port pour deux booléens déjà lisibles).
- **Trois ports minces**, chacun réalisé par une classe existante ou un adaptateur : `TokenUpdater` (`UpdateToken`, réalisé par `TokenSessionMessageSender`, dont la méthode gagne `override`), `NetworkLoop` (`Loop`, réalisé par `WebSocketEventListener`, `override` sur `Loop`) et `ConnectionOpener` (`SetReconnectInterval` puis `Open`, réalisé par le nouvel adaptateur `src/WebSocketConnectionOpener`). **Deux méthodes** pour l'ouverture, pas une : l'ordre « intervalle avant `begin` » est ainsi testable.
- **L'adresse du hub reste dans `main.cpp`** : `WebSocketConnectionOpener` reçoit l'hôte, le port et le chemin de ses arguments. La dette « Adresse du hub en dur » garde ses deux occurrences et son pas séparé.
- **Messages série** : « Login OK… » et « Login refused… » sont écrits par `setup()` d'après le `StartupOutcome`, après l'ouverture du WebSocket et non avant. `client.begin()` n'écrit rien et ne se connecte pas (la connexion se fait dans `loop()`), donc l'ordre observable sur le port série est inchangé ; lu dans `WebSockets` (master), pas constaté sur le matériel.
- **Tests dans `test_startup`** (pas de nouveau répertoire), fakes locaux au fichier de test, une fixture qui câble séquence et boucle avec les mêmes lecteurs d'appui, comme `main.cpp`.

**Conséquences** —
- Deux états d'arrêt coexistent toujours (`StartupSequence::IsHalted()` au démarrage, `NetworkHalt` pour l'élimination et le `401` en reconnexion), lus ensemble par `BuzzerLoop`. À rediscuter si un troisième cas d'arrêt apparaît.
- Preuves : US-FW-005 CA-5 et CA-11, US-FW-001 CA-8 (tour de `loop()`), US-FW-006 CA-10 et CA-11 (arrêt de `loop()`) passent de « constat » à « testé en natif » pour la logique ; le câblage de `main.cpp` et `WebSocketConnectionOpener` restent sans test natif.
- Dette « Démarrage : preuves manquantes » réduite : il reste le constat sur la dalle du chemin du `401` au démarrage. Dette « Écran de login refusé en texte seul » : l'arrêt est porté par `StartupSequence`.
- Non exécutés ici : `pio test -e native` et `pio run -e esp32` ; `src/main.cpp` contrôlé en syntaxe contre les en-têtes réels de `WebSockets` et de LovyanGFX (`-DLGFX_LINUX_FB`), hors la classe `LGFX` (bus RGB propre à l'ESP32-S3, déjà non compilable sur Linux avant ce commit).

## #69 — feat(startup): show the init screen while the buzzer connects

**Contexte** — Constaté sur la dalle le 2026-11-24 (hub éteint au démarrage) : `setup()` bloque sur le Wi-Fi et le login, l'écran reste vide. US-FW-010 CA-1 et CA-2 (décision #53) spécifient un écran d'init **statique**, dessiné dans `setup()` avant l'attente réseau, avec le bandeau du haut (nom vide, liaison « coupée ») et trois lignes de même taille (« Buzz’ », « O’Live », « Connexion… », libellés de la décision #28). Aucun trou de CDC constaté : le bandeau (US-FW-009 CA-3, CA-4), les libellés, les zones masquées et le chemin `tappableZonesScreen` sont dits ; l'absence de tout autre rendu avant le premier message était déjà tenue par `ConnectionEventHandler` (rien avant le premier `auth_success`, US-FW-015 CA-6) et par `LoginOutcomeDisplay` (seul un `401` affiche).

**Décision** (périmètre et choix figés avec Olivier : logo en texte et « Connexion… » de la décision #28 ; écran dessiné dans `setup()` juste après `lcd.init()` et avant `WiFi.begin`) —
- **Type de commit `feat`** : capacité observable (l'écran d'init apparaît à la mise sous tension).
- **Hors périmètre, intacts** : clignotement du bandeau, habillage D1, batterie, CA-4 (sous-titre d'attente), `game_resumed`, bandeau du `401` (`LoginOutcomeDisplay` passe toujours `Hidden()`).

**Choix de Claude, à relire en PR** (aucun ne vient des CDC) —
- **`InitScreenDisplay`** (`lib/startup/`, `Show()`), sur le modèle de `LoginOutcomeDisplay` : il prend un `Screen&` (`main.cpp` lui passe `tappableZonesScreen`, comme à l'écran de refus) et appelle une fois `Display(bandeau, modèle)`. Écarté : une méthode de plus sur `LoginOutcomeDisplay` (deux raisons de changer pour une classe) ; l'appeler depuis `StartupSequence::Run()` (le Wi-Fi s'attend avant `Run()` : l'écran serait trop tard).
- **Modèle d'écran** : `ScreenPresenter::ScreenForInit()` rend un `TextScreen` d'un seul texte à retours à la ligne (`DisplayState::LcdTextForInit()` : `"Buzz’\nO’Live\nConnexion…"`), comme l'écran de refus ; `ScreenPresenter::TopBarForInit()` rend `TopBar::ForPlayer("").WithLinkCut()`. La taille unique des trois lignes est celle que `GfxScreen` donne à tout `TextScreen` (US-FW-010 CA-7), non constatée sur la dalle.
- **Pas de `RetainingScreen`** : l'init n'est pas un écran à atténuer sous une coupure (aucune coupure avant le premier `auth_success`) ; `tappableZonesScreen` seul, comme le brief et CA-2.
- **`lcd.fillScreen(TFT_BLACK)` conservé** avant l'écran d'init (effacement initial inchangé).
- **CA-2 sans nouvelle logique** : aucun test nouveau ne prétend le porter seul ; il est tenu par composition (tests existants cités dans US-FW-010). Un test composé vérifie en revanche que l'init, passé par `TappableZonesScreen`, désactive des zones actives.
- **Tests** : deux dans `test_screen_presenter` (texte, bandeau), deux dans `test_startup` (`InitScreenDisplay` : appel exact attendu avec des littéraux, pas via le présenteur ; zones masquées). Les tests de texte, de bandeau et d'appel exact sont nés rouges (API absente) ; le test des zones n'a connu qu'un rouge de compilation (classe absente), jamais un rouge de comportement : il a été muté (17 mutants, tous tués).

**Conséquences** —
- L'ordre « écran d'init avant `WiFi.begin` » vit dans `setup()` : aucun test natif ne le prouve (dette « Démarrage : preuves manquantes »). Le dessin des trois lignes sous le bandeau et l'icône « coupée » de l'init ne sont pas constatés sur la dalle.
- Dette « `setup()` bloquant » : l'absence de rendu d'init est levée pour le statique ; reste le clignotement. Dette « Écran de login refusé en texte seul » : `TopBarForInit()` existe maintenant, mais le refus passe encore `Hidden()` (US-FW-015 CA-9).
- Non exécutés ici : `pio test -e native` (suites natives compilées à la main, voir le handoff) et `pio run -e esp32` ; `src/main.cpp` contrôlé en syntaxe seulement, mêmes erreurs `LGFX` qu'avant.

## #70 — fix(rendering): keep the screen unchanged when an armed buzzer receives question_choices

**Contexte** — US-FW-002 CA-2 (décision #45, livré) fait ignorer par le mode tout message d'armement reçu hors Inerte. `LcdRenderer::Apply` rend le message avant son dispatch (décision #5) et lisait déjà l'état armé (`presenter.ScreenFor(message, armedModeReader.IsArmed())`), mais `ScreenPresenter::ScreenFor` n'utilisait ce paramètre que pour `timer_end` : un `question_choices` reçu par un buzzer déjà armé (MCQ non répondu, SPEED non buzzé) dessinait quatre zones tactiles mortes, les appuis A–D étant ignorés. C'est la dette « zones affichées mais mortes » de US-FW-002 et le CA-6 de US-FW-011 (« zones affichées = zones actives »). Aucun trou de CDC constaté : le CA-6 dit l'observable (écran inchangé, ni zones, ni en-tête, tactile intact, mode inchangé).

**Décision** (périmètre figé avec Olivier : US-FW-011 CA-6 seul) —
- **Type de commit `fix`** : correction d'un comportement incorrect (des zones affichées qui ne répondent pas).
- Un buzzer déjà armé qui reçoit `question_choices` laisse son écran inchangé : `ScreenFor` rend `ScreenUnchanged` ; `LcdRenderer` n'appelle pas `Screen::Display`, donc les zones tactiles ne sont pas touchées (US-FW-011 CA-13). Un buzzer Inerte rend les zones comme avant.
- **Hors périmètre, intacts** : `question_open` et `buzz_unlocked` reçus armés (US-FW-012 CA-13, même écart, encore ouvert), `timer_tick` (CA-8), l'appui pendant une coupure (US-021), les propositions inexploitables (CA-5), l'en-tête et le chrono.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Où vit la règle** : dans `ScreenPresenter::ScreenFor`, à côté de `timer_end`, qui prend déjà l'état armé en paramètre ; `LcdRenderer` n'a pas changé. Écarté : un test dans `LcdRenderer` qui court-circuite avant le présenteur (deux endroits pour la même règle d'écran, et le présenteur est le seul à connaître quels messages arment).
- **Condition** : `questionArmed` seul, sans regarder si les propositions sont exploitables. Des propositions inexploitables rendent déjà `ZonesScreen` vide donc écran inchangé (CA-5) ; armé, c'est inchangé aussi, sans distinction à faire.
- **Tests** : trois niveaux, comme `timer_end`. `test_lcd_renderer` et `test_connection` sont ceux que la spec demande ; `test_screen_presenter` est ajouté (un test) parce que la règle y vit. Dans `test_connection`, deux tests de bout en bout avec le vrai `BuzzerBehavior` : MCQ armé par un premier `question_choices` puis un second non rendu ; SPEED armé, `question_choices` non rendu, un appui A n'envoie rien, `timer_end` rend « Trop tard » (le mode est resté SPEED). Les quatre tests sont nés rouges (écran dessiné), aucun né vert ; `QuestionChoicesShowsTheFourChoicesAsZonesOnScreen` fixe désormais explicitement `IsArmed()` à faux (ce qu'il supposait par défaut).
- **Dette « zones affichées mais mortes »** : réécrite dans le constat de US-FW-002 (soldée pour `question_choices`, reste pour `question_open` et `buzz_unlocked`) ; la clause CA-6 est retirée de « Écran de question : preuves manquantes et tests à réécrire ».

**Conséquences** —
- Un buzzer resté armé (hub qui n'envoie pas `timer_end` avant la question suivante) garde le titre de la question précédente à l'écran jusqu'à `timer_end` : c'est ce que dit le CA-6, pas une régression. Le joueur ne voit pas les nouvelles propositions.
- `ScreenFor` lit maintenant l'état armé pour deux messages ; US-FW-012 CA-13 en ajoutera deux (`question_open`, `buzz_unlocked`), US-FW-017 CA-4 et US-FW-020 CA-4 un chacun.
- Non constaté sur la dalle : le hub (`main`, `54a320e`) n'émet pas `question_choices`, pas de smoke test. `pio test -e native` non exécuté ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.


## #71 — fix(rendering): keep the screen unchanged when an armed buzzer receives question_open or buzz_unlocked

**Contexte** — US-FW-012 CA-13 : un buzzer déjà armé (SPEED non buzzé, ou MCQ non répondu) qui reçoit `question_open` ou `buzz_unlocked` laisse son écran inchangé, « seul un message qui arme est rendu ». Le mode les ignore déjà (US-FW-002 CA-2, décision #45), et `LcdRenderer::Apply` lit l'état armé avant l'aiguillage (décision #5) et le passe à `ScreenPresenter::ScreenFor` ; mais celui-ci ne l'utilisait que pour `timer_end` et, depuis la décision #70, `question_choices`. Un buzzer armé rendait donc encore le titre de `question_open` ou « À nouveau possible de buzzer » alors que son mode n'avait pas bougé : l'écran affichait un état que le buzzer n'avait pas. Même écart, même mécanisme que la décision #70. Aucun trou de CDC constaté : le CA dit l'observable (écran inchangé, message ignoré en entier, mode conservé).

**Décision** (périmètre figé avec Olivier : US-FW-012 CA-13 seul) —
- **Type de commit `fix`** : correction d'un comportement incorrect (un écran qui ne reflète pas l'état armé).
- Un buzzer déjà armé qui reçoit `question_open` ou `buzz_unlocked` laisse son écran inchangé : `ScreenFor` rend `ScreenUnchanged` ; `LcdRenderer` n'appelle pas `Screen::Display`. Un buzzer Inerte rend ces écrans comme avant (texte actuel ; l'écran d'ouverture de CA-1 et CA-11 attend leurs `feat`).
- **Hors périmètre, intacts** : CA-7 (l'état retenu : titre, numéro, « a buzzé » n'existe pas, il n'y a rien à « ne pas retenir »), `timer_tick`, le chrono, `intermediate_ranking`, `question_media`, tout autre CA.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Où vit la règle** : dans `ScreenPresenter::ScreenFor`, comme `timer_end` et `question_choices`, avant `ZoneTextsFor` ; `LcdRenderer` et `BuzzerBehavior` n'ont pas changé. Écarté : une règle dans `LcdRenderer` (deux endroits pour la même règle d'écran).
- **Forme** : une condition explicite sur les deux types (`question_open`, `buzz_unlocked`) en tête de `ScreenFor`, avec le commentaire de la règle. Écarté : un prédicat « message qui arme » dans `DisplayState` (une abstraction pour trois messages ; à reconsidérer quand US-FW-017 CA-4 et US-FW-020 CA-4 s'ajouteront, voir « Conséquences »).
- **Condition** : `questionArmed` seul, sans regarder le titre ni `remaining_seconds` : armé, le message est ignoré en entier, même s'il serait inexploitable.
- **Tests** : trois niveaux, comme `timer_end` et `question_choices`, tous deux paramétrés sur les deux messages (`question_open` avec titre, `buzz_unlocked`). `test_screen_presenter` et `test_lcd_renderer` : un test armé (écran inchangé, `Display` jamais appelé) et un test Inerte (texte d'ouverture actuel). `test_connection` : deux tests de bout en bout avec le vrai `BuzzerBehavior`, SPEED armé puis MCQ armé ; rien n'est rendu, et le mode conservé se prouve par l'appui (un appui rouge envoie le buzz en SPEED ; un appui A envoie la réponse en MCQ, un appui rouge n'envoie rien). Les huit tests armés sont nés rouges (écran dessiné), les quatre tests Inerte sont nés verts et ont été mutés. Aucun test existant ne figeait l'ancien comportement : aucun test réécrit.
- **CA-7** : la trace du CA-13 le dit en toutes lettres (« hors de cette trace ») ; le `feat` de CA-7 devra laisser un message ignoré hors de son état, ce que « Un message ignoré (CA-13) ne le touche pas » (CA-7) exige déjà.

**Conséquences** —
- La dette « zones affichées mais mortes si le mode n'est pas Inerte » (constat de US-FW-002) est soldée pour les trois messages d'armement ; le constat est réécrit dans la spec de US-FW-002.
- `ScreenFor` lit maintenant l'état armé pour quatre messages ; US-FW-017 CA-4 (`intermediate_ranking`) et US-FW-020 CA-4 (`question_media`) en ajouteront deux. Le moment de factoriser en un prédicat est là.
- Même conséquence que la décision #70 : un buzzer resté armé (hub qui n'envoie pas `timer_end` avant la question suivante) ne voit ni la nouvelle ouverture ni la réouverture. À confirmer à l'intégration US-011 et US-012.
- Non constaté sur la dalle : le hub n'émet ni `question_open` ni `buzz_unlocked` (`DEBTS.md`). `pio test -e native` non exécuté ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.


## #72 — fix(rendering): keep the screen unchanged when a buzzer receives timer_tick

**Contexte** — US-FW-011 CA-8 et US-FW-012 CA-4 : un `timer_tick` **ne remplace jamais l'écran**, en MCQ comme en SPEED, armé ou non ; le mode ne change pas (US-FW-004 CA-5) et rien n'est émis. `DisplayState::LcdTextFor` rendait pourtant « N s » en texte plein écran : sur un MCQ armé, `Show` effaçait les zones tactiles alors que le buzzer restait armé (constat du smoke test du 2026-11-09 : aucun `answer` après le tick) ; sur un SPEED, le premier tick remplaçait le titre de `question_open`. Le chrono d'en-tête que ces CA recalent n'existe pas encore (US-FW-011 CA-3 et CA-7, US-FW-012 CA-2 et CA-3) : le recalage est dormant, un `timer_tick` laisse donc toujours l'écran inchangé, y compris avec `remaining_seconds` absent ou non entier. Aucun trou ni contradiction de CDC constaté : les deux CA disent l'observable (écran inchangé, zones et tactile intacts, mode conservé, rien d'émis).

**Décision** (périmètre figé avec Olivier : US-FW-011 CA-8 et US-FW-012 CA-4, hors recalage du chrono) —
- **Type de commit `fix`** : correction d'un comportement incorrect (des zones tactiles effacées sous un buzzer armé, un titre remplacé par « N s »).
- Un `timer_tick` ne produit plus de texte : `DisplayState::LcdTextFor` ne le traite plus, il rend la chaîne vide, `ScreenPresenter::ScreenFor` rend `ScreenUnchanged` et `LcdRenderer` n'appelle pas `Screen::Display`. Aucune lecture de l'état armé : la règle vaut armé ou non.
- **Hors périmètre, intacts** : le chrono d'en-tête et son recalage (CA-7 de US-FW-011, CA-3 de US-FW-012), `question_open` et `buzz_unlocked` armés (décision #71), `question_choices` armé (décision #70), tout autre CA.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Pas de condition en tête de `ScreenFor`** : la décision #70 et la décision #71 ajoutent une condition sur l'état armé, parce que ces messages ont un texte qu'il faut supprimer à certains moments. Ici le message n'a plus de texte du tout : retirer la branche de `LcdTextFor` suffit, et le chemin existant « texte vide : écran inchangé » de `ScreenFor` fait le reste. Une condition `timer_tick` en tête de `ScreenFor` a été écrite d'abord, puis retirée : la mutation « condition supprimée » ne cassait aucun test, c'était un mutant équivalent, donc du code mort. Écarté : la garder « pour l'intention » (le nom des tests et ce paragraphe la portent).
- **Suppression du texte « N s »** : `LcdTextForRemainingSeconds` est retirée avec la branche (code mort sinon). Le chrono à venir écrira son propre libellé avec l'horloge (US-FW-011 CA-7) ; `HubMessage::RemainingSeconds()` reste, le désérialiseur le teste et le recalage le lira.
- **Tests** : trois niveaux, comme #70 et #71. `test_screen_presenter` et `test_lcd_renderer` : un test paramétré armé ou non (présentateur : `remaining_seconds` à 25, à 0 ou absent ; `LcdRenderer` : 25, 5 et 0 s, `StrictMock<MockScreen>` donc `Display` jamais appelé). `test_connection` : trois tests de bout en bout avec le vrai `BuzzerBehavior` (MCQ armé par un vrai `question_choices` : zones dessinées une seule fois, puis le tick, puis un appui A envoie encore `answer` et un appui rouge rien ; SPEED armé par un vrai `question_open` : titre dessiné une seule fois, puis le tick, puis l'appui rouge envoie encore `buzz` et un appui A rien ; Inerte : rien n'est rendu, rien n'arme) et un test paramétré sur quatre formes de `remaining_seconds` inutilisable (absent, texte, décimal, `null`). `test_rendering` : `DisplayStateTest.TimerTickShouldDisplayTheRemainingSecondsOnScreen` est réécrit en `TimerTickWithRemainingSecondsShouldHaveNoTextToDisplay`.
- **Tests réécrits** : `TimerTickTest.ShowsTheRemainingSecondsOnScreen` (`test_lcd_renderer`, « 25 s », « 5 s », « 0 s » en plein écran) et `DisplayStateTest.TimerTickShouldDisplayTheRemainingSecondsOnScreen` (`test_rendering`), les deux seuls qui figeaient l'ancien rendu ; `test_dispatch`, `test_deserialization` et `test_connection` n'en dépendaient pas. `test_tappable_zones` garde un `TextScreen{"12 s"}`, simple texte quelconque, sans lien avec `timer_tick`.
- **Rouge avant le correctif** : 14 tests échouaient (`Display` appelé avec « 25 s », ou texte non vide) : 4 au présentateur (25 et 0 s, armé ou non), 6 à `LcdRenderer`, 3 de bout en bout (MCQ armé, SPEED armé, Inerte), 1 à `DisplayState`. Nés verts, donc mutés : le cas `remaining_seconds` absent au présentateur (2) et les quatre formes inutilisables de `test_connection` (la branche de texte n'existait que pour `HasRemainingSeconds()`).
- **Mutations** : 9 mutants, 9 tués (voir le handoff) : texte rétabli (M1), texte seulement armé (M2), seulement Inerte (M3), valeur inventée sans `remaining_seconds` (M4), cas 0 s (M5), un tick qui désarme au répartiteur (M6), un `LcdRenderer` qui appelle `Display` pour `ScreenUnchanged` (M7), texte rétabli avec un désérialiseur trop permissif (M8, texte et décimal) ou qui lit `null` comme 0 (M9).
- **Dettes** : « Titre de `question_open` remplacé par le premier `timer_tick` » est supprimée (soldée, US-FW-012 CA-4) ; le cas `timer_tick` de « Buzzer armé sans zone tactile à l'écran » est retiré (reste les propositions inexploitables) ; « Table de rendu §8.2 incomplète », « Chrono : ni horloge ni rafraîchissement hors message », « Écran de question » et « Écran de rapidité » sont ajustées (CA-8 et CA-4 tenus pour l'écran, le recalage du chrono reste à écrire avec CA-7 et CA-3).

**Conséquences** —
- Un `timer_tick` ne change plus jamais l'écran ni les zones : le joueur d'un MCQ armé garde ses zones actives, le joueur d'un SPEED garde le titre. Il ne voit aucun compte à rebours tant que le chrono n'existe pas (aucun écran ne le montrait avant le tick non plus).
- Le `feat` de CA-7 (US-FW-011) et de CA-3 (US-FW-012) portera le chrono et son recalage par `remaining_seconds` ; ce chemin aura besoin d'un état et d'une horloge, que `DisplayState` n'a pas (dette « Chrono : ni horloge ni rafraîchissement hors message »).
- Non constaté sur la dalle : le hub n'émet pas `timer_tick` (`DEBTS.md`), pas de smoke test dans cette session. `pio test -e native` et `pio run -e esp32` non exécutés ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.


## #73 — feat(rendering): keep the top bar visible on every screen

**Contexte** — US-FW-009 CA-3 et CA-7 (décision #52) : le bandeau du haut reste visible, même nom, sur chaque écran qui change (question, zones, évidence, bandeau de texte, zone choisie, feedback local d'un appui MCQ ou SPEED), dès l'init, et `GfxScreen` le dessine au-dessus de chaque modèle d'écran, le contenu occupant la dalle moins 60 px. Le code faisait le contraire : `ScreenPresenter::TopBarFor` rendait `Hidden()` pour tout autre message que `auth_success`, `ScreenLocalFeedback` passait toujours `Hidden()`, `GfxScreen` ne dessinait le bandeau qu'avec un `TextScreen`, « Hors jeu » et la coupure, `LcdRenderer` gardait le dernier nom dans `lastVisibleTopBar` (état à lui seul), et `TappableZonesScreen` découpait les zones tactiles sur toute la dalle. Aucun trou de CDC constaté sur un comportement observable : le nom (CA-1, repli), la liaison (CA-4), la hauteur (60 px, CA-6), la géométrie des zones (380 × 190 px, constat de US-FW-009) sont dits.

**Décision** (périmètre figé avec Olivier : CA-3 et CA-7 ; hors CA-2, CA-5, CA-6, CA-8, l'en-tête de question et le chrono, tout ce qui demande une horloge ; le bandeau visible est un état partagé entre `LcdRenderer` et `ScreenLocalFeedback`, dette « Deux instances de `DisplayState` ») —
- **Type de commit `feat`** : le comportement observable change (le bandeau et le nom restent à l'écran quand l'écran change, y compris sur les zones, l'évidence, « Trop tard », le feedback local).
- **Un bandeau partagé** : `VisibleTopBar` (`lib/rendering/VisibleTopBar.h`) retient le bandeau visible (`Current()`, `Set()`). `main.cpp` en construit un et le passe à `LcdRenderer` (qui l'écrit) et à `ScreenLocalFeedback` (qui le lit). Avant tout `auth_success` : le bandeau de l'init, nom vide, liaison « coupée ».
- **Le présentateur reste sans état** : `ScreenPresenter::TopBarFor(message, visibleTopBar)` rend `ForPlayer(username)` pour un `auth_success` (CA-1, liaison « liée ») et le bandeau visible tel quel pour tout autre message (même nom, même liaison). `LcdRenderer::Apply` l'enregistre avant de rendre ; un message qui laisse l'écran inchangé n'appelle toujours pas `Screen::Display`.
- **La perte de liaison est retenue** : `ShowLinkLost` met le bandeau partagé en liaison coupée (CA-4 : « coupée dès la perte, liée à l'`auth_success` suivant »), donc un écran qui change pendant la coupure la garde barrée. `lastVisibleTopBar` est supprimé.
- **Les zones tactiles suivent le dessin** : `TopBar::Height` (60 px, trait compris) est partagé entre `GfxScreen` (qui l'avait en constante privée) et `TappableZonesScreen`, qui construit son `ZoneGrid` à l'activation : `ZoneGrid(largeur, 60, hauteur − 60)` sous un bandeau visible, `ZoneGrid(largeur, 0, hauteur)` sinon. Aucun point du bandeau n'est tactile.
- **`GfxScreen::Display` dessine le bandeau sur tous les modèles** : un assistant `ClearAndDrawTopBar` (fond noir, bandeau s'il est visible, rend le haut de la place du contenu) sert les zones, la zone choisie, la zone en évidence et le bandeau de texte ; les zones passent à 400 × 210 px (380 × 190 utiles).
- **Hors périmètre, intacts** : le refus du login (`LoginOutcomeDisplay` passe encore `Hidden()`, US-FW-015 CA-9), la troncature du nom (CA-5), le nom du participant (CA-2), l'en-tête et le chrono, le débordement connu de 40 `¼` (10 px, constat reporté).

**Choix de Claude, à relire en PR** (le découpage n'est pas observable ; aucun ne vient du CDC) —
- **Un petit objet partagé plutôt qu'un état dans `DisplayState` ou `RetainingScreen`** : `VisibleTopBar` est un porteur de valeur de dix lignes, injecté par référence aux deux producteurs, qui rend le partage visible dans `main.cpp`. Écarté : porter le bandeau dans `DisplayState` (il faudrait d'abord partager l'instance, tout l'objet de la dette, pour un seul champ) ; le porter dans `RetainingScreen` (il retient déjà « le dernier écran », mais les producteurs doivent *produire* le bandeau avant `Display` : le présentateur le choisit et l'enregistre, le décorateur le verrait trop tard pour le feedback local) ; un constructeur qui crée l'objet par défaut (le partage serait implicite, deux instances se perdraient sans erreur de compilation).
- **L'état initial est celui de l'init (liaison coupée), pas « liée »** : l'ancien `lastVisibleTopBar` valait `ForPlayer("")` (liée). CA-4 dit « coupée dès la mise sous tension, liée à l'`auth_success` » : le bandeau d'avant tout `auth_success` est donc `TopBarForInit()`, relié par un test (`TheTopBarBeforeAnyAuthSuccessIsTheInitTopBar`). Non observable en jeu : le hub envoie `auth_success` en premier ; seuls les tests de `LcdRenderer` qui rendent un message sans `auth_success` l'attendent.
- **`ShowOutOfGame` ne retient pas la coupure** : « Hors jeu » est terminal (US-FW-015 CA-8), aucun écran n'est dessiné après ; il affiche le bandeau partagé en liaison coupée sans l'enregistrer (une ligne de moins, un mutant non tuable en moins). `ShowLinkLost`, lui, l'enregistre, parce qu'un appui ou un message peut suivre.
- **Bande de résultat inchangée à 120 px** : `HighlightZone` garde un quart de la hauteur de la **dalle** pour le texte, décalé sous le bandeau (y 60 à 180) ; les zones occupent le reste (800 × 300 px, 150 par rangée, 130 utiles : le chiffre du constat de US-FW-009 et de US-FW-013, « 380 × 130 »). Écarté : un quart de la place du contenu (105 px), qui changerait la bande sans que le CDC le dise. L'en-tête de 60 px de US-FW-013 CA-5 remplacera cette bande.
- **`TappableZonesScreen` garde `panelWidth` et `panelHeight`** au lieu d'un `ZoneGrid` membre : la grille dépend du bandeau de chaque affichage, recréée à l'activation (aucune allocation).
- **Tests** (cinq suites) : `test_screen_presenter` (`MessageKeepingTheTopBarTest`, ex-`MessageWithoutTopBarTest`, avec un bandeau coupé pour prouver la liaison gardée), `test_lcd_renderer` (`ChangingScreenKeepsTheTopBarTest` : onze écrans de quatre modèles après un `auth_success` nommé ; nom remplacé, nom vide, liaison coupée gardée, coupure partagée, message inchangé sans effet), `test_local_feedback` (nom et liaison lus, état initial, bandeau changé après construction), `test_connection` (`SharedTopBarRenderingTest` : le vrai câblage, `LcdRenderer` et `ScreenLocalFeedback` sur un même `VisibleTopBar`, feedback MCQ et SPEED et séquence d'écrans), `test_tappable_zones` (six tests : bandeau non tactile, zones dès la ligne 60, deux rangées de 210 px, deux colonnes de 400 px, liaison coupée, retour au plein écran). Les attentes `Display(TopBar::Hidden(), …)` de `test_lcd_renderer`, `test_local_feedback` et `test_connection` sont réécrites (bandeau de l'init avant tout `auth_success`, ou nom de l'`auth_success`) ; les deux constructeurs prennent un `VisibleTopBar` (quarante-quatre sites de test mis à jour mécaniquement).
- **Mutations** : 18 mutants, 18 tués (voir le handoff), dont les tests nés verts (zones dès la ligne 60, deux colonnes, retour au plein écran, message inchangé).

**Conséquences** —
- Le nom et la liaison restent à l'écran sur tout écran qui change ; le feedback local d'un appui les porte aussi. Les zones des propositions sont à 380 × 190 px utiles : 40 `¼` débordent de 10 px (constat reporté de US-FW-008 CA-9, inchangé). Sous l'en-tête de US-FW-011 CA-4, ce sera 380 × 160 px.
- `GfxScreen` n'est ni testé en natif ni compilé pour l'`esp32` ici ; contrôle de syntaxe contre les en-têtes de LovyanGFX (backend framebuffer Linux) seulement. Le dessin sous le bandeau (zones, zone choisie, évidence, bandeau de texte) est à constater sur la dalle : CA-7 « implémenté, non constaté ». `src/main.cpp` n'est lu que : deux lignes de câblage.
- Dette « Deux instances de `DisplayState` » : le bandeau n'en fait plus partie (soldé par `VisibleTopBar`) ; reste l'état de la question, de « a buzzé », des propositions retenues et de la minuterie. Dette « Bandeau du haut sur le seul écran « Connecté » » : renommée « Bandeau du haut : nom du participant, troncature, habillage et écran de refus » (reste CA-2, CA-5, le bandeau du refus, l'habillage). Une dette ajoutée : « `TouchZoneReader` : bords droit et bas inclus » (un pixel de recouvrement entre zones voisines, relevé en écrivant les essais aux limites).
- Les écrans à venir (D5, photo, son, chrono, classement) auront le bandeau par le même chemin : `TopBarFor` garde le bandeau visible quel que soit le type de message.
- Non constaté sur la dalle ; pas de smoke test dans cette session. `pio test -e native` et `pio run -e esp32` non exécutés ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.

## #74 — feat(rendering): draw dashes and curly quotation marks in texts

**Contexte** — US-FW-008 CA-12 (décision #51) : `–` (U+2013), `—` (U+2014), `“` (U+201C) et `”` (U+201D) n'avaient pas de glyphe. LovyanGFX 1.2.36 les dessinait comme un blanc de 7 px, alors que la mesure leur comptait la largeur d'un `?` (14 px à 30 px). Un titre ou une proposition qui les contient (« Paris — la capitale », « “Germinal” ») s'affichait avec un trou.

**Décision** (périmètre figé avec Olivier : CA-12 seul ; hors CA-10, le remplacement par `?` des codes sans glyphe, qui en dépend et vient à une session suivante) —
- **Type de commit `feat`** : le comportement observable change (un blanc de 7 px devient le signe, avec son avance).
- Les quatre codes rejoignent `EXTRA_CODES` de `scripts/generate-gfx-font.py`, dans l'ordre des codes (`Œ`, `œ`, `–`, `—`, `’`, `“`, `”`, `…`, `€`). Les trois polices (30, 38 et 48 px) sont régénérées avec le fichier épinglé de `src/fonts/README.md` (`Oswald-Regular.ttf`, SHA-256 `0d9980da…78ab826`, FreeType 2.13.2) : 233 glyphes (229 avant), 7 plages d'encodage (5 avant : U+2013-U+2014 et U+201C-U+201D se regroupent chacune en une plage). Bitmaps : 6 244, 9 647 et 15 530 octets (6 215, 9 600 et 15 448 avant). Les bitmaps et les métriques des 229 codes précédents sont inchangés ; la boîte d'encre de chaque police (33/7, 41/9 et 51/11 px au-dessus et au-dessous de la ligne de base) l'est aussi, donc le centrage vertical de LovyanGFX ne bouge pas.
- Avances (px, 30 / 38 / 48) : `–` 17 / 21 / 27, `—` 31 / 39 / 49, `“` 11 / 13 / 17, `”` 10 / 12 / 16, recoupées entre la table `hmtx` de la police (1000 unités par em) et le rendu FreeType monochrome.
- `scripts/extract-font-advances.py` régénère la copie de test de la plus petite police : quatre avances de plus, rien d'autre ne change. Seul le commentaire de l'en-tête généré est réécrit dans les deux scripts pour nommer les neuf codes.
- Un test : `TextLayoutRealFontTest.DashesAndCurlyQuotationMarksShouldBeMeasuredWithTheirRealWidth` (17, 31, 11 et 10 px à 30 px). Rouge d'abord pour la bonne raison (les quatre signes mesuraient 14 px, l'avance du `?`), vert après régénération.
- `src/fonts/README.md` : nombre de glyphes, plages et octets recalculés d'après le réel ; la ligne « hors Latin-1 » (qui disait que `Œ œ ’ … €` n'avaient pas de glyphe, périmée depuis la décision #11) dit désormais que tout code hors `EXTRA_CODES` est dessiné comme un blanc.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **`EXTRA_CODES` écrit une ligne par code, avec le signe en commentaire**, comme le dit CA-12 (« une ligne par code »), au lieu de la liste sur une seule ligne : la liste passe à neuf codes, dont quatre qu'on ne distingue pas à l'œil (`–` et `—`). Écarté : la garder sur une ligne.
- **Un seul test, quatre assertions**, sur le modèle du test des cinq autres glyphes hors Latin-1. Les valeurs attendues viennent de `hmtx` et de FreeType, pas du générateur : le test ne se confirme pas lui-même. Écarté : un test par signe (même ligne de code testée, quatre noms de plus).
- **Avance testée à 30 px seulement** : la fixture ne copie que la plus petite police (dette « Largeurs de test copiées de la police »). Les avances de 38 et 48 px sont recoupées à la main (ci-dessus) et par un décodage des en-têtes contre FreeType, sans test versionné. Écarté : étendre la fixture aux trois polices (hors CA-12, qui dit « à 30 px »).
- **Régénération déterministe, vérifiée** : deux passes de génération donnent des en-têtes identiques au bit près ; avant la modification, la régénération reproduisait déjà les trois en-têtes versionnés (le fichier épinglé et FreeType 2.13.2 donnent les mêmes pixels).
- **Mutation** : aucun test né vert (le seul est né rouge), mais la chaîne générateur, fixture et test est mutée : `EXTRA_CODES` privé de chacun des quatre codes (4 tués), `“` remplacé par `‘` (tué), indice de base des glyphes décalé (refusé par `extract-font-advances.py`, qui vérifie que les plages couvrent les glyphes : tué par l'outil, pas par le test), arrondi de l'avance vers le bas (**équivalent** : FreeType rend en mode monochrome des avances déjà entières, `advance.x % 64 = 0` pour les 233 codes des trois tailles). Fichiers restaurés, sha256 vérifié.
- **Pas de test natif du dessin** : `GfxScreen` n'est pas touché ; le dessin des quatre signes (position, épaisseur du tiret, crénelage de `“` et `”` à 30 px, 8 px de haut) se juge au smoke test, qui n'est pas dans cette session.

**Conséquences** —
- Dette « Codes sans glyphe : un blanc invisible à l'écran » : la part des quatre signes est soldée (réécrite sans eux) ; reste CA-10 (émojis, marques combinantes, espace fine insécable, codes < 0x20). `– — “ ”` ne deviendront pas des `?` quand CA-10 sera livré : c'est la raison de l'ordre des sessions.
- Dette « Largeurs de test copiées de la police » : la phrase qui annonçait quatre avances de plus est retirée (fait) ; le reste de la dette est inchangé. Dette « Polices en 1 bit » : complétée (le dessin des quatre signes n'a pas de smoke test).
- Statut de US-FW-008 : toujours « Partielle » (CA-10 non implémenté ; CA-9, CA-11 et CA-13 sans test) ; CA-12 : implémenté, avance testée, dessin non constaté. L'index des specs ne change pas.
- LovyanGFX non épinglée (dette « Dépendances flottantes ») : la lecture d'`EncodeRange` (`GFXfont::getGlyph`, `getDefaultMetric`) est celle du tag 1.2.36 de la décision #11 ; les en-têtes sont contrôlés en syntaxe et en `static_assert` (233 glyphes, 7 plages) contre LovyanGFX à `dd228d1` (backend framebuffer Linux, pas l'`esp32`). `pio test -e native` et `pio run -e esp32` non exécutés ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.

## #75 — fix(rendering): replace characters without a glyph with a question mark

**Contexte** — US-FW-008 CA-10 (décision #51) : un code que la police n'a pas (émoji, marque combinante d'un accent décomposé, espace fine insécable U+202F, tout caractère hors Latin-1 autre que `Œ œ – — ’ “ ” … €`) était mesuré comme un `?` (14 px à 30 px) mais dessiné par LovyanGFX 1.2.36 comme un blanc de 7 px, et un code < 0x20 n'était pas dessiné du tout. « Quel drapeau : 🇧🇷 ? » s'affichait avec un trou, et la coupe des lignes surestimait la largeur. CA-12 (décision #74) a livré `– — “ ”` : ils ne deviennent pas des `?`.

**Décision** (périmètre figé avec Olivier : CA-10 seul ; hors périmètre, CDC muet : octets UTF-8 invalides, U+007F, U+0080 à U+009F, U+00AD et normalisation NFC) —
- **Type de commit `fix`** : le comportement observable change (un blanc invisible devient un `?` visible).
- **Un filtre pur dans `lib/rendering/GlyphFilter.h`** (`GlyphFilter::ReplaceCodesWithoutGlyph`), appelé à l'entrée de `TextLayout::Compute`. Tout code est remplacé par **un** `?` (un drapeau, deux codes, donne `??` ; `e` + U+0301 donne « e? ») sauf : U+0020 à U+00FF (la plage Latin-1 du CDC, bornes comprises), les neuf codes de `EXTRA_CODES` de `scripts/generate-gfx-font.py` (`Œ œ – — ’ “ ” … €`) et `\n` ; les autres codes < 0x20 (`\r`, tabulation) sont retirés.
- **Pourquoi à l'entrée de `Compute`** : `GfxScreen::DrawTextIn` dessine les lignes que `Compute` rend et rien d'autre, donc la mesure (choix de la taille, coupe) et le dessin voient le même texte, le même `?` de 14 px à 30 px. Aucun code de `src/` ne change. `Wrap` (public, utilisé par les tests de coupe) n'est pas filtré : seul `Compute` est le point d'entrée du dessin.
- **La liste des codes dessinés vit dans `GlyphFilter`**, copie à la main des neuf codes de `EXTRA_CODES` (un `switch` commenté code par code) : rien ne détecte une police qui gagnerait un code sans le filtre (dette « Largeurs de test copiées de la police », même famille).
- **Tests** : `test_glyph_filter` (nouvelle suite, 12 tests : émoji, drapeau, U+0301, U+202F, codes de contrôle, Latin-1 gardé, première borne, voisins des neuf signes, plage Latin-1 sans glyphe utile gardée) et trois tests dans `test_text_layout` (`?` de 14 px avec les largeurs réelles d'Oswald 30 px, `\r` et tabulation sans ligne, un drapeau qui tient pile en « ?? »). Quatre tests du filtre (émoji, signes gardés, les deux des codes de contrôle) et les trois du layout sont nés rouges ; les huit autres du filtre sont nés verts (le premier code avait remplacé tout ce qui dépasse 0xFF) et ont été mutés : 33 mutants, tous tués (voir le handoff).

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Filtre dans `lib/` et appel dans `Compute`, pas dans `ScreenPresenter` ni dans `GfxScreen`** : un seul point pour tous les textes mis en page, testé en natif ; dans `ScreenPresenter` il aurait fallu le répéter pour chaque écran, dans `GfxScreen::DrawTextIn` il n'aurait pas été testable en natif.
- **Les codes < 0x20 sont retirés, pas remplacés** (CA-10 le dit) ; `\r` d'un `\r\n` disparaît donc sans laisser de ligne vide.
- **Un code = un `?`, jamais d'agrégat** : un émoji composé donne un `?` par code (CA-10 : « un drapeau, deux codes, donne deux `?` »).
- **Octets invalides** : le filtre s'appuie sur `Utf8::ContinuationCount` et `Utf8::CodePoints` sans les valider ; un octet isolé est gardé, une séquence tronquée ou fausse est décodée telle quelle. Aucune assertion sur ce comportement (non décidé), mais un contrôle jetable hors dépôt (2 millions de chaînes aléatoires de 0 à 7 octets, ASan et UBSan) ne trouve aucun plantage. Écarté : remplacer chaque octet invalide par `?` (décision du CDC, pas de la session).
- **Plage Latin-1 gardée telle quelle** : U+007F, U+0080 à U+009F et U+00AD ne sont ni remplacés ni retirés (le CDC dit que la plage est dessinée) ; le générateur de polices leur donne le glyphe de `?`, ce qui s'accorde avec CA-10 pour les contrôles. Un test les fige (`CodesInsideLatin1WithoutAUsefulGlyphShouldBeKeptAsTheyAre`) : à changer avec la règle, si le CDC en fixe une autre.
- **Le nom du bandeau du haut n'est pas filtré** : `GfxScreen::DrawTopBar` le dessine par `drawString` sans `TextLayout` (en une ligne, sans mise en page). Il est dans le périmètre de la US (« nom du joueur ») mais hors de l'emplacement choisi ; sans effet aujourd'hui (comptes `quiz_buzzer_NN`). Consigné en dette, avec la troncature du bandeau (US-FW-009 CA-5). Écarté : filtrer aussi dans `DrawTopBar` (code d'adaptateur non testable en natif, hors du périmètre décidé).

**Conséquences** —
- Dette « Codes sans glyphe : un blanc invisible à l'écran » : soldée (supprimée). Remplacée par « Remplacement des codes sans glyphe : trous du CDC et texte hors filtre » : octets invalides, U+007F à U+009F et U+00AD, NFC, nom du bandeau du haut, dessin du `?` non constaté.
- Statut de US-FW-008 : toujours « Partielle » (CA-9, CA-11 et CA-13 sans test natif) ; CA-10 : implémenté, testé en natif, dessin non constaté sur la dalle (smoke test à jouer). L'index des specs ne change pas.
- `src/fonts/README.md` et US-FW-019 (« Nom de quiz hors police ») : phrases mises à jour (un `?` pour tout texte mis en page par `TextLayout`).
- LovyanGFX non épinglée (dette « Dépendances flottantes ») : sans effet ici, aucun code de `src/` n'est touché. `pio test -e native` et `pio run -e esp32` non exécutés (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.

## #76 — test(rendering): pin the room of 40-character choices and the line spacing of the three fonts

**Contexte** — US-FW-008 CA-8 (le descendant d'une ligne laisse de la place à l'accent de la suivante) n'était figé qu'à 30 px, et CA-9 (une proposition ou une réponse de 40 caractères, préfixée « A : », dans une zone) ne l'était pas du tout : des sondes jetables de la session du 2026-11-22. La fixture `test/fixtures/OswaldRegular30Advances.h` ne copiait que la plus petite police (dette « Largeurs de test copiées de la police »).

**Décision** (type `test` : aucun code de `lib/` ni de `src/` modifié ; comportement observable inchangé) —
- **Fixtures** : `scripts/extract-font-advances.py` régénère `OswaldRegular38Advances.h` et `OswaldRegular48Advances.h` depuis `src/fonts/OswaldRegular38.h` et `OswaldRegular48.h` (même format et mêmes noms de tableaux, préfixés par la police) ; la fixture de 30 px, régénérée au passage, est identique au bit près. Un en-tête par police, pas un seul en-tête à trois tableaux. `src/fonts/README.md` régénère les trois.
- **Tests de CA-8** (`test_text_layout`, 2) : à 38 px, pas de 50 px et dégagement de 2 px ; à 48 px, pas de 64 px et dégagement de 4 px (`LineHeightShouldLeaveRoomBetweenADescenderAndTheAccentOfTheNextLineAt38Pixels` et `…At48Pixels`). Mesure : 1, 2 et 4 px à 30, 38 et 48 px, ce que le spec disait d'après `DEBTS.md` ; figés en égalité (le spec dit « au moins 1 px » à 30 px, le test de 30 px reste en `EXPECT_GE`).
- **Tests de CA-9** (`test_text_layout`, 8) avec les trois polices réelles (tailles 0, 1 et 2 = 48, 38 et 30 px, comme `GfxScreen`) : 40 `W`, 40 `¼` et 40 `—` préfixés « A : » dans 380 × 220, 380 × 190 et 380 × 160. Résultats mesurés, **tous conformes au spec** : 40 `W` : 4 lignes (« A : » seul, puis 17, 17 et 6 `W`), 160 px, dans les trois zones, pile dans 380 × 160 ; 40 `¼` : 5 lignes, 200 px, dans 380 × 220 ; 40 `¼` dépassent de 10 px 380 × 190 et de 40 px 380 × 160. Les trois tests des débordements sont dans une suite à part, `TextLayoutPinnedFindingTest` : ils **figent un constat reporté** (rien n'est corrigé).

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Hauteurs données à `TextLayout`, pas aux zones** : les « 380 × 220 », « 380 × 190 » et « 380 × 160 » du spec sont les zones de `ZoneGrid` (400 × 240, 400 × 210 et 400 × 180) **moins la marge de 10 px** que `GfxScreen::DrawTextIn` retire de chaque côté avant d'appeler `TextLayout`. Lu dans `ZoneGrid.h` et `GfxScreen.h`, d'où les chiffres du test ; la soustraction elle-même est dans l'adaptateur, donc hors de portée d'un test natif (dette « Texte : preuves manquantes »).
- **« A : » + 40 caractères, soit 44 caractères** : la borne du hub porte sur la proposition, le préfixe vient en plus (c'est ce que le spec mesure). Le préfixe reste seul sur sa ligne dans les trois cas (le mot de 40 glyphes est coupé à la lettre) ; il est donc indifférent à son propre avance : un mutant sur l'avance de `A` ou de `:` est équivalent.
- **Assertions exactes** (lignes, largeur de la plus large ligne, hauteur) et non « ça tient » : « ça tient » laisse passer une avance de `W` à 23 px au lieu de 22. Écarté : ne tester que la hauteur.
- **Un cas de plus que le brief, 40 `—`** : la mesure des fixtures montre que l'em dash (ajouté par la décision #74) est le glyphe le plus large des trois polices (31, 39 et 49 px), plus large que `¼` (28, 36 et 45 px) que le spec donnait pour le plus large. Le résultat ne change pas (12 tirets par ligne, 5 lignes, 200 px) ; le spec et la dette le consignent. Écarté : ne pas en parler, le « pire cas » du spec étant alors faux.
- **Helper de test** : `RealFont` (gabarit sur les tableaux de la fixture) remplace le corps de `SmallestRealFont`, qui le réutilise ; `ThreeRealFonts` ajoute les trois polices dans l'ordre de `GfxScreen`. Les 65 tests existants du fichier restent verts sans changement d'attente. Écarté : copier le corps trois fois.
- **Avance de `– — “ ”` à 38 et 48 px non assertée** : hors CA-8 et CA-9 (CA-12 dit « à 30 px »). La fixture existe maintenant, un test serait trivial : session suivante possible.
- **Mutation** : les 10 tests sont nés verts (ils figent un comportement existant) ; 35 mutants, 32 tués et 3 équivalents expliqués dans le handoff (fixtures, `QuizLineSpacingPercent`, `TextLayout`, `ProportionalTextMeasurer`, `FontMetrics`, `GlyphFilter`, helper de test) ; fichiers restaurés, sha256 vérifié. Les mutants de `Compute` (`<=` en `<`, plus grande taille sautée) et de `Fits` (`<=` en `<`) ne sont tués que par des tests existants, pas par les nouveaux : la plus petite taille n'est jamais jugée par `Compute`, et aucune largeur des cas de CA-9 ne tombe pile sur 380 px.

**Conséquences** —
- Dette « Texte : preuves manquantes » : CA-8 et CA-9 retirés ; restent `GfxScreen::DrawTextIn` et les polices (smoke test), la marge non reliée à `ZoneGrid`, et les débordements de CA-9 comme constats reportés. Dette « Largeurs de test copiées de la police » : trois copies au lieu d'une.
- Statut de US-FW-008 : toujours « Partielle » (CA-11 et CA-13 sans test natif) ; CA-1 à CA-10 tenus en natif, CA-12 : avance testée à 30 px seulement. L'index des specs ne change pas.
- Pas de smoke test (type `test`). `pio test -e native` et `pio run -e esp32` non exécutés ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.

## #77 — feat(token): renew the session with a fresh token when the hub announces its expiry

**Contexte** — La décision #50 a spécifié US-FW-007 (CA-1 à CA-7) sur la lecture du code : à `token_expiring_soon`, `TokenSessionMessageSender::SendAuthRefresh` renvoyait le **dernier token** (même `exp`, donc une boucle de `token_expiring_soon` côté hub, US-021 CA-1 et CA-11), et l'`auth_success` de réponse était rendu comme une connexion (« Connecté », bandeau : la question en cours aurait été remplacée, mode armé conservé). CA-5 et CA-7 étaient implémentés sans test. Le hub (`quiz-live-server` à `2050a2d`, relu le 2026-11-25) ne contient toujours aucune occurrence de `token_expiring_soon`, `token_expired` ni `auth_refresh` : le chemin reste mort de bout en bout.

**Décision** (cadrage validé par Olivier ; choix du temps : preuve en tests natifs, ni smoke test, ni modification du hub ou de `fake-hub.ps1`) —
- **CA-2** : `SendAuthRefresh` demande un login frais (`TokenFetcher`) et n'envoie `auth_refresh` qu'avec le token obtenu, jamais l'ancien.
- **CA-3** : échec du login (`Failed` : réseau, `400`, `429`, `5xx`) ou `200` sans token : aucun `Write`, aucune relance.
- **CA-4** : `401` : aucun `Write`, et `LoginRefusalListener` n'est **pas** prévenu (contrairement à `SendAuth`) : rien ne s'arrête.
- **CA-6** : `ConnectionEventHandler` compte les `auth_refresh` envoyés dont l'`auth_success` n'est pas revenu ; un `auth_success` reçu avec un compte non nul le décrémente, remet le compteur d'élimination à 0 (`ReconnectionPolicy::OnAuthSuccess`) et s'arrête là : ni rendu, ni `OnLinkEstablished`, ni aiguillage.
- **CA-5 et CA-7** : testés, sans changement de code ; nés verts, mutés (voir le handoff).
- **Statut de US-FW-007** : « Implémentée » dans l'index (CA-1 à CA-7 tenus en natif), avec le chemin mort de bout en bout consigné au spec et dans la dette « `auth_refresh` sur `token_expiring_soon` : chemin mort ».

**Choix de l'agent, à relire en PR** (aucun ne vient du CDC ; les trois premiers sont observables dans un cas limite, les suivants non) —
- **Un compteur, pas un drapeau**, pour « `auth_refresh` en attente » : CA-5 envoie un `auth_refresh` par message d'une rafale, donc le hub répondra autant de fois ; un drapeau afficherait la deuxième réponse. Le spec dit « un renouvellement par message » (CA-5) et « l'`auth_success` qui répond à un `auth_refresh` » (CA-6) sans les croiser : c'est leur conjonction, pas un silence. Écarté : un drapeau (plus simple, faux en rafale).
- **Le compteur ne monte que si l'`auth_refresh` est parti** (`SendAuthRefresh` retourne un booléen, vrai si le `Write` a eu lieu) : un login échoué ou refusé n'attend aucune réponse, l'`auth_success` suivant est donc rendu. Écarté : un compteur incrémenté à chaque `token_expiring_soon` (il silencierait un `auth_success` de reconnexion).
- **Remis à 0 à `OnConnectionEstablished`** : la réponse à un `auth_refresh` d'une connexion fermée ne viendra jamais ; sans cela, l'`auth_success` suivant l'ouverture d'une nouvelle connexion (D4, US-FW-019 CA-1) resterait muet (CA-6 : « seul l'`auth_success` suivant une ouverture s'affiche »). Pas remis à 0 à `OnConnectionLost` : l'ouverture suivante le fait toujours, un seul endroit. Limite : un hub qui répondrait à `auth_refresh` par autre chose qu'un `auth_success` laisserait le compteur à 1 jusqu'à la prochaine ouverture, et le prochain `auth_success` de la connexion serait silencieux (consigné en dette).
- **Le token du renouvellement devient le dernier token connu** (repli de `auth` quand son login échoue, US-FW-005 CA-9) : comme `SendAuth`, il est plus récent que celui de l'ouverture. Non exigé par un CA ; un test le fige (`SendsAuthCarryingTheRenewedTokenWhenTheFetchFailsAfterARenewal`). Écarté : ne rien retenir (le repli renverrait un token plus ancien, donc plus près de son `exp`).
- **L'`auth_success` de réponse ne passe pas par `OnLinkEstablished`** : le spec dit « c'est tout » après la remise à 0 ; la méthode ne fait que lever la coupure de liaison, impossible ici (l'ouverture a remis le compteur à 0, une coupure précède une ouverture).
- **L'état vit dans `ConnectionEventHandler`, pas dans `TokenSessionMessageSender`** : c'est lui qui voit les messages reçus et décide du rendu ; l'émetteur reste sans état de réponse. Conséquence : `SessionMessageSender::SendAuthRefresh()` passe de `void` à `bool` (interface et mock). Écarté : un second port « `AuthRefreshTracker` » (YAGNI), ou un état dans l'émetteur interrogé par le gestionnaire (couplage dans l'autre sens).
- **Pas de factorisation `SendAuth` / `SendAuthRefresh`** : les deux appellent `Fetch()` et retiennent le token, mais leurs replis diffèrent (`auth` retombe sur le dernier token, le renouvellement n'envoie rien et `401` n'arrête pas le même chemin) ; une fonction commune demanderait des drapeaux. Refactor possible, non fait : trois lignes dupliquées.
- **Tests de `lib/` seulement ; `src/` inchangé** : `main.cpp` passe déjà `tokenSessionMessageSender` au gestionnaire. Le build `esp32` n'est donc pas indispensable à cette session, mais il n'a pas été exécuté (PlatformIO absent) ; seul le changement de signature de `SendAuthRefresh` touche une classe que `main.cpp` instancie, et `TokenSessionMessageSender` la redéfinit avec `override`.
- **Mutant survivant équivalent** (M19) : retirer le test du statut (`fresh.status != Success`) de `SendAuthRefresh` ne change aucun test, car `HttpTokenFetcher` ne renvoie un token non vide qu'avec `Success`. Un test avec `Failed` et un token non vide serait spéculatif : l'état n'existe pas. Le test du token vide est gardé (tué).
- **Nommage** : `pendingAuthRefreshReplies`, `AnAuthSuccess()` (matcher de test) ; le test qui figeait l'ancien token est renommé (`SendsAuthRefreshCarryingAFreshlyFetchedTokenNeverTheOldOne`), la référence de US-FW-004 CA-9 suit.

**Conséquences** —
- Dette « Renouvellement du token : preuves manquantes » soldée (supprimée) ; « `auth_refresh` sur `token_expiring_soon` : chemin mort » réécrite (le firmware est prêt, le hub et le bout en bout restent) ; « Un `POST /api/v1/token` synchrone à chaque connexion » : le renouvellement sert maintenant le même `POST` bloquant, dans le callback de réception, une fois par message d'une rafale.
- Spec US-FW-007 : statuts et preuves des CA-1 à CA-7, « Écart de preuve » réécrit ; index : « Implémentée ». US-FW-004 CA-9 : nom du test renommé.
- Quand le hub implémentera US-021, le smoke test d'intégration (rafale, login en échec puis refusé, `token_expired` puis `4002`) reste à faire, avec une touche de `fake-hub.ps1` pour les trois messages.
- 23 tests de plus (760 → 783) : `test_session` 9 → 14, `test_connection` 102 → 120. `pio test -e native` et `pio run -e esp32` non exécutés ici (suites compilées à la main, voir le handoff) ; la CI de la PR fait foi.

## #78 — docs(specs): frame the token login without blocking the receive loop

**Contexte** — Le login `POST /api/v1/token` est un appel bloquant (`ArduinoHttpPoster`, délai du framework non vérifié) : il gèle `client.loop()` dans le callback de connexion (login frais avant `auth`, US-FW-005 CA-9, décision #48) et dans le callback de réception (renouvellement, US-FW-007 CA-2, CA-5, décision #77). Le spec décrivait ce blocage comme un fait (US-FW-005 CA-8 et notes, US-FW-007 note « `POST` bloquant du renouvellement »), sans cible. La dette « Un `POST /api/v1/token` synchrone à chaque connexion » ne disait pas ce qu'on voulait à la place. Session de cadrage seule : aucun code, aucun test.

**Décision** (cadrage validé par Olivier, 2026-11-25) —
- **Périmètre** : seuls les `POST` du token « en jeu » deviennent non bloquants : le login à l'ouverture du WebSocket (US-FW-005 CA-9) et le renouvellement (US-FW-007 CA-2). Le login de `setup()` reste bloquant (init statique, décision #53 ; US-FW-005 CA-1, CA-2, CA-4, CA-11 inchangés). La photo (US-FW-020, décision #63) reste hors périmètre : sa dette demeure.
- **Délai** : 5 s au plus pour un `POST` du token en jeu. Au-delà, c'est un échec, avec les règles existantes : au login d'ouverture, `auth` part avec le dernier token connu (US-FW-005 CA-9) ; au renouvellement, aucun `auth_refresh` (US-FW-007 CA-3).
- **Un seul login de renouvellement à la fois** : un `token_expiring_soon` reçu pendant qu'un login de renouvellement est en vol est ignoré (le login en cours rend déjà un token frais). Cela **modifie** US-FW-007 CA-5 : « un renouvellement par message » devient « un renouvellement par login terminé » (CA-5, CA-8).
- **Résultat tardif** : un login en vol qui aboutit après la fermeture de la connexion qui l'a demandé n'envoie rien, ni `auth` ni `auth_refresh` ; le token frais est conservé comme dernier token connu (US-FW-005 CA-9, US-FW-007 CA-9).
- **Appui pendant le login d'une reconnexion, avant `auth`, en mode armé** : même règle que la coupure (décision #49, « Mode armé pendant la coupure » : constat reporté, ni CA ni code, dette conservée). Au premier démarrage, l'Inerte ignore l'appui (US-FW-005 CA-11) : rien à changer.
- **Login frais à chaque ouverture** : reste la règle (US-FW-005 CA-9, décision #48 inchangée). « Ne redemander que près de l'expiration (`expires_in`) » reste une piste de la dette, non traitée ici.

**Choix de Claude, à relire en PR** (hors des décisions ci-dessus) —
- **Trois CA pour la décision 3 et la décision 4 côté renouvellement** : CA-5 (la rafale : un renouvellement par login terminé), CA-8 (un message reçu pendant un login de renouvellement en vol est ignoré), CA-9 (résultat après la fermeture). CA-5 et CA-8 se recouvrent en partie : CA-5 est le constat observable d'une rafale, CA-8 la règle unitaire. Écarté : tout mettre dans CA-5 (un CA, deux comportements). La décision 4 côté login d'ouverture est dans US-FW-005 CA-9, pas dans un CA propre : le CA existe déjà.
- **Le non-blocage est décrit par son effet observable** (`client.loop()` continue de tourner : pings, messages du hub), sans nommer de mécanisme (tâche, machine à états, port) : le choix est celui de la session de code.
- **CA-3 de US-FW-007 et CA-1 complétés** : le délai de 5 s dépassé est un échec de CA-3 ; CA-1 renvoie à CA-8 (« sauf si un login de renouvellement est déjà en vol »). Aucune valeur ni règle nouvelle.
- **Statut de US-FW-007 : « Implémentée » devient « Partielle »** (spec et index `docs/specs/README.md`) : CA-5 décrit un comportement que le code n'a pas, CA-8 et CA-9 n'existent pas. Il redeviendra « Implémentée » quand le code aura suivi.
- **Numéro** : #78, le dernier numéro du journal étant #77 (le brief annonçait #74 comme dernier connu).
- **Le titre de la dette est conservé** (« Un `POST /api/v1/token` synchrone à chaque connexion ») : il est cité par les specs US-FW-005, US-FW-007, US-FW-020 et des décisions ; la dette est réécrite en « cadré / reste ».
- **Statut « Non implémenté : écart de code » sans nom de test** : aucun test n'existe pour les comportements cadrés ; les tests cités de CA-2, CA-3, CA-5 sont conservés avec la mention de ce qu'ils prouvent encore (le contenu envoyé) et de ce qui changera (CA-5).
- **Points ouverts non tranchés, consignés aux specs** : une nouvelle connexion ouverte pendant qu'un login est en vol ; un `token_expiring_soon` pendant le login d'ouverture ; un `401` reçu après la fermeture ; un login qui se termine alors que le buzzer est Éliminé ; ce que mesurent les 5 s (connexion, lecture, ou les deux) ; la justification « rafale » du compteur de US-FW-007 CA-6.

**Alternatives écartées** (options refusées pendant l'interview) —
- **Périmètre** : rendre aussi le login de `setup()` non bloquant (rouvrirait la décision #53 et US-FW-005 CA-1, CA-2, CA-11) ; un port HTTP commun au login et à la photo (cadrerait US-FW-020, hors de cette session).
- **Délai** : 10 s ; aucun délai fixé (non testable).
- **Rafale** : un renouvellement par message, mis en file ; un login de suivi regroupé.
- **Réponse tardive** : jeter entièrement le résultat (le token frais serait perdu) ; l'envoyer sur la connexion courante.
- **Appui pendant le login d'une reconnexion** : l'ignorer tant que `auth` n'est pas parti ; le retenir puis l'envoyer après `auth_success`.
- **Login frais** : ne redemander que près de l'expiration (`expires_in`).

**Conséquences** —
- Écarts de code : US-FW-005 CA-8 (délai de 5 s du login en jeu) et CA-9 (non-blocage, délai, résultat après fermeture) ; US-FW-007 CA-2 (non-blocage, délai), CA-3 (délai), CA-5 (un par login terminé, remplace un par message), CA-8, CA-9. Tests à adapter : `ABurstOfTokenExpiringSoonTriggersOneAuthRefreshPerMessage` et `ConnectionEventHandlerRenewalSessionTest.ABurstOfTokenExpiringSoonRenewsTheSessionOncePerMessageWithEachFreshToken` décrivent l'ancien comportement ; les tests de `test_session` supposent un login synchrone ; le commentaire de `ConnectionEventHandler.h` sur la rafale change aussi.
- Dette « Un `POST /api/v1/token` synchrone à chaque connexion » réécrite : cadrée, pas soldée ; restent le code, le login de `setup()`, la photo, « ne redemander que près de l'expiration » et l'appui en mode armé (constat « Mode armé pendant la coupure »).
- Spec US-FW-007 : « Partielle » ; spec US-FW-005 : reste « Partielle », CA-8 et CA-9 en écart de code. Index mis à jour.
- Pas de smoke test, pas de code, pas de test (type `docs`) ; ni `pio test` ni `pio run` : la CI de la PR fait foi.

## #79 — docs(specs): settle the open points of the non-blocking token login

**Contexte** — La décision #78 a cadré un login du token non bloquant (délai de 5 s, un seul login de renouvellement à la fois, résultat tardif sans envoi) mais a consigné six points muets sans les trancher (US-FW-005 et US-FW-007, « Constats reportés »). Ils conditionnent le port du login et ses tests. Dernier numéro du journal relu avant d'écrire : #78, donc #79 (aucun écart). Session de cadrage seule : aucun code, aucun test.

**Décision** (cadrage validé par Olivier, 2026-11-25) —
1. **Les 5 s mesurent la durée totale du login**, de l'envoi du `POST` à la fin de lecture de la réponse (une seule borne). Raison : fidèle au « dure 5 s au plus » de US-FW-007 CA-2 ; pire cas 5 s, et non 10 s. (US-FW-005 CA-8 ; US-FW-007 CA-2, CA-3)
2. **Une nouvelle connexion s'ouvre pendant qu'un login est en vol** (ouverture ou renouvellement) : il est **abandonné** et un login frais le remplace. Au plus un login en vol, même à l'ouverture (cohérent avec US-FW-007 CA-8 et la décision #48). Un login déjà terminé avant la réouverture reste le dernier token connu (US-FW-007 CA-9). (US-FW-005 CA-12 ; US-FW-007 CA-9)
3. **Un login qui se termine par `401` après la fermeture de la connexion qui l'avait demandé** : résultat **ignoré**, rien ne s'arrête (cohérent avec US-FW-007 CA-9 et la décision 2). Le login de la connexion suivante recevra le `401` et arrêtera le buzzer par US-FW-006 CA-11, au prix d'un cycle de plus. US-FW-007 CA-4 (refus d'un renouvellement : rien ne s'arrête) reste vrai.
4. **Le buzzer devient Éliminé pendant qu'un login est en vol** : le login est **abandonné**, son résultat jeté, aucun token gardé ; rien n'est lu ni envoyé après l'élimination (silence total, US-FW-006 CA-9, CA-10).
5. **Un `token_expiring_soon` reçu pendant le login d'ouverture** (avant l'envoi de `auth`) est **ignoré** : US-FW-007 CA-8 vaut pour tout login en vol, d'ouverture ou de renouvellement (un seul login à la fois ; le login d'ouverture donne déjà un token frais).
6. **Le compteur `pendingAuthRefreshReplies` (US-FW-007 CA-6) est gardé**, comportement inchangé (tests de CA-6 intacts). Sa justification « rafale » est reformulée : « deux renouvellements successifs avant la première réponse » (un login se termine et envoie `auth_refresh`, puis un nouveau `token_expiring_soon` arrive avant l'`auth_success`).

**Choix de Claude, à relire en PR** (hors des six décisions ci-dessus ; aucun ne vient d'Olivier) —
- **Numérotation des CA** : US-FW-005 garde CA-8 et CA-9 (modifiés) et gagne **CA-12** (les cas limites du login d'ouverture : nouvelle connexion, `401` tardif, élimination, `token_expiring_soon`), sans renuméroter l'existant ; US-FW-007 modifie CA-2, CA-3, CA-6, CA-8 et CA-9 en place, sans CA nouveau (le brief laissait le choix). Écarté : tout mettre dans CA-9 de US-FW-005 (quatre comportements dans un CA déjà dense).
- **Un login abandonné par une nouvelle connexion ne garde aucun token** : la décision 2 dit « abandonné » sans dire ce que devient son résultat ; la décision 4 dit « aucun token gardé » pour l'élimination, et j'ai lu « abandonné » de la même façon. La règle de #78 (résultat tardif : token frais conservé) ne vaut donc que pour un login qui aboutit après la fermeture et **avant** toute réouverture, ce que la décision 2 (« un login déjà terminé avant la réouverture reste le dernier token connu ») confirme. Écarté : garder le token d'un login abandonné.
- **Le `401` ignoré de la décision 3 est écrit dans les deux specs** (US-FW-005 CA-12 pour le login d'ouverture, US-FW-007 CA-9 pour le renouvellement) : la décision 3 ne distingue pas les deux logins. Un `401` reçu alors que la connexion est encore ouverte garde la règle existante (US-FW-006 CA-11, mentionnée seulement en contraste, rien de changé).
- **Les 5 s sont recopiés avec la formule d'Olivier**, sans nommer de mécanisme ni dire si l'établissement de la connexion TCP qui précède l'envoi y entre : le brief ne le dit pas, c'est le choix de la session de code. Si cela doit être tranché, c'est un point à challenger.
- **US-FW-006 inchangé** : aucune référence croisée ne devient fausse (CA-9 et CA-10 n'évoquent aucun login en vol ; « plus de `POST /api/v1/token` » à l'élimination reste vrai, le login en vol étant abandonné ; CA-11 s'applique au login de la connexion suivante). Index `docs/specs/README.md` inchangé : US-FW-005 et US-FW-007 restent « Partielle ».
- **Statuts** : CA-8, CA-9 et CA-12 de US-FW-005, CA-2, CA-3, CA-5, CA-8 et CA-9 de US-FW-007 restent « Non implémenté : écart de code ». Aucun test nouveau ni preuve inventée : CA-12 n'a aucune preuve ; CA-6 de US-FW-007 garde ses statuts et ses tests (seule la justification du compteur change).
- **La décision #78 n'est pas réécrite** : son point « Un seul login de renouvellement à la fois » est étendu à « un seul login à la fois » par la décision 5, et son « résultat tardif » est précisé par les décisions 2 à 4. Le journal reste append-only ; ses « points ouverts non tranchés » sont soldés ici.

**Conséquences** —
- US-FW-005 : CA-8 (durée totale), CA-9 (précisé), **CA-12** (nouveau) ; la puce « Points ouverts du cadrage du 2026-11-25 » renvoie à cette décision. US-FW-007 : CA-2, CA-3, CA-6 (justification), CA-8, CA-9 ; même renvoi.
- Écarts de code (inchangés dans leur nature, plus précis) : login non bloquant, 5 s de durée totale, abandon par une nouvelle connexion ou l'élimination, `401` tardif ignoré, `token_expiring_soon` ignoré pendant le login d'ouverture. Tests à écrire ou adapter : ceux de rafale de US-FW-007 CA-5 (`ABurstOfTokenExpiringSoonTriggersOneAuthRefreshPerMessage`, `ConnectionEventHandlerRenewalSessionTest.ABurstOfTokenExpiringSoonRenewsTheSessionOncePerMessageWithEachFreshToken`) ; ceux de CA-6 restent. Le commentaire de `ConnectionEventHandler.h` sur la rafale change à la session de code.
- Dette « Un `POST /api/v1/token` synchrone à chaque connexion » : cadrage complété, plus de point ouvert ; reste le code.
- Hub toujours sans US-021 : rien de bout en bout. Pas de smoke test, pas de code, pas de test (type `docs`) ; ni `pio test` ni `pio run` : la CI de la PR fait foi.

## #80 — feat(token): log in without blocking the receive loop

**Contexte** — Les décisions #78 et #79 ont cadré le login du token « en jeu » non bloquant (US-FW-005 CA-8, CA-9, CA-12 ; US-FW-007 CA-2, CA-3, CA-5, CA-8, CA-9) sans le coder : `TokenSessionMessageSender` appelait `TokenFetcher::Fetch()` (un `POST` bloquant) dans le callback de connexion (`auth`) et dans le callback de réception (`auth_refresh`), `client.loop()` ne tournait pas pendant ce temps. Session de code : d'abord le login d'ouverture, puis le renouvellement. Dernier numéro du journal relu avant d'écrire : #79 (aucun écart). Hors périmètre, inchangés : le login de `setup()` (bloquant, `TokenAcquisition`), le `GET` de la photo (US-FW-020), « ne redemander un token que s'il approche de son expiration ».

**Décision** (cadrage figé par Olivier ; ce qui suit est la réalisation) —
- **Port `AsyncLogin`** (`lib/session/`) : `Start()` rend la main, `Poll()` rend le résultat une fois le login terminé, `Abandon()` le jette. Adaptateur `src/TaskAsyncLogin.cpp` : une tâche FreeRTOS par login exécute le `HttpTokenFetcher` existant (inchangé) et pose son résultat dans un état partagé (`LoginRun`, drapeau atomique) ; `Abandon()` lâche cet état.
- **`TokenSessionMessageSender`** (`lib/session/`) tient tout l'état du login : un seul login en vol, d'ouverture ou de renouvellement (CA-8, CA-12), la borne de 5 s (port `Clock`, `ArduinoClock` sur `millis()`, comparaison par différence non signée), « la connexion qui l'a demandé est-elle encore ouverte ». `PollLogin()`, appelé à chaque tour de `loop()`, recueille la fin : ouverture → `auth` (token frais, sinon dernier token connu), `401` → `LoginRefusalListener` ; renouvellement → `auth_refresh` seulement avec un token frais ; connexion fermée → rien n'est envoyé, `401` ignoré, token frais conservé comme dernier token connu ; nouvelle connexion ou élimination → `Abandon()`, aucun token gardé.
- **`ConnectionEventHandler`** : transmet `OnConnectionClosed()` (perte de la connexion) et `Abandon()` (élimination) à la session ; implémente `SessionPoller::PollSession()`, qui compte les `auth_refresh` partis (compteur de CA-6, comportement inchangé). Nouveau `SessionPollingNetworkLoop` : le tour de réseau (`client.loop()`) puis `PollSession()` ; `BuzzerLoop` est inchangé et `main.cpp` le câble.
- **Interface `SessionMessageSender`** : `SendAuth()` et `SendAuthRefresh()` (void) lancent le login ; `PollLogin()` (bool : un `auth_refresh` est parti), `OnConnectionClosed()`, `Abandon()`.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC ni d'Olivier, sauf le premier qui vient de #79) —
- **Un login abandonné par une nouvelle connexion a son résultat jeté**, comme à l'élimination : « Choix de Claude » de #79, repris tel quel à la demande d'Olivier. Test : `KeepsNoTokenFromTheLoginAbandonedByANewConnection` (résultat prêt, jamais lu).
- **Observable : un résultat prêt est pris même s'il est observé après 5 s.** `PollLogin()` interroge le port d'abord ; le délai ne s'applique qu'à un login **encore en vol** (à partir de 5 000 ms, borne comprise). Le CDC dit « au-delà de 5 s, c'est un échec » sans dire si c'est l'heure de fin ou l'heure d'observation. Raison : l'heure de fin n'est pas connue de `lib/`, et un tour long (un `connect()` bloque jusqu'à 5 s) ne doit pas jeter un token frais déjà reçu. Conséquence : le seuil est celui du premier tour qui voit le login non terminé à 5 000 ms ou plus. Écarté : tester le délai avant d'interroger le port (jette un résultat prêt) ; horodater la fin dans l'adaptateur (de la logique dans `src/`).
- **Observable : les 5 s courent du lancement** (`Start()` : création de la tâche, connexion TCP, `POST`, lecture), pas de « l'envoi du `POST` » au sens strict (#79 laisse ce point à la session de code). Une borne unique, côté logique ; le temps de création de la tâche et de connexion TCP y est compté, ce qui rend le pire cas plus court, jamais plus long.
- **Observable : le `POST` d'un login abandonné n'est pas interrompu sur le réseau** : `HTTPClient` bloquant ne s'annule pas depuis l'extérieur de la tâche. La tâche finit seule, son résultat est jeté (CA-12 : « résultat jeté »). Deux `POST` peuvent donc être en vol côté hub pendant quelques secondes ; consigné en dette. Écarté : annuler en fermant le socket depuis la boucle (état partagé avec la tâche, `WiFiClient` non thread-safe), ou une pile HTTP asynchrone (nouvelle dépendance, réécriture de `HttpPoster`).
- **Mécanisme : une tâche FreeRTOS autour de l'appel bloquant existant**, plutôt qu'un client HTTP non bloquant écrit à la main (machine à états sur `WiFiClient`, qui réécrirait `HttpTokenFetcher`/`ArduinoHttpPoster`, testés) ou une bibliothèque asynchrone. Pile de 8 192 octets (non mesurée), priorité 1, non épinglée à un cœur. Un échec de création de tâche est un login échoué (une branche dans `src/`, consignée en dette).
- **L'état « un seul login en vol » vit dans `TokenSessionMessageSender`**, pas dans le gestionnaire : le login d'ouverture et celui du renouvellement partagent la même case (CA-8). Le gestionnaire continue de transmettre **chaque** `token_expiring_soon` ; c'est la session qui ignore. Conséquence : le test de rafale du gestionnaire avec une session simulée est supprimé (il ne décrit plus rien d'observable) et remplacé par des tests avec la vraie session.
- **Écart avec la consigne « CA-6 et ses tests gardés tels quels »** : le comportement de CA-6 et les assertions de ses tests n'ont pas changé, mais l'interface a dû changer (un login asynchrone ne peut plus dire « envoyé » au moment de la demande, `SendAuthRefresh()` ne rend plus de booléen) : dans les sept tests de CA-6 du gestionnaire et dans le fixture `ConnectionEventHandlerRenewalRenderingTest`, **l'arrangement** a suivi (`ON_CALL(…PollLogin())` et un `handler.PollSession()` après chaque `token_expiring_soon`) ; les noms et les assertions n'ont pas bougé, et le fixture du gestionnaire passe d'une session simulée « naggy » à `NiceMock`. Écarté : garder `bool SendAuthRefresh()` (il ne serait vrai que dans les tests, code mort en production) ; un port « compteur de réponses » partagé (changerait tous les constructeurs du gestionnaire). À valider par Olivier : c'est un écart à une consigne, pas à un CA.
- **Un compteur CA-6 qui compte à l'envoi**, pas à la demande (comme #77) : `PollLogin()` rend vrai seulement quand `auth_refresh` est écrit ; un login échoué, refusé, dépassé, ou terminé sur une connexion fermée n'attend aucune réponse.
- **`OnConnectionClosed()` n'est transmis que si le réseau n'est pas arrêté** (le gestionnaire ignore déjà toute fermeture voulue, CA-11) ; `Abandon()` est appelé à l'élimination (`PropagateEliminationIfAny`), pas au refus d'un `401` (aucun login n'est alors en vol).
- **Une nouvelle connexion abandonne même un login déjà terminé mais pas encore recueilli** : son résultat, prêt mais jamais lu, est jeté (conforme à la décision 2 de #79 : « un login déjà terminé avant la réouverture » est un login recueilli ; l'écart de quelques ms entre la fin et le tour de `loop()` n'est pas distingué).
- **Nommage** : `AsyncLogin`, `SessionPoller`, `SessionPollingNetworkLoop`, `Clock`, `PollLogin`, `OnConnectionClosed`, `Abandon`, `TaskAsyncLogin`, `LoginRun` ; doubles de test `FakeAsyncLogin` et `FakeClock` (`test/mocks/LoginFakes.h`, à état, plus lisibles que des attentes gmock en séquence). Les noms de tests cités par les specs (`SendsAuthCarryingAFreshlyFetchedToken`, `…NeverTheOldOne`, etc.) sont conservés.
- **Statut de US-FW-007 : « Implémentée »** (spec et index), le chemin restant mort de bout en bout (US-021 du hub). US-FW-005 reste « Partielle ». **Dette renommée** : « Un `POST /api/v1/token` synchrone à chaque connexion » devient « Login du token : ce que le non-blocage ne couvre pas » (le titre n'était plus vrai) ; les renvois des specs US-FW-005 et US-FW-007 suivent, l'historique des décisions et des handoffs n'est pas réécrit.
- **Mutant survivant équivalent** : retirer le test du statut dans `hasFreshToken` (`result.status == Success && !token.empty()`) ne change aucun test, car `HttpTokenFetcher` ne rend un token non vide qu'avec `Success` (même raison que le M19 de #77). Un test avec `Failed` et un token non vide serait spéculatif.

**Alternatives écartées** — voir les « Écarté » ci-dessus ; en plus : un seul login « d'ouverture » regroupé avec celui de `setup()` (rouvrirait #48), un délai dans `ArduinoHttpPoster` (`setTimeout` de `HTTPClient` borne chaque lecture, pas la durée totale), horodatage de la fin dans la tâche.

**Conséquences** —
- Code : `lib/session/` (`AsyncLogin.h`, `SessionPoller.h`, `SessionPollingNetworkLoop.h`, `SessionMessageSender.h`, `TokenSessionMessageSender.h`), `lib/startup/Clock.h`, `lib/connection/ConnectionEventHandler.h` ; `src/` (`TaskAsyncLogin.*`, `ArduinoClock.*`, `main.cpp`).
- Tests : 783 → 826 (`test_session` 14 → 45, `test_connection` 120 → 132) ; 40 mutants, 39 tués (dont 3 seulement après l'ajout de tests : débordement du compteur avant la bascule, état non remis à zéro après `Abandon`, `PollLogin` sans garde), 1 équivalent. Suites compilées à la main (g++ 13, C++17, googletest et googlemock clonés hors dépôt) ; `pio test -e native` et `pio run -e esp32` **non exécutés** (registre PlatformIO bloqué) : la CI de la PR fait foi pour `native`, le build `esp32` n'a jamais été fait pour `src/TaskAsyncLogin.cpp`.
- Specs : US-FW-005 CA-8, CA-9, CA-12 et US-FW-007 CA-2, CA-3, CA-5, CA-8, CA-9 : « implémenté, testé en natif » ; « Écart de preuve » réécrits ; index : US-FW-007 « Implémentée ».
- Dette : renommée et réduite (voir ci-dessus) ; « Adaptateurs validés par smoke test seulement » prend note de la branche de `TaskAsyncLogin`.
- Smoke test à prévoir (non fait ici) : hub arrêté ou lent à l'ouverture (le buzzer continue de répondre aux pings, `auth` part au bout de 5 s avec le dernier token), puis, avec US-021, un renouvellement.

## #81 — feat(rendering): show the wait for the game master after auth_success

**Contexte** — La décision #62 (US-FW-019 CA-1) remplace l'écran « Connecté » de chaque `auth_success` qui suit l'ouverture d'une connexion par D4 : deux lignes de même taille, « En attente du maître du jeu » puis « La partie va bientôt commencer », sous le bandeau du haut portant l'`username`. Le code rendait encore « Connecté » seul (écart constaté sur la dalle au smoke test du 2026-11-25, O01), et quatre tests figeaient l'ancien texte. Session de code, un seul CA : US-FW-019 CA-1. Dernier numéro du journal relu avant d'écrire : #80 (aucun écart), donc #81. Hors périmètre, inchangés : `game_started` et D5, CA-2 à CA-5 de US-FW-019, le texte de `game_resumed` (« Partie en cours », US-FW-010 CA-4 et CA-5), le cadenas de l'écran de refus.

**Décision** —
- **Le texte de `auth_success` est celui de D4** : `DisplayState::LcdTextFor` rend « En attente du maître du jeu\nLa partie va bientôt commencer ». Le remplacement de l'écran, le bandeau avec l'`username`, les zones inactives, le mode inchangé, le silence vers le hub et vers le répartiteur, et l'`auth_success` de réponse à `auth_refresh` (écran inchangé, US-FW-007 CA-6) existaient déjà : le seul changement de `lib/` est ce texte.
- **Les quatre tests qui figeaient « Connecté » sont réécrits pour D4** (rouges d'abord pour la bonne raison : l'ancien texte), et renommés quand leur nom disait « Connecté » : `DisplayStateTest.AuthSuccessShouldDisplayTheWaitForTheGameMasterOnTwoLines`, `ScreenPresenterTest.AuthSuccessPresentsTheWaitForTheGameMasterOnTwoLines`, `LcdRendererTest.AuthSuccessMessageShowsTheWaitForTheGameMasterOnScreen` ; `ConnectionEventHandlerRenderingTest.AuthSuccessIsRenderedWithTheUsernameOfTheHubInTheTopBar` garde son nom (il reste vrai).
- **Deux tests nouveaux, nés verts, mutés** : `ConnectionEventHandlerRenderingTest.AuthSuccessThenGameResumedAreRenderedAsTwoDisplaysInOrderWithTheSameTopBar` (US-FW-010 CA-6 et US-FW-019 CA-1 : D4 puis « Partie en cours », deux `Display` dans l'ordre, même bandeau) et `TappableZonesScreenTest.TheWaitForTheGameMasterScreenOfAnAuthSuccessDeactivatesTheZones` (D4 sans zones tactiles).

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Les deux lignes sont un seul `TextScreen` séparé par `\n`**, comme l'écran d'init (US-FW-010 CA-1, décision #28) : le dessin respecte déjà les retours à la ligne (US-FW-019 CA-8) et donne une seule taille aux deux lignes. Écarté : un nouveau modèle d'écran à deux champs (YAGNI, le dessin devrait le visiter).
- **Nommage** : `DisplayState::LcdTextForWaitingForGameMaster()`, sur le modèle de `LcdTextForInit()`. Non observable.
- **Quatre tests réécrits en plus des quatre cités par l'US**, parce que leur attente dérive du texte de l'`auth_success` : `LcdRendererLinkLostTest.AnAuthSuccessAfterTheLossShowsALinkedTopBarAgain` (`test_lcd_renderer`), `ConnectionLostRenderingTest.EachCountedFailureRepaintsOnlyTheBannerWithTheNextAttemptAndTheThirdOneShowsTheOutOfGameScreen`, `…AnAuthSuccessDuringTheLossReplacesTheConnectionLostScreenWithTheLinkedTopBar` et `…TheQuestionIsNotRestoredByTheAuthSuccessAndTheNextLossDimsTheScreenOfTheAuthSuccess` (`test_connection`, l'écran atténué est celui de D4). Aucune assertion n'a changé hormis ce texte.
- **Le test des zones passe par `ScreenPresenter::ScreenFor`**, pas par un `TextScreen` écrit à la main : il échoue si le présenteur rend un `ZonesScreen` pour `auth_success`, ce que le test générique `ATextScreenDeactivatesTheZones` ne voit pas. Le comportement testé (CA-6 : hors périmètre) existait ; D4 reste sans zones, c'est ce que le test fige.
- **Le CDC §8.2 n'est pas modifié** : sa ligne `auth_success` dit encore « Connecté » puis « En attente d'une question ». Il est en lecture seule et la décision #62 et US-FW-010 CA-3, CA-4 l'ont corrigée ; la dette « Table de rendu §8.2 incomplète » le note. Les mentions de « Connecté » des US-FW-011, 016, 017 et 018 ne sont pas réécrites non plus (#62 : elles se lisent « D4 »).
- **Mutant survivant équivalent** : faire passer `auth_success` par `HubMessageDispatcher::Dispatch` ne change rien d'observable : le répartiteur ignore ce type (`Dispatch` ne connaît que cinq types), l'absence d'aiguillage est donc garantie par la structure, pas par un test ; un test avec un répartiteur simulé serait spéculatif.

**Alternatives écartées** — voir les « Écarté » ci-dessus ; en plus : laisser « Connecté » le temps de D5 (la décision #62 dit « pour tout `auth_success` »), un texte différent après une reconnexion (le CDC n'en distingue pas).

**Conséquences** —
- Code : `lib/rendering/DisplayState.h` seul. Tests : 826 → 828 (`test_connection` 132 → 133, `test_tappable_zones` 25 → 26), huit tests réécrits.
- Specs : US-FW-019 CA-1 « implémenté, testé en natif » (statut de l'US inchangé : « Partielle », CA-2 à CA-5 non implémentés), US-FW-010 CA-3, CA-4 (pour `auth_success` seulement) et CA-6 mis à jour ; index (README) à jour.
- Dettes : « Table de rendu §8.2 incomplète », « Écrans d'init et d'attente : preuves manquantes », « Attente du maître du jeu et présentation de la partie : preuves manquantes et tests à écrire » (et « contrat hub… »), « `TappableZonesScreen` : visiteur à repli générique », « Bandeau… » et mentions de « Connecté » tenues à jour du réel. D4 reste **non constaté sur la dalle** (le dessin de deux lignes sous le bandeau n'a jamais été vu) : smoke test à prévoir, `auth_success` seul avec `scripts/fake-hub.ps1` ; le faux hub n'a toujours pas de touche `game_started`.
- Vérifications : suites compilées à la main (g++ 13, C++17, googletest et ArduinoJson hors dépôt), 19 mutants. `pio test -e native` et `pio run -e esp32` non exécutés (registre PlatformIO bloqué) ; aucun fichier de `src/` ni `main.cpp` modifié : la CI de la PR fait foi pour `native`.

## #82 — feat(rendering): show the wait for a question after game_resumed

**Contexte** — Le CDC §8.2 (ligne `game_resumed`) donne la même mise en page que `auth_success` : « Partie en cours » puis « En attente d’une question » ; US-FW-010 CA-4 et CA-5 la reprennent (libellé de la seconde ligne proposé par la décision #28). Le code rendait « Partie en cours » seul, et deux tests figeaient ce texte court. Session de code, un seul CA : US-FW-010 CA-4, partie `game_resumed`. Dernier numéro du journal relu avant d'écrire : #81 (aucun écart), donc #82. Hors périmètre, inchangés : D4 et `auth_success`, CA-5 (champs `question_index`, `cumulative_score` et `status` ignorés) et CA-6 (enchaînement en deux rendus) dans leur comportement, tout dessin sur la dalle. Le hub n'émet pas `game_resumed` (US-019 du hub seulement) : le chemin se prouve par les tests natifs, sans émetteur de bout en bout (précédent : `feat(token)`, d'où le type `feat`, le firmware réagissant déjà à ce message en production).

**Décision** —
- **Le texte de `game_resumed` porte deux lignes** : `DisplayState::LcdTextFor` rend « Partie en cours\nEn attente d’une question », via `LcdTextForGameResumed()` (même convention que D4 et l'init : un seul `TextScreen`, retour à la ligne, une seule taille). Le bandeau gardé, les zones désactivées, le mode inchangé, le silence vers le hub, l'enchaînement `auth_success` puis `game_resumed` existaient déjà : le seul changement de `lib/` est ce texte. Ni `src/` ni `main.cpp` ne bougent.
- **Les deux tests qui figeaient le texte court sont réécrits** (rouges d'abord pour la bonne raison) : `DisplayStateTest.GameResumedShouldDisplayTheWaitForAQuestionOnTwoLines` (renommé : l'ancien nom disait « Partie en cours » seul) et l'attente de `ConnectionEventHandlerRenderingTest.AuthSuccessThenGameResumedAreRenderedAsTwoDisplaysInOrderWithTheSameTopBar` (nom inchangé, il reste vrai). Les autres suites étaient vertes après le premier vert : aucun autre test ne dérivait de ce texte.
- **Quatre tests nouveaux, nés verts, mutés** : `ScreenPresenterTest.GameResumedPresentsTheWaitForAQuestionOnTwoLines`, `ScreenPresenterTest.GameResumedPresentsTheWaitForAQuestionEvenWhenAQuestionIsArmed`, `LcdRendererTest.GameResumedMessageShowsTheWaitForAQuestionOnScreenUnderTheTopBarOfTheAuthSuccess`, `TappableZonesScreenTest.TheWaitForAQuestionScreenOfAGameResumedDeactivatesTheZones`.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Nommage** : `DisplayState::LcdTextForGameResumed()`, sur le modèle de `LcdTextForWaitingForGameMaster()`. Non observable. Écarté : laisser la chaîne en ligne dans `LcdTextFor` (D4 et l'init ont chacun leur méthode ; les deux lignes se lisent mieux nommées).
- **Le test « buzzer armé » du présenteur** n'est pas demandé par le brief : il est né du mutant « `game_resumed` laisse l'écran inchangé quand une question est armée », qui survivait. CA-5 dit que l'écran est remplacé et que le mode reste armé, sans zones ; le test fige la première moitié.
- **Le test des zones passe par `ScreenPresenter::ScreenFor`**, pas par un `TextScreen` écrit à la main (même raison que pour D4, décision #81).
- **Le bandeau gardé n'a pas de test nouveau côté présenteur** : `MessageKeepingTheTopBarTest` couvre déjà `game_resumed` (décision #73) ; côté `LcdRenderer`, le test nouveau pose le bandeau par un `auth_success` puis vérifie que `game_resumed` le reprend.
- **Mutant survivant, non équivalent, laissé en dette** : un `ConnectionEventHandler` qui traiterait `game_resumed` comme `auth_success` (appel de `OnLinkEstablished`, donc le mode repartirait) ne fait échouer aucun test : le « mode inchangé » de CA-5 n'est testé qu'au répartiteur (`KnownTypeWithoutEffectOnTheModeTest`). Comportement existant, hors du texte de CA-4 : pas élargi ici. Dette « Écrans d'init et d'attente : preuves manquantes » mise à jour.
- **Le CDC §8.2 n'est pas modifié** (lecture seule) : sa ligne `game_resumed` est déjà juste ; seule celle de `auth_success` est périmée (voir #81).

**Alternatives écartées** — un type `chore` (code dormant) : le firmware réagit déjà à `game_resumed` en production, le texte est visible dès que le hub l'émettra ; un nouveau modèle d'écran à deux champs (YAGNI, comme en #81) ; un texte différent de D4 pour la seconde ligne (le CDC dit « même mise en page que `auth_success` »).

**Conséquences** —
- Code : `lib/rendering/DisplayState.h` seul. Tests : 828 → 832 (`test_screen_presenter` 54 → 56, `test_lcd_renderer` 60 → 61, `test_tappable_zones` 26 → 27), deux tests réécrits.
- Specs : US-FW-010 CA-4 « implémenté, testé en natif » pour `auth_success` et `game_resumed`, CA-5 pour l'écran ; statut de l'US inchangé (« Partielle » : dessin jamais constaté, hub sans émetteur) ; index (README) à jour.
- Dettes : « Table de rendu §8.2 incomplète », « Écrans d'init et d'attente : preuves manquantes » (mutant survivant consigné) et « Attente du maître du jeu et présentation de la partie : preuves manquantes et tests à écrire » (même dessin à constater pour `game_resumed`) tenues à jour du réel. `game_resumed` **jamais constaté sur la dalle** (le hub ne l'émet pas : à constater avec `scripts/fake-hub.ps1` s'il l'émet, non vérifié).
- Vérifications : suites compilées à la main (g++, C++17, googletest et ArduinoJson hors dépôt), 23 mutants : 22 tués, 1 survivant (ci-dessus). `pio test -e native` et `pio run -e esp32` non exécutés (registre PlatformIO bloqué) ; aucun fichier de `src/` ni `main.cpp` modifié : la CI de la PR fait foi pour `native`.

## #83 — docs(specs): settle the space before the ellipsis of a truncated top bar name

**Contexte** — Le `feat(rendering): truncate a long name in the top bar` (US-FW-009 CA-5) s'est arrêté avant d'écrire du code : CA-5 dit que le nom est tronqué par « … » et tient dans la colonne de gauche, mais ne dit pas ce qui arrive quand la coupure tombe juste après une espace (« Jean-Baptiste Dupont-Martin » : « Jean-Baptiste… » ou « Jean-Baptiste … » ?). US-FW-008 CA-1, US-FW-017 CA-3, US-FW-018 CA-3, `DECISIONS.md` et `DEBTS.md` ne le disaient pas non plus. Dernier numéro du journal relu avant d'écrire : #82, donc #83 (aucun écart). Session de cadrage seule : aucun code, aucun test.

**Décision** (validée par Olivier, 2026-11-26) —
- **Quand la troncature du nom du bandeau tombe juste après une espace, l'espace est gardée** : le rendu est le plus long début du nom qui tient avec « … », espace comprise, puis « … ». « Jean-Baptiste Dupont-Martin », trop large, donne « Jean-Baptiste … » (et non « Jean-Baptiste… »).
- Raison donnée par Olivier : c'est le rendu de la maquette (`docs/mockups/mockup.css`, `text-overflow: ellipsis` sur `.who .name`) et la règle la plus simple, sans cas particulier.
- Écarté : retirer l'espace avant « … ».
- **Périmètre : le nom du bandeau du haut seulement** (US-FW-009 CA-5).

**Choix de Claude, à relire en PR** (aucun ne vient d'Olivier) —
- **Formulation du CA-5** : « le plus long début du nom qui tient avec « … » », reprise de la décision ; l'exemple est donné sous condition (« si « Jean-Baptiste » et l'espace tiennent avec « … » mais pas le « D » suivant ») car aucune largeur n'est mesurée ici ; je n'invente pas de pixels. La colonne « Preuve » reste « à écrire » et gagne « dont une coupure juste après une espace » ; le statut reste « Non implémenté ».
- **US-FW-017 CA-3 et US-FW-018 CA-3 ne sont pas modifiés** (hors périmètre) : ils disent « tronqué par « … » » sans préciser le cas de l'espace ; la maquette utilise aussi `text-overflow: ellipsis` pour les lignes du classement (`.row .nm`) et les marches du podium (`.pod .nm`), donc la même lecture est probable, mais **non décidée** : à trancher pour ces deux écrans avant leur `feat`.
- **En-tête de US-FW-009 et index (README) inchangés** : le statut « Partielle » et sa liste « restent non implémentés : … CA-5 (troncature) » restent vrais ; l'historique de l'en-tête rend compte des sessions de code, pas des décisions de cadrage seules.
- **Cas non tranchés, laissés** : un nom dont la partie qui tient n'a aucun caractère avec « … », et un nom qui commence par des espaces ; aucun n'est décidé par Olivier ni par le CDC.

**Alternatives écartées** — retirer l'espace avant « … » (un cas particulier de plus, et un écart avec la maquette).

**Conséquences** —
- US-FW-009 : CA-5 complété (une phrase et un cas de preuve) ; rien d'autre.
- `DEBTS.md` : la dette « Bandeau du haut : nom du participant, troncature, habillage et écran de refus » mentionne la règle ; elle reste ouverte (la troncature n'est pas implémentée).
- Code à écrire plus tard : `feat(rendering): truncate a long name in the top bar`, avec ce CA-5 complet.
- Pas de code, pas de test, pas de smoke test (type `docs`) ; ni `pio test` ni `pio run` : sans objet.

## #84 — feat(rendering): truncate a long name in the top bar

**Contexte** — US-FW-009 CA-5 (complété par la décision #83) : le nom du bandeau est tronqué par « … » pour tenir dans la colonne de gauche, de largeur (dalle − titre) ÷ 2 moins la marge de 10 px, avec les largeurs réelles de la police ; un nom qui tient est affiché entier ; sinon c'est le plus long début du nom qui tient avec « … », espace gardée. Le code dessinait le nom tel quel (`drawString` direct) : un nom long chevauchait le titre. Session de code, un seul CA : US-FW-009 CA-5. Dernier numéro du journal relu avant d'écrire : #83 (aucun écart), donc #84. Hors périmètre, inchangés : CA-2 (bloqué par le hub), CA-4, CA-6, CA-8, US-FW-017 CA-3 et US-FW-018 CA-3 (même question de l'espace, non décidée). Type `feat` : comportement observable modifié (un nom trop large est tronqué au lieu de chevaucher le titre).

**Décision** —
- **La troncature vit dans `lib/rendering/TopBarName.h`** : `TopBarName::Fit(measurer, size, name, panelWidth)` rend le nom entier s'il tient, sinon le plus long début (au caractère UTF-8 près, jamais au milieu d'un caractère) qui tient avec « … », tel quel. `TopBarName::ColumnWidth` donne la colonne : `(dalle − largeur du titre) / 2 − 10` (division entière). À 800 px avec Oswald 30 px : titre 119 px, colonne 330 px.
- **`GfxScreen::DrawTopBar` dessine le résultat de `Fit`**, mesuré avec le `ProportionalTextMeasurer` qu'il possède déjà, à la taille 2 (la police du bandeau, Oswald 30 px). Rien d'autre ne change dans `src/` ; `main.cpp` ne bouge pas.
- **Le titre et la marge deviennent des constantes de `TopBarName`** (`Title`, `Margin`), utilisées par `Fit` pour mesurer et par `GfxScreen` pour dessiner : la mesure et le dessin ne peuvent plus diverger.
- **Dix tests nés dans `test_text_layout`** (`TopBarNameTest.*`, largeurs réelles d'Oswald 30 px, taille 2 de `ThreeRealFonts` comme `GfxScreen`) : la colonne (119 et 330 px), un nom qui tient (« quiz_buzzer_01 », « Jean-Baptiste Dupont-Martin » à 310 px), un nom vide, un nom qui tient pile et un nom d'un pixel de trop (« Camille » à 81 px, dalles de 301 et 299 px), le plus long début (« Marie-Charlotte Delacroix d… »), une limite incluse (un début avec « … » de 330 px exactement), une coupure juste après une espace (« Jean-Baptiste Alexandre Du … », 321 px, le « W » suivant porte à 343 px), un « É » jamais coupé en deux, un « — » de trois octets écarté en entier. Rouges d'abord pour la bonne raison (sur un squelette qui rend le nom tel quel) : 6 des 10 ; **les 4 autres sont nés verts** (nom qui tient, nom vide, nom qui tient pile, et le « — », écrit après un mutant survivant) et ont été mutés.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC) —
- **Division entière de la colonne** : « ÷ 2 » du CA ne dit pas si l'on arrondit ; `(800 − 119) / 2 = 340` (680,5 arrondi vers le bas), colonne de 330 px. Observable à un pixel près pour un nom dont le début avec « … » mesure 331 px. Écarté : arrondir vers le haut (331 px ; un mutant le fait échouer, test de la colonne).
- **Nommage et emplacement** : `TopBarName` (espace de noms, comme `GlyphFilter` et `Utf8`), dans `lib/rendering/` ; les tests dans `test_text_layout` plutôt que dans un répertoire dédié, pour réutiliser `RealFont30` / `ThreeRealFonts` sans les dupliquer. Non observable. Écarté : un répertoire `test_top_bar_name` (copie des helpers de police).
- **Cas que le CDC (#83) laisse non décidés, non figés par un test** : (1) un nom dont aucun caractère ne tient avec « … » rend « … » seul (la règle « plus long début » avec un début vide), même si « … » dépasse la colonne : impossible à 800 px (« … » mesure 17 px pour 330 px) ; (2) un nom qui commence par des espaces : la règle s'applique telle quelle, sans cas particulier (les espaces de tête sont gardées, tronquées ou non) ; (3) un code que la police n'a pas : il est mesuré comme un `?` (`FontMetrics::Advance`), jamais plus étroit que ce que LovyanGFX dessine, donc la coupe se fait plus tôt, jamais plus tard ; le nom n'est pas passé par `GlyphFilter` (le CDC ne dit pas que le nom l'est : US-FW-008 CA-11 parle des textes de quiz). Aucun de ces trois cas n'est atteignable avec `quiz_buzzer_NN`.
- **Les largeurs des tests** (119, 310, 321, 343, 331 px…) viennent d'une sonde jetable construite sur la fixture `OswaldRegular30Advances.h`, pas d'un calcul à la main ; la sonde n'est pas versionnée.

**Alternatives écartées** — tronquer dans `ScreenPresenter` / `TopBar` (le nom du modèle resterait entier, le bandeau retenu aussi : la largeur dépend de la police, un fait de l'adaptateur) ; tronquer dans `TextLayout` (il coupe aux espaces en plusieurs lignes, ici une seule ligne) ; retirer l'espace avant « … » (écarté par la décision #83).

**Conséquences** —
- Code : `lib/rendering/TopBarName.h` (nouveau) et `src/GfxScreen.h` (`DrawTopBar`). Tests : 832 → 842 (`test_text_layout` 75 → 85).
- Specs : US-FW-009 CA-5 « implémenté, testé en natif ; non constaté sur la dalle » ; statut de l'US inchangé (« Partielle » : CA-2, CA-4, CA-6 et CA-8).
- Dettes : « Bandeau du haut : nom du participant, troncature, habillage et écran de refus » (la troncature n'est plus une dette de code ; son rendu n'est pas constaté) et « Bandeau : preuves manquantes » tenues à jour.
- **Constat reporté (choix du temps (b), acté avec Olivier)** : le smoke test se fait contre le vrai hub, qui n'envoie que `quiz_buzzer_NN` ; seul le cas « le nom tient, affiché entier » y sera observé. La troncature à l'écran reste **non constatée** ; aucun constat n'est inventé.
- Vérifications : suites compilées à la main (g++, C++17, googletest 1.14 et ArduinoJson 7.4.3 clonés hors dépôt) : 28 suites vertes, 842 tests ; 7 mutants, 7 tués (un survivant au premier passage : la coupure à l'octet ; le test du « — » l'a tué). `pio test -e native` : le registre PlatformIO est bloqué ici (installation de la plateforme `native` refusée) ; `pio run -e esp32` impossible ; la CI de la PR fait foi.

## #85 — feat(rendering): show the init top bar on the login refusal screen

**Contexte** — US-FW-015 CA-9 (refus au démarrage) et CA-10 (refus pendant une reconnexion), décision #58 : l'écran « Connexion refusée » porte le bandeau de l'init (« Buzz’O’Live » au centre, nom vide, liaison coupée : US-FW-010 CA-1, `ScreenPresenter::TopBarForInit()`). Le code affichait `TopBar::Hidden()` avec `ScreenForLoginRefused()` : un `401` donnait un écran sans bandeau. Les deux refus passent par `LoginOutcomeDisplay` (`StartupSequence` au démarrage, `LoginRefusalHalt` en reconnexion). Dernier numéro du journal relu avant d'écrire : #84 (aucun écart), donc #85. Aucun trou de CDC sur un comportement observable : le bandeau est dit (CA-9, CA-10, US-FW-010 CA-1, US-FW-009 CA-3 et CA-4). Type `feat` : comportement observable modifié (un `401` affiche le bandeau du haut).

**Décision** (périmètre figé avec Olivier : le bandeau seul ; hors périmètre, intacts : l'anneau rouge et le cadenas, US-FW-015 CA-13, dessin de `src/GfxScreen.h`) —
- **`LoginOutcomeDisplay::Show` passe `presenter.TopBarForInit()`** au lieu de `TopBar::Hidden()`, sur un `InvalidCredentials` ; rien d'autre ne change (aucun écran pour `Success` ni `Failed`). `GfxScreen::DrawTopBar` dessinait déjà tout `TopBar` ; `main.cpp` et `src/` ne bougent pas.
- **Trois tests réécrits, aucun ajouté** : `LoginOutcomeDisplayTest.ShowsTheRefusalScreenUnderTheInitTopBarWhenTheCredentialsAreRefused` (renommé), `StartupAndLoopTest` (`ExpectTheRefusalScreen`, utilisée par deux tests), `LoginRefusalHaltTest.HaltsTheNetworkAndShowsTheRefusalScreenWhenTheLoginIsRefused`. Rouges d'abord pour la bonne raison (bandeau attendu ≠ `Hidden()`) : 4 tests rouges dans 2 suites, puis verts. Aucun test né vert.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC ; non observables sauf mention) —
- **Le refus ne touche pas `VisibleTopBar`** : `LoginOutcomeDisplay` ne reçoit pas le bandeau partagé (décision #73) et ne l'écrit pas. Le refus est terminal (CA-9, CA-10), aucun écran ne suit ; le nom de l'`auth_success` précédent, en reconnexion, n'apparaît donc pas : le CA-10 veut un nom vide. Écarté : lui passer `VisibleTopBar` pour le remettre à l'état de l'init (une dépendance de plus pour un écran terminal).
- **`TopBar::Hidden()` est conservé** bien que le code ne le produise plus : les tests de `RetainingScreen`, de `TappableZonesScreen` et les branches `visible` de `GfxScreen` et de `TappableZonesScreen` l'utilisent. Le supprimer demanderait de réécrire ces tests, hors périmètre ; le commentaire de `TopBar.h` est ajusté. À rouvrir si les branches `visible == false` n'ont plus de raison d'être (YAGNI).
- **Pas de test de bout en bout du remplacement de l'écran de coupure** (CA-10 : « remplace l'écran de coupure ») : le refus passe par `TappableZonesScreen`, pas par `RetainingScreen` ; l'écran de coupure est repeint en plein écran par un nouvel affichage. Non testé avant, non testé après (dette « Écrans de coupure : preuves manquantes et tests à réécrire ») ; ajouter ce test sans changement de code serait né vert sans mutant possible.
- **Mutants sur `LoginOutcomeDisplay`** : trois (`Hidden()`, `ForPlayer("")` sans liaison coupée, `ForPlayer("quiz_buzzer_01").WithLinkCut()`), trois tués, par les quatre tests réécrits de `test_startup` et `test_session`. Le contenu de `TopBarForInit()` lui-même est figé par `test_screen_presenter` (inchangé).

**Alternatives écartées** — un second présentateur pour le bandeau du refus (`TopBarForInit()` dit déjà ce que veulent CA-9 et CA-10) ; passer le bandeau en paramètre de `Show` (les deux appelants n'ont rien d'autre à dire).

**Conséquences** —
- Code : `lib/startup/LoginOutcomeDisplay.h` (une ligne, une inclusion retirée) et `lib/rendering/TopBar.h` (commentaire). Tests : 842 inchangés (réécriture de trois tests).
- Specs : US-FW-015 CA-9 et CA-10 « implémenté en partie » : le bandeau de l'init est testé en natif, reste l'anneau et le cadenas (CA-13) ; statut de l'US inchangé (« Partielle »). US-FW-009 CA-3 et CA-4, US-FW-010 CA-1 et CA-2, US-FW-022 (constat 5) corrigés d'une phrase : le refus ne passe plus `Hidden()`.
- Dettes : « Écran de login refusé en texte seul » ne garde que l'anneau et le cadenas (le bandeau en sort) ; « Bandeau du haut : … » perd son point (3) sur le refus ; « Écrans de coupure : preuves manquantes et tests à réécrire » ne garde que le remplacement de l'écran de coupure et le test des trois lignes.
- **Non constaté sur la dalle** : aucun résultat de smoke test n'est consigné dans ce commit. Le texte de trois lignes plein écran sous un bandeau de 60 px n'a jamais été vu à l'écran.
- Vérifications : suites compilées à la main (g++, C++17, `-Wall -Werror=switch`, googletest 1.14 et ArduinoJson 7.4.3 clonés hors dépôt) : 28 suites vertes, 842 tests. `pio test -e native` et `pio run -e esp32` non exécutés ici (plateforme `native` non téléchargeable) ; la CI de la PR fait foi.

## #86 — feat(rendering): draw the ring and padlock on the login refusal screen

**Contexte** — US-FW-015 CA-13 : l'écran « Connexion refusée » (CA-9 au démarrage, CA-10 en reconnexion) est « la même pile que CA-12 avec un cadenas » : anneau, cadenas dedans, « Connexion refusée » en 48 px blanc, « Le hub n’a pas accepté ce buzzer » et « Préviens le maître du jeu » en 38 px blanc, une ligne chacun, centrés, sous le bandeau de l'init (décision #85). Le code rendait un `TextScreen` de trois lignes à une seule taille (`ScreenForLoginRefused`) : ni anneau, ni cadenas, ni deux tailles. Dernier numéro du journal relu avant d'écrire : #85 (aucun écart), donc #86. Type `feat` : un `401` au login affiche un dessin différent (comportement observable).

**Décision** (périmètre figé avec Olivier ; choix du temps (b) : l'anneau **et** le cadenas en rose `#ff8fa6`, valeurs chiffrées de CA-12 et CA-13 et de la maquette `fail-03-refused.html`, pas le rouge `#e8174f`) —
- **Un modèle d'écran dédié, `LoginRefusedScreen`** (`lib/rendering/ScreenModel.h`) : titre, cause, sortie (« qui prévenir »), sur le modèle de `OutOfGameScreen`. `ScreenPresenter::ScreenForLoginRefused()` le rend, de trois textes de `DisplayState` (`LoginRefusedTitle`, `LoginRefusedCause`, `LoginRefusedWayOut`) ; `LcdTextForLoginRefused` (le texte à trois lignes) disparaît, sans autre appelant.
- **`RetainingScreen`** transmet le modèle tel quel, sans toucher au dernier écran retenu (écran terminal, comme `OutOfGameScreen`) ; **`TappableZonesScreen`** désactive les zones par son repli générique (inchangé). `LoginOutcomeDisplay` n'a pas bougé : il appelle déjà `ScreenForLoginRefused()` sous `TopBarForInit()`.
- **`GfxScreen`** : `ShowLoginRefused` dessine la pile de CA-12 puis le cadenas. La pile (fond, bandeau du haut, anneau, trois textes, tailles 48 / 38 / 38) est factorisée dans `DrawRingStack`, partagée avec « Hors jeu » ; `DrawPowerRing` est scindé en `DrawRing` (l'anneau) et `DrawPowerSymbol` (le symbole marche/arrêt), le dessin de « Hors jeu » ne change pas (mêmes appels, même couleur : `colorPink` vaut `lcd.color888(0xff, 0x8f, 0xa6)`, un `uint32_t` de même valeur).
- **Le cadenas** (`DrawPadlock`) est lu dans `fail-03-refused.html` (viewBox 36, échelle 128/36 = 3,56 px par unité ; centre de l'anneau en (18, 18)) : corps plein `rect x 11.5 y 16.5 13 × 9.5 rx 2.2` soit 46 × 34 px (CA-13) aux coins arrondis de 8 px, de 5 px sous le centre de l'anneau (`y` +5 à +29) ; arceau `M14.2 16.5 V14 a3.8 3.8 0 0 1 7.6 0 v2.5`, trait de 2,3 unités (8 px), bouts ronds : deux jambes verticales d'axe ± 13,5 px, centre du demi-cercle 14,2 px au-dessus du centre de l'anneau, rayon 13,5 px. Tracé au pinceau rond de 8 px (disques de rayon 4), comme le symbole de « Hors jeu » ; l'arceau d'abord, le corps ensuite (il recouvre le pied des jambes). Le cadenas occupe de 32 px au-dessus à 29 px au-dessous du centre de l'anneau, dans le cercle intérieur de 55 px de rayon (le coin du corps est à 37 px).

**Tests** —
- **Réécrit** : `ScreenPresenterStartupTest.ARefusedLoginPresentsTheReasonAndWhoToWarn` attend un `LoginRefusedScreen{"Connexion refusée", "Le hub n’a pas accepté ce buzzer", "Préviens le maître du jeu"}` au lieu d'un `TextScreen` de trois lignes ; **le nom est gardé** (il dit encore ce que fait le test), donc aucun pointeur de spec ne change de nom. Rouge d'abord pour la bonne raison (le présentateur rendait encore le `TextScreen`), puis vert.
- **Ajoutés** (842 → 844) : `RetainingScreenTest.ForwardsTheLoginRefusedScreenAsItIs` (rouge d'abord : le visiteur de `RetainingScreen` ne compilait pas sans cas pour le nouveau type) et `TappableZonesScreenTest.ALoginRefusedScreenDeactivatesTheZonesAndForwardsItsTopBar` (**né vert** : le repli générique couvre déjà le type).
- **Mutations** : le test né vert est tué par deux mutants de `TappableZonesScreen::Display` (repli générique) : (1) retrait de `zones.clear()` (9 tests rouges, dont le nouveau), (2) `TopBar::Hidden()` transmis au lieu du bandeau (4 rouges, dont le nouveau) ; fichier restauré après chacun (`diff` identique à la copie avant mutation). Un mutant de contrôle sur `RetainingScreen` (bandeau `Hidden()` transmis) : tué par le test ajouté (un seul rouge).
- **Non testé en natif** : `src/GfxScreen.h` (il inclut LovyanGFX). Le dessin se juge au smoke test, qu'un autre agent écrira et que l'orchestrateur consignera dans un second commit.

**Choix de Claude, à relire en PR** (aucun ne vient du CDC ; non observables sauf mention) —
- **Anneau et cadenas en rose, pas en rouge** (choix d'Olivier) : CA-9 dit « anneau rouge avec un cadenas » en prose, CA-13 et CA-12 chiffrent `#ff8fa6`, la maquette dessine l'anneau et le cadenas en `--wrong-soft` (rose) ; le code suit les valeurs chiffrées. **L'écart avec le mot « rouge » de CA-9 n'est pas tranché ici** : à challenger (sujet `docs(specs)`, comme l'icône de liaison dont le CDC dit aussi « rouge » et dessine en rose).
- **Type distinct plutôt que `OutOfGameScreen` réutilisé** : les deux écrans portent les mêmes trois champs, mais le dessin du symbole se choisit par le type (marche/arrêt, cadenas) ; un drapeau ou une énumération dans `OutOfGameScreen` aurait déplacé la décision dans les données. Écarté : un modèle générique « écran à anneau » portant le symbole (hors besoin : deux écrans).
- **Nommage** : `LoginRefusedScreen` (comme `ScreenForLoginRefused`), le champ `wayOut` reprend celui d'`OutOfGameScreen` bien que « Préviens le maître du jeu » désigne qui prévenir plutôt qu'une sortie ; non observable.
- **Arrondis du cadenas** : les valeurs en px de la maquette tombent entre deux entiers (corps 46,2 × 33,8, haut à −5,3, trait 8,2, rayon 7,8) ; retenus 46 × 34 (CA-13), −5, 8 et 8. Observable à un pixel près. Le trait du cadenas (8 px) est celui de la maquette (2,3 unités), un peu plus fin que celui de l'anneau (9 px, 2,5 unités).
- **Un cadenas au pinceau rond plutôt que `fillArc`** : même raison que pour le symbole de « Hors jeu » (ne pas dépendre du sens des angles de `fillArc`, jamais vu sur la dalle) ; le coût (quelques centaines de `fillCircle`) n'est pas mesuré, et l'écran est terminal et dessiné une fois.
- **`TextLayout` n'est pas utilisé** : comme « Hors jeu », les trois textes sont dessinés à une taille fixe (48 / 38 / 38) et centrés, sans calcul de coupure ; leur largeur tient (US-FW-015, géométrie : 317, 452 et 345 px).

**Alternatives écartées** — garder le `TextScreen` et dessiner l'anneau à part (le modèle n'aurait plus dit ce que le refus montre) ; copier `ShowOutOfGame` dans une seconde méthode (la pile de 362 px aurait deux copies à tenir d'accord) ; passer le texte par `TextLayout` avec deux tailles (non prévu par `TextLayout`, une taille par bloc).

**Conséquences** —
- Code : `lib/rendering/ScreenModel.h`, `DisplayState.h`, `ScreenPresenter.h`, `RetainingScreen.h` ; `src/GfxScreen.h`. Tests : 842 → 844.
- Specs : US-FW-015 CA-13 « implémenté, non constaté » (statut, « Preuve » et « Résultat » réécrits) ; CA-9 et CA-10 (pointeurs de test, modèle d'écran) ; US-FW-005, US-FW-010 (CA-7) et US-FW-022 : renvois à la dette soldée corrigés. Le statut de l'US reste « Partielle » (CA-5, CA-7 à CA-12 : voir le statut).
- Dettes : « Écran de login refusé en texte seul » **soldée (supprimée)** ; « Écrans de coupure : preuves manquantes et tests à réécrire » perd le point du test des trois lignes à une seule taille et le *pas séparé* `test(rendering)` (garde le remplacement de l'écran de coupure par le refus, CA-5, le dessin non constaté).
- **Non constaté sur la dalle** : aucun résultat de smoke test n'est consigné dans ce commit ; le dessin de l'anneau et du cadenas n'a jamais été vu à l'écran.
- Vérifications : suites compilées à la main (g++ 13, C++17, `-Wall -Werror=switch`, googletest 1.14 et ArduinoJson 7.4.3 clonés hors dépôt) : 28 suites vertes, 844 tests. `src/GfxScreen.h` : contrôle de syntaxe (`g++ -fsyntax-only -Wall -Wextra`, `c++17` et `gnu++17`, `-DLGFX_LINUX_FB`) contre les en-têtes réels de LovyanGFX à `dd228d1` (1.3.0), backend framebuffer Linux, **pas** la cible `esp32` : aucune erreur ni avertissement dans `GfxScreen.h`. `pio test -e native` et `pio run -e esp32` non exécutés ici (plateforme `native` non téléchargeable) ; la CI de la PR fait foi.

## #87 — docs(specs): settle the ring colour and refresh the login refusal statuses of US-FW-015

**Contexte** — US-FW-015 disait deux choses de la couleur de l'anneau des écrans « Hors jeu » (CA-8) et « Connexion refusée » (CA-9) : « anneau **rouge** » dans la prose de CA-8 et CA-9 (reprise du CDC §8.2), `#ff8fa6` (rose) dans CA-12 et CA-13, et la maquette dessine l'anneau et le cadenas en `--wrong-soft` (rose). Le code dessine du rose (décision #86). Le smoke test du 2026-11-26 l'a noté sans le trancher (trou T01, handoff `2026-11-26-1107`). Le 2026-11-24, l'anneau de « Hors jeu » avait été vu « rouge ou rose » (handoff `2026-11-24-1330`, OBS-05 à OBS-09). Dernier numéro du journal relu avant d'écrire : #86 (aucun écart).

**Décision** (validée par Olivier, 2026-11-26) —
- **L'anneau et le cadenas de « Hors jeu » et de « Connexion refusée » sont roses, `#ff8fa6`.** Le mot « rouge » de la prose de US-FW-015 CA-8 et CA-9 est corrigé en « rose » ; les valeurs chiffrées de CA-12 et CA-13 et la maquette sont inchangées.
- Le rouge `#e8174f` reste celui du bandeau « Connexion perdue » (CA-1, CA-11).
- Écarté : l'anneau rouge (rien ne le chiffre ; la maquette et le code sont roses).

**Choix de Claude, à relire en PR** (aucun ne vient d'Olivier) —
- **CA-10 n'a pas de mot « rouge »** : il dit « le même écran que CA-9 » ; rien à corriger, aucune phrase ajoutée.
- **Le symbole marche/arrêt de « Hors jeu » suit l'anneau** (rose, « même trait » en CA-12 ; `colorPink` dans le code) : CA-12 ne nomme pas sa couleur, ce n'est pas écrit ailleurs que dans cette décision.
- **« (rouge, gris) » devient « (rouge, rose, gris) »** dans la phrase de US-FW-015 sur la sortie du monochrome, pour qu'elle ne contredise plus le rose ; la phrase « seul le rouge dit « coupure » » est gardée (elle parle du bandeau).
- **Divergences laissées** : le CDC §8.2 (lecture seule) dit « Anneau rouge » aux deux lignes `(réseau : …)` de « Hors jeu » et du refus `401` ; les notes des maquettes `fail-02-out.html` et `fail-03-refused.html` disent « anneau rouge ». Ni l'un ni les autres ne sont modifiés ici ; le dessin des maquettes est déjà rose.

**Alternatives écartées** — corriger le CDC dans cette session (lecture seule) ; corriger le texte des notes de maquette (hors périmètre, le dessin est déjà juste).

**Conséquences** —
- Specs : US-FW-015 CA-8, CA-9 (prose), CA-13 (la mention « écart non tranché » devient un renvoi à cette décision), « Couleurs et atténuation » ; statuts de CA-9, CA-10 et CA-13 mis sur le smoke test du 2026-11-26 : constatés sur la dalle (forme, disposition, trois lignes, pile sous le bandeau, écran fixe et insensible au toucher) **sauf les couleurs, les mesures en pixels et les messages série (A03, A09 non exécutés)** ; le remplacement de l'écran de coupure par le refus est vu sur la dalle (O10-X) mais n'a pas de test natif de bout en bout.
- **Le rose n'est toujours pas constaté sur la dalle** : le smoke test du 2026-11-26 n'a posé aucune question de couleur.
- `DEBTS.md` : l'écart « rouge » contre « rose » est soldé ; « Écrans de coupure : habillage de la maquette reporté » dit que le rose n'est pas constaté ; « Écrans de coupure : preuves manquantes… » et « Bandeau du haut… » (point 3) prennent les constats du 2026-11-26.
- Pas de code, pas de test, pas de smoke test (type `docs`) : comportement observable inchangé, le code dessine déjà ce qui est décidé.

## #88 — docs(specs): settle the ring colour and refresh the login refusal statuses of US-FW-015

**Contexte** — Les lignes de texte de « Hors jeu » et de « Connexion refusée » sont blanches dans le code et dans CA-12 et CA-13 (titre en 48 px, deux lignes en 38 px). La maquette dessine la ligne de cause (« Connexion perdue après 3 tentatives », « Le hub n’a pas accepté ce buzzer ») en lavande `#d9ccff` (`.speed-sub` de `mockup.css`) ; le titre et la dernière ligne (« Redémarre le buzzer pour revenir », « Préviens le maître du jeu », `.fail-hint`) y sont en blanc (`--text`). Le CDC §8.2 ne dit rien de la couleur de ces lignes (« lavande » n'y apparaît que pour la réaction R10). Trou T02 du smoke test du 2026-11-26. Dernier numéro relu : #87.

**Décision** (validée par Olivier, 2026-11-26) —
- **Le titre et les deux lignes de « Hors jeu » et de « Connexion refusée » sont blancs** (le code actuel). Le CDC et la note de la maquette s'alignent sur le blanc : le CDC n'a rien à changer, la maquette garde son lavande.
- **Le fichier de maquette n'est pas modifié** : l'écart (la ligne de cause en lavande dans `mockup.css`) est consigné ici et dans `DEBTS.md`.

**Choix de Claude, à relire en PR** (aucun ne vient d'Olivier) —
- **Précision sur la maquette** : l'écart ne porte que sur la ligne de cause, pas sur « des lignes en lavande » comme le disait la dette ; la dette est réécrite en ce sens.
- **Le texte de US-FW-015** (CA-12, CA-13 : « blanc ») n'est pas modifié : il disait déjà blanc ; seul « Couleurs et atténuation » change, pour renvoyer à cette décision.

**Conséquences** —
- Specs : US-FW-015 « Couleurs et atténuation » (blanc, décision #88, écart de maquette assumé).
- `DEBTS.md` : « Écrans de coupure : habillage de la maquette reporté » nomme l'écart de la ligne de cause.
- Le blanc des lignes n'est pas constaté sur la dalle au sens d'une question de couleur (aucune posée le 2026-11-26) ; le smoke test du 2026-11-24 avait noté « textes blancs » pour « Hors jeu » (handoff `2026-11-24-1330`, OBS-05 à OBS-09).
- Pas de code, pas de test, pas de smoke test (type `docs`).

## #89 — docs(specs): settle the ring colour and refresh the login refusal statuses of US-FW-015

**Contexte** — US-FW-009 CA-8 disait l'icône de liaison coupée du bandeau du haut « barrée et rouge » ; la maquette (`.link.lost`, `--wrong-soft`) la dessine rose `#ff8fa6`, la géométrie de US-FW-015 aussi, et le code (`GfxScreen::DrawLinkIcon`) trace le trait et le point en `#ff8fa6` et les ondes à 55 % de ce rose sur noir, `#8C4E5B`. Trou T04 du smoke test du 2026-11-26. Le CDC §8.2 (lecture seule) dit « barrée et rouge ». Dernier numéro relu : #88.

**Décision** (validée par Olivier, 2026-11-26) —
- **L'icône de liaison coupée du bandeau du haut est rose `#ff8fa6`, pas rouge** ; les ondes sont à 55 % de ce rose sur noir, soit `#8C4E5B`. Le mot « rouge » de US-FW-009 CA-8 est corrigé.
- **Le rouge `#e8174f` reste celui du bandeau « Connexion perdue »** (US-FW-015 CA-1, CA-11).

**Choix de Claude, à relire en PR** (aucun ne vient d'Olivier) —
- **Le statut de US-FW-009 CA-8 n'est pas touché** : il dit « jamais vu sur la dalle », alors que le handoff `2026-11-24-1426` (O04, O10, O15) relève la liaison « barrée et rose pendant la coupure (arcs grisés, trait plein) » et que `DEBTS.md` (« Bandeau : preuves manquantes ») le reprend. Incohérence relevée, non corrigée : le statut de CA-8 est hors du périmètre fixé (CA-9, CA-10, CA-13 de US-FW-015) ; à trancher en revue.
- **Divergences laissées** : le CDC §8.2 (« icône barrée et rouge si coupée », habillage commun, et « Anneau rouge » des deux lignes réseau, voir #87) ; la note de `fail-03-refused.html` (« liaison barrée en rouge »). Non modifiés ici.

**Conséquences** —
- Specs : US-FW-009 CA-8 (critère et statut : « Rose, pas rouge »).
- `DEBTS.md` : « Écrans de coupure : habillage de la maquette reporté » ne parle plus d'un écart de couleur de l'icône.
- Pas de code, pas de test, pas de smoke test (type `docs`).

## #90 — test(session): prove the login refusal replaces the cut-off screen

**Contexte** — US-FW-015 CA-10 : le refus du login d'une reconnexion remplace l'écran de coupure. `LoginOutcomeDisplay` passe par `TappableZonesScreen`, pas par `RetainingScreen` ; ce remplacement n'avait aucun test natif de bout en bout (vu sur la dalle le 2026-11-26, O10-X). Dernier numéro relu : #89.

**Décision** — Deux tests dans `test/test_connection/test_connection.cpp` (`LoginRefusalOverTheConnectionLostScreenTest`), sur la chaîne de `main.cpp` : `LcdRenderer`, `RetainingScreen`, `TappableZonesScreen`, `LoginOutcomeDisplay`, `TokenSessionMessageSender`, `LoginRefusalHalt`, `NetworkHalt`, `ConnectionEventHandler` réels ; doublures : écran physique, login asynchrone, horloge, socket, fermeture du client.
- Une coupure est à l'écran, le login redemandé rend `401` : l'écran physique reçoit **une seule** image, le refus plein sous `TopBarForInit()`, aucune autre ; zones inactives.
- Terminal et hors compteur : la déconnexion émise par la fermeture du client ne produit ni écran, ni « Hors jeu », ni élimination, et la tentative reste la 1ʳᵉ.

**Choix de Claude, à relire en PR** (non issus du CDC) —
- Fichier et suite : `test_connection` (les doublures de coupure y sont déjà), plutôt que `test_session` qui n'a pas `RetainingScreen`.
- Découpage en deux tests, noms libres (non observables).
- Les tests sont nés verts : mutés avant commit (voir le handoff).
- Un `auth_success` injecté après le refus affiche un écran texte : non testé, impossible en réel (client fermé, réseau arrêté) ; non considéré comme un trou du CDC.

**Conséquences** — `DEBTS.md` : la partie « remplacement » de « Écrans de coupure : preuves manquantes » est soldée ; statut de CA-10 mis à jour. Aucun fichier de `lib/`, `src/` ni `platformio.ini` modifié.

## #91 — docs(specs): decide what the buzzer does when a send fails

**Contexte** — `BuzzerBehavior` pose le verrou, déclenche le feedback local, puis appelle `SendAnswer` ou `SendBuzz` ; `WebSocketMessageSender` ignore le retour de `sendTXT`. Un envoi qui échoue hors d'une coupure détectée laisse le joueur devant « Réponse envoyée » alors que le hub n'a rien reçu. Le CDC est muet ; la décision #49 l'a consigné en constat sans CA. Dernier numéro relu : #90.

**Décision** (cadrage validé par Olivier, 2026-11-26) —
- **Appui** : un envoi dont `sendTXT` signale l'échec réarme le buzzer, dans son mode d'origine : le joueur peut rappuyer. Un message qui n'est pas parti n'a pas pu être enregistré par le hub, donc pas de doublon.
- **Écran** : retour silencieux à l'écran de la question tel qu'avant l'appui (zones actives, rien de sélectionné, aucun texte d'échec). Aucune maquette ni texte n'est inventé.
- **MCQ et SPEED** : même règle (US-FW-002 CA-10, US-FW-003 CA-11).
- **Réessai** : aucun réessai automatique ; le joueur rappuie s'il le veut.
- **Coupure** : indépendant. Seul l'événement de déconnexion gère l'écran de coupure et le compteur d'élimination (US-FW-015, US-FW-006 inchangées).

**Choix de Claude, à relire en PR** (aucun ne vient d'Olivier) —
- Le CA est écrit avec le « verrou posé en premier » (CA-3) conservé jusqu'au retour de l'envoi ; le réarmement est une exception qui ne le contredit pas. La forme du port (`SendAnswer` rend un booléen, ou autre) n'est pas observable : laissée au `fix(game)`.
- US-FW-003 passe de « Implémentée » à « Partielle » (CA-11 décidé, non implémenté), et la ligne de l'index `docs/specs/README.md` suit.
- `WebSocketPayloadSocketWriter` a le même défaut pour les autres envois : non décidé ici (hors périmètre), laissé en dette.
- Les constats « Appui pendant une coupure » de US-FW-002 et US-FW-003 sont reformulés pour renvoyer aux décisions #58 et #91.

**Conséquences** —
- Specs : US-FW-002 CA-10 et US-FW-003 CA-11 (« Décidé, non implémenté »), constats reportés de US-FW-002, 003, 004 et 006, index des US.
- `DEBTS.md` : « Retour de `sendTXT` non lu… » passe de « à décider » à « décidé, non implémenté », avec le `fix(game)` à venir.
- Pas de code, pas de test, pas de smoke test (type `docs`).

## #92 — chore(ci): measure the test coverage of the native tests

**Contexte** — La CI lançait `pio test -e native` sans rapporter les tests à un taux ; la dette « Aucune mesure de couverture » le disait. Aucun CA de CDC (outillage). Dernier numéro relu : #91.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **Mécanisme** : `[env:native]` compile et lie avec `--coverage -lgcov -O0` (en gardant `${env.build_flags}`, donc `-Werror=switch`) ; `[env:esp32]` n'est pas touché. Après `pio test -e native`, l'étape « Measure the coverage of lib/ » lance `gcovr` (installé par pip, version épinglée `8.8`, en roues binaires seules avec `--only-binary :all:` pour n'exécuter aucun script d'installation, constat de l'analyse automatique du projet) depuis la racine, avec `--object-directory .pio/build/native`.
- **Périmètre** : `lib/` seulement (`--filter 'lib/'`, `test/` exclu). `src/` n'est pas compilé en natif : ce sont les adaptateurs Arduino, validés par smoke test (dette déjà assumée), donc hors de la mesure plutôt que comptés à zéro ou exclus pour faire monter le taux.
- **Seuil** : seuil au niveau constaté, appliqué par `--fail-under-line 96`. La CI de la PR a mesuré 96,9 % des lignes de `lib/` (1075 sur 1109), arrondi vers le bas : 96. Constatés aussi, sans seuil : fonctions 99,6 % (258 sur 259), branches 67,1 % (810 sur 1208). Rien d'automatique : le seuil se relève à la main quand le taux monte (arrondi vers le bas) et ne baisse pas pour faire passer une PR. Constaté en CI : à 97, l'étape de mesure échoue (code 2, run 46134007078).
- **Rapport** : le taux de lignes est écrit dans le résumé du job (`$GITHUB_STEP_SUMMARY`) avant la sortie en erreur, donc lisible aussi quand le seuil échoue. Le job produit en plus `coverage-summary.json` (le taux y est lu par `jq`) ; il n'est ni publié ni archivé, il vit le temps du job. Aucun rapport XML : sans consommateur.

**Conséquences** —
- `DEBTS.md` : « Aucune mesure de couverture » est soldée (supprimée) ; deux dettes ajoutées (aucun seuil de branches, seuil écrit deux fois) et `src/` hors mesure ajouté à « Adaptateurs validés par smoke test seulement ».
- La CI peut maintenant échouer sur une baisse de couverture de `lib/` ; un test retiré ou une branche ajoutée sans test se voit.
- Les bibliothèques de `.pio/libdeps` sont compilées avec `--coverage` aussi, mais le filtre `lib/` les écarte.
- Pas de code de production touché, pas de smoke test.

**Condition de réouverture** — un adaptateur de `src/` gagne une branche et un test natif ; le taux de branches devient un objectif ; un outil doit lire un rapport (il faudra alors choisir le format et l'archiver) ; une montée de version de gcovr casse le job.

**À challenger** — gcovr plutôt que lcov (une seule commande, seuil intégré, JSON natif) ; seuil sur les lignes seulement (les branches à 67,1 % n'ont pas été analysées : leur cause, par exemple les chemins implicites générés par le compilateur, n'est pas établie) ; taux lu dans `coverage-summary.json` (JSON de gcovr) plutôt qu'un rapport XML ; `-O0` ajouté pour des lignes fidèles.

## #93 — chore(ci): build with the same tool and library versions on every run

**Contexte** — La CI installait PlatformIO sans version, tournait sur `ubuntu-latest` (devenu Ubuntu 26.04) et l'env `esp32` tirait LovyanGFX sans révision : un build pouvait changer sans changement de code. Aucun CA de CDC (outillage). Dernier numéro relu : #92.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **PlatformIO** : `pip install platformio==6.2.0`, version lue dans le log du run vert de `main` 46135362046 (`platformio-6.2.0`).
- **Runner** : `runs-on: ubuntu-26.04`. Le log « Set up job » du même run donne l'image `ubuntu-26.04` (version 20261122.9.1) : le brief supposait 24.04, mais épingler 24.04 aurait changé la chaîne de compilation de la mesure de couverture ; on épingle l'image qui a donné le vert.
- **LovyanGFX** : `[env:esp32]` référence `https://github.com/lovyan03/LovyanGFX.git#1.3.0` (commit `dd228d15a03900ce658fd62e120dc7cc489915dd`), choix d'Olivier.
- **Comparaison 1.2.36 (`fb494c6`) → 1.3.0** : texte, polices, `drawChar`, `qrcode`, `drawBmp`, `drawJpg` et `drawPng` ne changent pas (aucun fichier de rendu de texte, de police ni de `lgfx_tjpgd`/PNG touché ; seul `lgfx_qoi.c` bouge). Les décisions de US-FW-008 (CA-10, CA-13), US-FW-016, 020 et 022 tiennent donc. Écarts à connaître : `Panel_FrameBufferBase` (base de `Panel_RGB`) corrige le calcul de la zone modifiée (rotations, retournements), et `pushSprite` laisse désormais le bus choisir un DMA direct, avec un `waitDMA()` à appeler avant de modifier le tampon source ; `Bus_RGB.inl` gagne seulement un `#pragma GCC diagnostic` qui masque `-Wvolatile` (sans effet sur le comportement).

**Conséquences** —
- `DEBTS.md` : « PlatformIO non épinglé en CI » soldée (supprimée) ; « Runner et actions non épinglés » devient « Actions non épinglées » ; « Dépendances flottantes » ne garde que ArduinoJson et WebSockets (et `ESP32-audioI2S`).
- Le build `esp32` n'est pas prouvé par la CI (session 2 du lot) : le tag 1.3.0 n'est donc pas compilé à ce jour. Comportement du firmware et des tests natifs inchangé. Pas de smoke test.

**Condition de réouverture** — une montée de PlatformIO, du runner ou de LovyanGFX voulue (relever à la main, après un run vert) ; l'image `ubuntu-26.04` retirée par GitHub ; le build `esp32` en CI échoue sur 1.3.0.

**À challenger** — 26.04 au lieu de 24.04 ; PlatformIO 6.2.0 lue dans le log et non vérifiée contre l'index PyPI ; comparaison faite sur les fichiers de rendu et le diff de `Panel_FrameBufferBase` et `LGFX_Sprite`, non sur l'ensemble des 74 fichiers modifiés.

## #94 — chore(ci): build the esp32 environment

**Contexte** — La CI ne lançait que `pio test -e native` : l'env `[env:esp32]` (dont LovyanGFX 1.3.0, épinglée par la décision #93 et jamais compilée) n'était construit qu'en local, un build cassé ne se voyait qu'au smoke test. `src/main.cpp` inclut `src/secrets.h`, ignoré par git : seul le modèle `src/secrets.h.example` (quatre macros factices) est versionné. Aucun CA de CDC (outillage). Dernier numéro relu : #93.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **Job séparé** `esp32-build` (mêmes déclencheurs, permissions, runner et Python que `native-tests`, `timeout-minutes: 30` pour un premier run à froid) : les deux jobs tournent en parallèle et un échec de l'un n'efface pas le verdict de l'autre.
- **`secrets.h` tiré du modèle factice** : une étape `cp src/secrets.h.example src/secrets.h` avant `pio run -e esp32`. Le build ne contient aucun secret réel et prouve la compilation, pas la connexion.
- **Cache `~/.platformio` distinct** : clé `pio-esp32-<os>-<hash de platformio.ini>`, préfixe qui ne chevauche pas celui de `native-tests` (`pio-<os>-`) : ni restauration croisée ni course à l'écriture entre les deux jobs.
- **DRY** : la version de PlatformIO (`6.2.0`) est une variable d'environnement du workflow (`PLATFORMIO_VERSION`), lue par les deux jobs ; seule la ligne d'installation de `native-tests` change.
- **Écartés** : un seul job qui enchaîne natif puis `esp32` (un échec masquerait l'autre, durées additionnées) ; une matrice sur `-e native` / `-e esp32` (les étapes de couverture et de secrets n'ont rien en commun, matrice artificielle pour deux entrées) ; un secret GitHub pour `secrets.h` (un secret réel pour un build qui n'en a pas besoin) ; une action composite pour le préambule commun des deux jobs (trois étapes, sur-ingénierie à deux jobs ; dette « Préambule dupliqué » dans `DEBTS.md`) ; un cache `~/.platformio` partagé (clés disputées, et 2 294 Mo restaurés inutilement par le job natif).

**Conséquences** —
- `DEBTS.md` : « Env `esp32` hors CI » soldée (supprimée) ; deux phrases qui disaient que la CI ne compile pas l'env `esp32` sont mises à jour.
- Le build `esp32` est prouvé par la CI, y compris LovyanGFX 1.3.0 ; le comportement sur la dalle reste constaté au smoke test seulement. Comportement du firmware inchangé. Pas de smoke test.

**Condition de réouverture** — `secrets.h.example` gagne une macro ou un format que `cp` ne couvre plus ; le cache `~/.platformio` approche la limite du dépôt ; un deuxième env construit en CI (alors reconsidérer la matrice) ; le job `esp32-build` devient trop lent (le cache de 2 294 Mo se restaure en environ 25 s d'extraction, après 17 s de téléchargement, jobs 140952825953 et 140953570706).

**À challenger** — job séparé plutôt qu'étape de `native-tests` (coût : une seconde installation de PlatformIO) ; `timeout-minutes: 30` choisi sans mesure, à resserrer après le premier run ; le cache `pip` (`setup-python`) reste partagé entre les deux jobs, même clé.

## #95 — chore(ci): analyse the pull requests with SonarQube Cloud

**Contexte** — Le projet `ODehel_quiz-live-buzzer` (organisation `odehel`, plan Free, gate « Sonar way ») était déjà analysé par l'analyse automatique de SonarQube Cloud : 0,0 % de couverture, aucune étape Sonar dans `ci.yml`. Le hub a ouvert la voie (décisions #112 et #114 du hub : complément, informatif, deux étapes, aucune exclusion). Aucun CA de CDC (outillage). Dernier numéro relu : #94.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **Mécanisme : analyse par la CI avec la couverture, pas l'analyse automatique**, qui ne reçoit aucun rapport de couverture et est incompatible avec le scanner de la CI. Deux étapes ajoutées au job `native-tests`, après la mesure de couverture : `sonar-token` (lit `SONAR_TOKEN` dans son `env`, écrit `present=true`, sinon une notice sans échec : un `if` ne lit pas `secrets`) puis `SonarSource/sonarqube-scan-action@v7` (version du hub), si `present` et si la PR ne vient pas d'un fork, en `continue-on-error: true`. Checkout de `native-tests` en `fetch-depth: 0` (exigé par le scanner sur une PR) ; `esp32-build` inchangé, hors son commentaire de cache (hors cible).
- **Informatif** : pas de `sonar.qualitygate.wait`, aucune étape qui échoue à cause de Sonar.
- **Configuration** : `sonar-project.properties` à la racine ; sources `lib,src`, tests `test` (disjoints sans exclusion), `sonar.coverageReportPaths=coverage-sonar.xml`. Aucune exclusion.
- **Couverture** : la commande gcovr existante gagne `--sonarqube coverage-sonar.xml --sonarqube-metric line` (format générique de Sonar, relu dans `gcovr --help` 8.8 ; chemins relatifs à la racine, constaté sur un mini-projet). Seuil 96, libellé, résumé et décision #92 inchangés. Métrique `line` : alignée sur le seuil de lignes, le défaut `branch` y mêlerait les 67,1 % de branches.
- **Analyse C/C++** : mode AutoConfig, par défaut, sans base de compilation ni wrapper ; rien à prouver sans PlatformIO ni Sonar.
- **Écartés** : un troisième job (rouvre la dette du préambule dupliqué) ; `sonar.cfamily.gcov.reportsPath` (rapports gcov bruts à produire et placer) ; `compile_commands.json` par `pio run -t compiledb` (non prouvable ici) ; l'analyse automatique ; `workflow_run`.
- **Actions non épinglées aggravée** : `sonarqube-scan-action@v7` est une quatrième action par étiquette, et la seule à recevoir un secret ; la dette « Actions non épinglées » la nomme, la session `chore(ci): keep the actions up to date` (lot) la traitera.
- **Prérequis côté Sonar, hors dépôt** : secret `SONAR_TOKEN` sur `quiz-live-buzzer` ; **désactiver l'analyse automatique** du projet.

**Constaté en CI** (PR #150, run 46139589399) — `native-tests` et `esp32-build` verts ; couverture de `lib/` 96,9 % (1075 sur 1109), inchangée, `coverage-sonar.xml` produit sans erreur. Le jeton est déjà posé : l'étape scanner a tourné, lu `sonar-project.properties`, atteint le projet (« BOUND », « Pull request 150 for merge into main ») puis échoué comme prévu : « You are running CI analysis while Automatic Analysis is enabled » (code 3), sans faire échouer le job grâce à `continue-on-error`. **Non constaté** : l'analyse réussie, la couverture importée, l'analyse AutoConfig de `lib/` ; le comportement sans jeton (étape sautée avec notice) n'a pas pu être exercé, le jeton étant présent. Lu, non vérifié au scanner : la page du format générique ne cite pas C/C++, la page des en-têtes dit qu'un en-tête qu'aucune source n'inclut n'est pas analysé. Docs : <https://docs.sonarsource.com/sonarqube-cloud/analyzing-source-code/test-coverage/generic-test-data>, <https://docs.sonarsource.com/sonarqube-cloud/analyzing-source-code/languages/c-family/understanding-the-analysis>.

**Conséquences** — Aucun comportement du firmware ne change, pas de smoke test. `DEBTS.md` : trois dettes ouvertes (analyse non constatée, informatif, garde Sonar : exclusions non gardées). Hors cible : le commentaire du cache de `esp32-build` donne 2 294 Mo au lieu de « plusieurs centaines de Mo ».

**Condition de réouverture** — première analyse réussie (lire couverture et fichiers analysés) ; une version de l'action ou du scanner qui change ses entrées ; un faux positif récurrent dû aux inclusions manquantes (alors `compile_commands.json`) ; un troisième job dans `ci.yml`.

**À challenger** — format générique plutôt que `sonar.cfamily.gcov.reportsPath` ; métrique `line` contre le défaut de gcovr ; AutoConfig plutôt qu'une base de compilation ; `src/fonts/*.h` (tables générées) analysés sans exclusion ; `sonar.sources=lib,src` mais couverture filtrée sur `lib/` (aucune donnée de couverture pour `src/`) ; une analyse cassée laisse le job vert.

## #96 — chore(build): enable the compiler warnings and fail on them

**Contexte** — Seul `-Werror=switch` était actif (`[env]` de `platformio.ini`) : un avertissement de `-Wall -Wextra` ne se voyait pas, et le build `esp32` n'émettait que sept avertissements, tous dans `TAMC_GT911` (dette « Avertissements du build `esp32` »). Aucun CA de CDC (outillage). Dernier numéro relu : #95.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **Flags** : `-Wall -Wextra -Werror`, rien d'autre (`-Wpedantic`, `-Wshadow`, `-Wconversion` : YAGNI) ; `-Werror=switch` reste dans `[env]`.
- **Portée : liste blanche de chemins** — `src/`, `lib/` et `test/`, dans `native` et `esp32`. Le script `scripts/compiler-warnings.py`, déclaré `extra_scripts = pre:scripts/compiler-warnings.py` dans `[env]`, ajoute un middleware de build (`env.AddBuildMiddleware`) qui ajoute les trois flags à `CCFLAGS` de l'objet quand le premier dossier du chemin source, relatif à la racine du projet, est l'un des trois. Les bibliothèques tierces (`.pio/libdeps/`) et le framework gardent leurs flags : leurs avertissements restent des avertissements. Liste blanche plutôt que liste noire des tiers : une nouvelle bibliothèque tierce ne casse pas la CI.
- **`build_flags` global écarté** : PlatformIO 6.2.0 applique `BUILD_FLAGS` à l'environnement global et chaque bibliothèque compile dans un `env.Clone()` (lu dans `piobuild.py` et `piolib.py`) : `-Werror` ferait échouer la CI sur `TAMC_GT911.cpp`, code qui n'est pas le nôtre.
- **`build_src_flags` écarté** : il ne couvre que `src/`, alors que `lib/` (dix dossiers) est compilé comme des bibliothèques.
- **Script `pre:`, pas `post:`** : les sources sont collectées pendant `BuildProgram`, que le script de la plateforme appelle avant les scripts `post:`.
- **Chemin recalculé, pas le motif de `AddBuildMiddleware`** : le motif est comparé à `node.srcnode().get_path()`, qui est **absolu** sous PlatformIO 6.2.0 (constaté en CI : `src/*`, `lib/*` et `test/*` ne correspondaient à rien, le premier run, 46143999844, était vert sans effet). Le script calcule `os.path.relpath(node.srcnode().abspath, $PROJECT_DIR)` et teste son premier dossier.
- **Constats corrigés** (15, tous dans `test/`, aucun dans `src/` ni `lib/`) : 14 `-Wmissing-field-initializers` dans `test_font_metrics_reader.cpp` (`FakeFont` : `range_num` et `range` reçoivent un initialiseur par défaut) et 1 `-Wsubobject-linkage` dans `test_lcd_renderer.cpp` (`ChangingScreenCase` sort de l'espace de noms anonyme). Run rouge 46144556437 (`native-tests` : 15 ; `esp32-build` : aucun), run vert 46144809947. Le chemin relatif lève `ValueError` sous Windows si le fichier et le projet sont sur deux lecteurs : le nœud est alors laissé inchangé (simulé avec `ntpath.relpath`, non testable sur la CI Linux). Aucun code de production touché, aucun changement du binaire (Flash 1 235 383 octets, RAM 50 892, comme avant).

**Classes exemptées par le framework : forcées** (décision d'Olivier, 2026-11-28) — les flags du framework Arduino (`CFLAGS` et `CXXFLAGS`, imprimés en CI, run 46145527173) contiennent `-Wno-error=unused-variable`, `unused-function`, `unused-but-set-variable`, `deprecated-declarations`, `uninitialized`, `maybe-uninitialized`, `array-bounds`, `extra`, et `-Wno-unused-parameter`, `-Wno-sign-compare`, `-Wno-missing-field-initializers`, `-Wno-write-strings`, `-Wno-enum-conversion` : `-Wno-error=<classe>` l'emporte sur `-Werror`, d'où un garde-fou d'abord partiel sur `esp32` (la mutation par variable inutilisée dans `src/` passait, run 46145066366). Le script force donc, après le framework, `-Werror=<classe>` pour les huit premières, `-Wsign-compare` et `-Wmissing-field-initializers`. Ordre vérifié dans `$CXXCOM` imprimé en CI (run 46146768990) : `$CXXFLAGS` du framework, puis `$CCFLAGS` (les nôtres) ; le dernier flag gagne. Même liste sur `native`, sans effet de bord (run vert). **Exception** : `-Wunused-parameter` n'est pas forcé : 33 erreurs dans les en-têtes de LovyanGFX inclus par `src/main.cpp` (même run). Exception validée par Olivier le 2026-11-28 (réponse « A » : l'accepter telle quelle, avec la dette nommée ; l'option « session `chore(build)` qui passe les en-têtes de LovyanGFX en `-isystem` puis force la classe sur `esp32` » n'est pas retenue pour l'instant). `-Wno-write-strings` et `-Wno-enum-conversion` non forcés (non demandés). Inventaire sans `-Werror` (run 46147069286) : aucun constat de ces classes dans `src/` ni `lib/`, seulement LovyanGFX (`-Wunused-parameter`) et `TAMC_GT911`. Aucune correction de code n'a été nécessaire.

**Preuve par mutation** (commits `spec:`, jetables) — une variable inutilisée et une instruction sans effet dans un fichier de chaque dossier. `native-tests` rouge : `lib/serialization/MessageDeserializer.cpp` et `test/test_utf8/test_utf8.cpp` (run 46145527173). `esp32-build` : `-Wunused-value` bloque dans `src/ArduinoClock.cpp` (run 46145303970) puis dans `lib/serialization/MessageDeserializer.cpp` (run 46145527173 ; `scons` s'arrête au premier objet en échec). Après le forçage, une variable inutilisée dans `src/ArduinoClock.cpp` fait échouer `esp32-build` (`-Werror=unused-variable`, run 46147590895 ; elle passait au run 46145066366), puis retrait, run vert 46147800364. `test/` n'est prouvé que dans `native-tests`, `src/` que dans `esp32-build`. Les deux premiers `red:` (f6da8f1, fe9a324) n'étaient pas rouges : motif sans effet (run 46143999844), puis sonde (run 46144333770).

**Conséquences** —
- `DEBTS.md` : « Avertissements du compilateur limités à `-Werror=switch` » soldée (supprimée) ; « Avertissements du build `esp32` : `TAMC_GT911` seulement » réécrite (les sept restent visibles, hors portée) ; trois dettes ouvertes (`-Wunused-parameter` coupé sur `esp32`, version de GCC, en-têtes tiers non `-isystem`).
- Un nouvel avertissement dans notre code casse la CI ; aucun comportement du firmware ne change, pas de smoke test.
- Le build `esp32` ne grossit pas : Flash 1 235 383 octets (94,3 %), RAM 50 892 octets (15,5 %), identiques à la référence.

**Condition de réouverture** — une montée de PlatformIO (`piobuild.py`, `AddBuildMiddleware`, chemin des nœuds) ; une session qui change le framework ou la plateforme `esp32` (flags exemptés) ; un nouveau dossier de code sous la racine (l'ajouter à `OUR_FOLDERS`) ; une classe d'avertissement voulue en plus ; l'option « `-isystem` pour LovyanGFX » est choisie, ce qui permettrait de forcer `-Wunused-parameter` sur `esp32`.

**À challenger** — script maison plutôt qu'une option de PlatformIO (aucune n'existe qui sépare `lib/` des tiers) ; chemin recalculé à la place du motif de `AddBuildMiddleware` ; forçage des classes exemptées (décision d'Olivier) et exception `-Wunused-parameter` (LovyanGFX) ; `-Werror` sur les en-têtes tiers non `-isystem` ; dépendance à la version de GCC ; correction de `FakeFont` par initialiseurs par défaut plutôt que huit `0, nullptr` explicites ; `ChangingScreenCase` dans un espace de noms nommé `lcd_renderer_test` plutôt que `static`/`const` ; mutation non automatisée (aucun test de la garde en CI).

## #97 — chore(ci): keep the actions up to date

**Contexte** — Les quatre actions de `ci.yml` (`actions/checkout`, `actions/setup-python`, `actions/cache`, `SonarSource/sonarqube-scan-action`) étaient référencées par tag majeur, sans rien qui les tienne à jour ni qui les fige (dette « Actions non épinglées », décisions #93 et #95). Aucun CA de CDC (outillage). Dernier numéro relu : #96.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **Dependabot, écosystème `github-actions` seul** : `.github/dependabot.yml`, une entrée, `directory: "/"`, hebdomadaire le lundi à 06:00 (`Europe/Paris`), `open-pull-requests-limit: 3`, `cooldown.default-days: 7`, `commit-message.prefix: "chore(ci)"`, libellés par défaut (pas de `labels`, ni `assignees` ni `reviewers`).
- **Groupement** : un groupe `actions-minor-and-patch` (`patterns: ["*"]`, `update-types: ["minor", "patch"]`) ; les mises à jour majeures ne sont pas groupées, une PR chacune. Avec la limite de 3 : au pire un groupe et deux majeures.
- **Épinglage par SHA complet** des quatre actions, commentaire de version sur la même ligne (`# v5`, que Dependabot met à jour). Les SHA sont ceux que la CI a exécutés sur `main` le 2026-11-28 (journal du run 46150811786, « Download action repository … (SHA:…) ») : `checkout` `fbc6f39…`, `setup-python` `ece7cb0…`, `cache` `caa2961…`, `sonarqube-scan-action` `c7ee0f9…`. Aucune version nouvelle n'est introduite.
- **Notice de l'étape `sonar-token`** : une ligne modifiée pour rester vraie sur une PR Dependabot (« pull request from a fork or from Dependabot, or secret not set yet »).
- **Écartés** : les écosystèmes `pip`, `npm`, `docker` (aucun manifeste correspondant : YAGNI) ; un secret Dependabot `SONAR_TOKEN` (le code d'une action mise à jour s'exécuterait avec ce jeton) ; un fichier `requirements` pour PlatformIO et gcovr dans cette session (voir la dette) ; `semver-*-days` du `cooldown` (support non vérifié pour les actions) ; un `labels` explicite.

**Lu** (documentation GitHub, 2026-11-28 ; non vérifié par une exécution) —
- `github-actions` ne met à jour que les références `propriétaire/dépôt@version` (tag ou SHA) ; il ignore les actions locales (`./…`) ; `docker://` n'est pas géré ; un commentaire de version sur la même ligne qu'un SHA est mis à jour.
- `pip` lit des fichiers de dépendances, absents ici ; PlatformIO ne figure pas dans la liste des écosystèmes. Ce que Dependabot ne couvre pas est détaillé dans DEBTS.md, « Dépendances flottantes ».
- Un workflow déclenché par Dependabot sur `pull_request` ou `push` reçoit un `GITHUB_TOKEN` en lecture seule et seulement les secrets Dependabot : `SONAR_TOKEN` (secret Actions) y est vide, `sonar-token` n'écrit pas `present=true` et l'étape « Analyse with SonarQube Cloud » est sautée. `permissions: contents: read` de `ci.yml` est déjà minimal.
- `commit-message.prefix` : Dependabot insère « : » après un préfixe qui finit par une lettre, un chiffre ou une parenthèse fermante ; les titres de PR suivent le message de commit. `cooldown.default-days` (1 à 90) retarde la reprise d'une version nouvelle, GitHub Actions est dans la liste des écosystèmes compatibles ; sans configuration, Dependabot applique 3 jours.

**Constaté** — `dependabot.yml` passe `check-jsonschema --builtin-schema vendor.dependabot` (v0.40.0) ; quatre mutations (`interval`, nom de clé, type de `default-days`, valeur d'`update-types`) le font échouer. `ci.yml` passe `--builtin-schema vendor.github-workflows` et se parse en YAML ; son diff se limite aux sept lignes `uses:` et à la notice. La CI de la PR est le juge de l'épinglage (mêmes SHA dans le journal, couverture, taille du build). **Non constaté** : tout ce que fait Dependabot (lecture du fichier, titres, groupement, libellés, mise à jour des `# vN`) ; voir la dette « Dependabot : première exécution non constatée ». Les alertes et mises à jour de sécurité Dependabot sont désactivées dans les réglages du dépôt (lu via l'API le 2026-11-28) : seules les mises à jour de version agissent.

**Conséquences** —
- `DEBTS.md` : « Actions non épinglées » soldée (supprimée) ; « Dépendances flottantes » réécrite (ce que Dependabot ne couvre pas) ; deux dettes ajoutées (« Dependabot : première exécution non constatée », « Les PR Dependabot ne sont pas analysées par SonarQube Cloud »).
- Les PR de Dependabot sortent du régime « une session = une PR » et des branches `session/…` ; leurs titres `chore(ci): bump …` décrivent un mécanisme, ce que CLAUDE.md déconseille. CLAUDE.md et `docs/method/WORKFLOW.md` ne sont pas modifiés (copies identiques entre dépôts) : une session `docs(workflow)` est à proposer.
- Au plus une PR de groupe par semaine, et un run `esp32-build` de plus de 15 min par PR. Le comportement du firmware et de la CI à l'exécution ne change pas ; pas de smoke test.

**Condition de réouverture** — la première PR Dependabot (constater titre, groupement, libellés, commentaires) ; une action change de comportement sous un tag ; une montée de PlatformIO (décision #93) ou un manifeste Python qui ouvrirait l'écosystème `pip` ; l'analyse Sonar devient bloquante (décision #112 du hub) ; le bruit des PR hebdomadaires devient gênant (passer au mensuel).

**À challenger** — SHA pour les quatre actions (seule `sonarqube-scan-action` porte un secret, mais l'homogénéité est gratuite avec Dependabot ; contre : diffs plus opaques ; épingler par SHA un tag qui bouge reste une copie à un instant, d'où le suivi par Dependabot) ; hebdomadaire plutôt que mensuel (quatre actions : le mensuel ferait moins de bruit) ; groupe minor+patch et majeures isolées ; limite de 3 PR ; préfixe `chore(ci)` ; `cooldown: default-days: 7` ; pas de secret Dependabot `SONAR_TOKEN` ; pas de `requirements` pour PlatformIO et gcovr ; notice Sonar modifiée.

## #98 — chore(native): compile the native tests as C++17

**Contexte** — `[env:native]` ne fixait aucun `-std` : le standard était celui du compilateur, alors que l'env `esp32` force `-std=gnu++17` (décision #39). La dette « Tests natifs : l'environnement `native` compile en C++14 sur Windows » le disait. Constaté par Olivier sur son PC Windows : `g++.exe (tdm64-1) 10.3.0`, dont le standard par défaut est gnu++14 (lu, non vérifié sur ce compilateur). La CI (Linux, `ubuntu-26.04`) est verte parce que son GCC compile en C++17 par défaut : elle ne pouvait pas voir le défaut. Aucun CA de CDC (outillage). Dernier numéro relu : #97.

**Décision** (périmètre validé par Olivier, 2026-11-28) —
- **`[env:native]` seul** gagne `-std=gnu++17` dans `build_flags`, avec un commentaire de deux lignes. `[env:esp32]` n'est pas touché : la ligne de build de la cible reste celle de #39.
- **`gnu++17` plutôt que `c++17`** : même dialecte que l'env `esp32`, pour que les deux envs compilent le même code dans le même langage.
- **`[env]` commun écarté** : il changerait la ligne de build `esp32`, que seule une session dédiée peut constater (pas de `pio` dans l'espace de la session).
- **Aucun `static_assert(__cplusplus >= 201703L)` ajouté** : sur la CI il ne mord pas (le GCC du runner est déjà en C++17) ; sur Windows, googletest 1.17 refuse déjà un standard inférieur à C++17 (« C++ versions less than C++17 are not supported »). Il n'apporterait rien que le rouge/vert et cette erreur ne donnent pas (YAGNI). `ci.yml` n'est pas modifié : le drapeau n'apparaît pas dans le journal (`pio test -e native` sans `-v`), ce que la CI prouve est dit plus bas.

**Preuve par cycle** (PR #157) —
- `red:` `-std=gnu++14` sur `[env:native]` : run 46156316130, job `native-tests` (141013642410) rouge, les 28 suites `ERRORED`. Journal : 204 lignes « C++ versions less than C++17 are not supported » (`gtest-port.h:273`, googletest 1.17.0 installé par PlatformIO) et, dans le code du projet, « `std::optional` is only available from C++17 onwards » (54 lignes), `std::holds_alternative` (10), `std::variant` (8), `std::visit` (5), `std::nullopt` (4). Rouge pour la bonne raison, mais googletest 1.17 la masque en partie : toutes les suites tombent, même celles dont le code n'a pas besoin de C++17. `esp32-build` (141013642226) vert, comme attendu.
- `green:` `-std=gnu++17` : run 46156574397, `native-tests` (141014437028) et `esp32-build` (141014437269) verts ; 869 tests sur 869 ; couverture de `lib/` 96,9 % (1075 sur 1109), inchangée par rapport à `main` (run 46154748770, job 141008821097) ; Flash 94,3 % (1 235 383 octets) et RAM 15,5 % inchangés ; Sonar : « ANALYSIS SUCCESSFUL » et « Detected standards: auto-c++23=13 », identiques à `main` (AutoConfig, il ne lit pas `platformio.ini`). La note de qualité C/C++ (88,55 sur `main`) n'est pas dans le journal : non relevée.

**Constaté (localement, hors dépôt)** — suites compilées à la main (flags de `compiler-warnings.py` : `-Wall -Wextra -Werror` et les classes forcées sur `lib/` et `test/`, tiers en `-isystem`, `-O0`), g++ 13.3, g++ 10.5 (installé à part : pas le TDM-GCC 10.3 d'Olivier) et clang++ 18.1 :
- **`-std=gnu++14`, googletest 1.14** (le dernier qui accepte C++14) : 17 suites sur 28 compilent et passent (279 tests, mêmes nombres qu'en gnu++17), 11 échouent, identiques avec les trois compilateurs : `test_connection`, `test_deserialization`, `test_lcd_renderer`, `test_local_feedback`, `test_retaining_screen`, `test_screen_presenter`, `test_session`, `test_startup`, `test_tappable_zones` (`std::optional` ou `std::variant`), `test_rendering` (compile, mais l'édition de liens échoue : `DisplayState::NoZone`, `static constexpr` utilisé par adresse, inline seulement depuis C++17) et `test_text_layout` (variable `inline`, `-Wc++17-extensions` que `-Werror` transforme en erreur ; sans `-Werror` elle passe : 10 échecs). Aucune des 17 autres ne change entre 14 et 17.
- **`-std=gnu++17`** : 28 suites sur 28 compilent sans aucun avertissement et passent, 869 tests, avec g++ 13, g++ 10.5 et clang++ 18.
- **`-std=gnu++14` avec googletest 1.17.0** (celui de la CI) : 0 suite sur 28 (googletest refuse C++14).
- **`-std=gnu++20` et `-std=gnu++23`** (googletest 1.14 et 1.17.0) : g++ 13 et clang++ 18 compilent les 28 suites sans avertissement, 869 tests passent. g++ 10.5 : `gnu++20` passe (28 suites, 869 tests) ; `gnu++23` est refusé (« unrecognized command-line option '-std=gnu++23' »). Aucun cas qui casse.

**Lu** — `<optional>` et `<variant>` existent en `-std=gnu++17` sous g++ 10.5 (sonde compilée). Que TDM-GCC 10.3 se comporte comme g++ 10.5 de Linux (bibliothèque standard, mingw) n'est pas vérifié. Le support C++20 de GCC 10 est partiel et `-std=gnu++23` n'y existe pas (constaté à l'instant, 10.5) ; la raison est la date du compilateur, pas le dépôt.

**Non vérifié** — `pio test -e native` sur Windows (comportement sous TDM-GCC 10.3) : à constater par Olivier après la fusion (voir la PR). Pourquoi 9 suites seulement échouaient à Windows le 2026-11-23 alors que googletest 1.17 refuse C++14 : sa copie locale de googletest était peut-être plus ancienne (hypothèse non vérifiée). Le standard effectif de l'env `esp32` (le framework peut poser son propre `-std`, que le `-std=gnu++17` de `build_flags` et le `build_unflags` ne couvrent peut-être pas) : le journal du build ne le montre pas (pas de `-v`), seule une session dédiée avec la CI le relèverait. Le passage de `esp32` en C++20 : non mesuré (toolchain xtensa-esp-elf 14.2.0, framework 3.3.12, LovyanGFX 1.3.0, WebSockets, TAMC_GT911 compilés avec les mêmes drapeaux, Flash à 94,3 %).

**Conséquences** —
- `DEBTS.md` : « Tests natifs : l'environnement `native` compile en C++14 sur Windows » est **soldée** (supprimée) : la CI prouve que le drapeau agit (red/green) ; le reste est le constat de Windows, en condition de réouverture ci-dessous. Aucune autre dette touchée ni aggravée ; la dette « Contournements de `std::optional` devenus inutiles » reste telle quelle (`NoZone` ne casse que sous C++14).
- La CI ne voit toujours pas le drapeau dans le journal et ne le gardera pas : retirer `-std=gnu++17` laisserait la CI verte (GCC du runner en C++17) ; seul Windows le verrait.
- Comportement du firmware inchangé, pas de smoke test.

**Condition de réouverture** — `pio test -e native` sur le PC d'Olivier après la fusion : un échec (suite qui ne compile pas, « only available from C++17 onwards » toujours présent) rouvre la décision ; un passage à C++20 sur `native` ne se discute que si le GCC de ce PC passe à 13 ou plus (ou si TDM-GCC est abandonné), et pas avant qu'une session dédiée ait constaté le build `esp32` en C++20 (les deux envs gardent le même standard) ; une montée de googletest qui relèverait le plancher (au-delà de C++17) ; une montée de PlatformIO ou de la toolchain `esp32`.

**À challenger** — « C++17 maintenant, C++20 plus tard » : constaté, tout le dépôt compile et passe en C++20 et C++23 avec g++ 13 et clang++ 18, mais le g++ 10.3 de Windows exclut C++23 et rend C++20 risqué (support partiel, lu), et les deux envs doivent garder le même standard : C++17 est donc le plus haut standard commun sûr, C++20 reste à gagner côté `esp32` (non mesuré) et côté Windows ; `gnu++17` plutôt que `c++17` ; `[env:native]` plutôt que `[env]` ; effet nul sur la couverture et sur Sonar (AutoConfig) ; googletest flottant (`^1.17.0`, installé par PlatformIO) fixe déjà C++17 comme plancher ; compilation à la main : g++ 10.5 de Linux n'est pas TDM-GCC 10.3, et mes flags reproduisent `compiler-warnings.py`, pas PlatformIO ; rouge masqué en partie par googletest 1.17.

## #99 — docs(specs): frame the first real game on the buzzer

> **Remplacée en partie par #246** (2026-12-21) : le chrono du buzzer est rouvert (friction F1 de l'étude d'ergonomie du 2026-12-18) ; les CA repoussés ici sont réécrits. Le reste de la décision tient.

**Contexte** — Jalon commun « première partie réelle » : un seul buzzer physique joue une partie complète (10 questions, 7 QCM et 3 SPEED créées par un script) contre le hub réel, piloté par l'écran Angular, jusqu'au classement final. Le hub a livré son jalon « première partie jouable » (décisions hub #116 à #156) : il émet maintenant vers un buzzer `question_title`, `question_choices`, `question_open`, `answer_received`, `buzz_accepted`, `buzz_locked`, `buzz_invalidated`, `buzz_unlocked`, `timer_end`, `question_result` et `game_completed` (`src/websocket/ws-route.ts`, lu le 2026-11-30). Les US-FW de rendu, rédigées le 2026-11-22, le supposaient muet.

**Décision** (choix d'Olivier, 2026-11-29 et 2026-11-30, tous sur la recommandation de Claude) —
- **Pas de chrono sur le buzzer** dans le jalon : il vit sur l'écran Angular. US-FW-011 CA-3 (partie chrono), CA-7, CA-8, CA-15 et US-FW-012 CA-3, CA-4, CA-16 sont repoussés ; `time_limit` et `started_at` restent ignorés.
- **Bouton rouge** branché par Olivier ; cadrage firmware maintenant, code firmware après le jalon Angular.
- **« Question terminée »** s'affiche pour un joueur qui n'a pas buzzé (US-FW-013 CA-9, inchangé).
- **Un seul buzzer physique** pour la première partie.
- **`participant_name` de `buzz_locked`** en dette, rouverte au deuxième buzzer (jamais reçu avec un seul buzzer).
- **Tranches firmware** après ce cadrage, dans cet ordre, les trois attendent Angular : `feat(rendering): show the final ranking when the game is completed`, `fix(rendering): tell a player who did not buzz that the question is over`, `chore(scripts): play a whole game against the real hub`.
- Le cadrage est consigné dans `docs/specs/JALON-premiere-partie-reelle.md` (tableau message par message, CA nécessaires et repoussés, constats A1 à A9).

**Conséquences** —
- Les trois questions « partie jouée » de la session sont tranchées par #100, #101 et #102.
- `DEBTS.md` : la dette « jamais émis par le hub » est réécrite ; constats A1 à A9 et surplus S1 à S5 inscrits avec leur condition de réouverture.
- Aucun code, aucun `fake-hub.ps1` touché : la session est `docs`.

## #100 — docs(specs): frame the first real game on the buzzer, final ranking

**Contexte** — US-FW-018 supposait deux messages, `final_ranking` puis `game_end`, et deux déclencheurs du maître du jeu (constat 2, décision #37). Le hub émet **un seul** message de fin, `game_completed` (`ranking` : `rank`, `participant_name`, `cumulative_score`, `total_time_ms`), à tous les buzzers connectés, par `trigger_next_question` après la dernière question (US-011 CA-31). Le firmware ne le connaît pas : type inconnu, écran inchangé, aucun désarmement.

**Décision** (choix d'Olivier, 2026-11-30, recommandation de Claude) —
- **Un seul écran à `game_completed`** : le podium de 1 à 3 marches, en-tête « Classement final », sans minuterie, buzzer désarmé (US-FW-018 CA-1 à CA-7, CA-9 sur `game_completed` ; lecture du tableau `ranking`).
- **`game_end` et « Merci d’avoir joué ! » repoussés** (US-FW-018 CA-8 et CA-10), en dette, avec une condition de réouverture : un message et un déclencheur côté hub et Angular.
- **Écartés** : une minuterie du firmware du podium vers K3 (contredit #37, demande une horloge absente) ; K3 seul sans classement (perd le podium).

**Conséquences** —
- US-FW-018 réécrite : `final_ranking` devient `game_completed`, constats 2, 4 et 7 mis à jour ; le titre du fichier reste.
- Précise #37 (« K3 vient à la suite de K2 ») : sans déclencheur, le podium reste jusqu'au prochain message.
- Place du joueur : toujours bloquée (message identique pour tous, constat 1) ; sans effet avec un seul participant.
- Écart de code : aucun CA n'est implémenté ; tranche `feat(rendering): show the final ranking when the game is completed`.

## #101 — docs(specs): frame the first real game on the buzzer, reset the mode at each question

**Contexte** — La décision #45 fait ignorer un message d'armement par un buzzer déjà armé ; la décision #46 fait que `question_result` ne désarme pas (YAGNI). Le code actuel : `OnQuestionOpen` et `OnQuestionChoices` n'arment que depuis Inerte (`ArmFromInert`), `OnLinkEstablished` ne touche pas au mode. Avec un hub qui émet maintenant ces messages, un `timer_end` perdu pendant une coupure, une partie abandonnée en pleine question (`DELETE` : aucun message aux buzzers) ou un mode armé conservé à la reconnexion (US-FW-015 CA-4) laissent le buzzer armé : le `question_choices` suivant est ignoré, aucune zone ne s'affiche, le joueur est bloqué.

**Décision** (choix d'Olivier, 2026-11-30, recommandation de Claude) —
- **Chaque question remet le buzzer à zéro** : `question_title` désarme ; `question_open` désarme puis arme en SPEED, **même déjà armé**, et est toujours rendu ; `question_result` et `game_completed` désarment. Sans effet sur un buzzer Éliminé.
- **Inchangé** : `question_choices` et `buzz_unlocked` n'arment que depuis Inerte (US-FW-002 CA-2 restreint à ces deux messages).
- **Écartés** : seuls `question_result` et `game_completed` désarment (ne couvre pas l'abandon : aucun résultat n'arrive) ; ne rien changer (dette, sortie par redémarrage du buzzer).

**Conséquences** —
- **Remplace** en partie #45 (armement hors Inerte pour `question_open`) et #46 (« `question_result` ne désarme pas ») ; les deux sont marquées dans leur en-tête, sans réécriture de leur texte.
- US-FW-002 CA-2 réécrit et CA-11 ajouté ; US-FW-003 CA-1 précisé et CA-12 ajouté ; US-FW-011 CA-6 réduit à un second `question_choices` ; US-FW-012 CA-13 réécrit (`question_open` toujours rendu) ; US-FW-004 CA-5 : `question_title` et `question_result` quittent la liste des messages sans effet ; US-FW-013 CA-12 corrigé.
- Écart de code, en dette : dispatcher, `BuzzerBehavior::OnQuestionOpen`, `ScreenPresenter`, et les tests qui figent l'ancien comportement (`KnownTypeWithoutEffectOnTheModeTest`, `McqArmedBuzzerIgnoresQuestionOpen`, `ArmingOpeningMessage*`).
- Tranche `fix(game): reset the buzzer at the start and at the end of a question` **proposée**, pas ajoutée au lot : elle doit précéder le jeu réel si une coupure ou un abandon est possible.

## #102 — docs(specs): frame the first real game on the buzzer, result of a question

**Contexte** — Le hub envoie `points_earned` et `cumulative_score` dans `question_result` ; le firmware ne les lit pas (`HubMessage` n'a pas de champ) et n'affiche ni verdict ni points en MCQ. US-FW-013 spécifiait un gain « Validé · +N pts » (CA-7) et un double cadre sur la zone fausse du joueur (CA-4), non implémentés.

**Décision** (choix d'Olivier, 2026-11-30, recommandation de Claude) —
- **Rien de plus sur le buzzer** : MCQ, la bonne réponse mise en évidence et « Bonne réponse : B / Votre réponse : C » ; SPEED, « Validé », « Raté » ou « Question terminée » (CA-9, décision 3 du jalon). Les points se lisent sur l'écran Angular.
- **US-FW-013 CA-4 (double cadre) et le gain de CA-7 repoussés** en dette ; `points_earned` et `cumulative_score` restent non lus.
- **Écartés** : « +N pts » en SPEED seulement (asymétrie avec le MCQ) ; verdict et points sur les deux modes (lecture de `correct` et `points_earned`, tranche plus lourde).

**Conséquences** —
- Avec un seul buzzer, « Question terminée » se produit à chaque SPEED que personne ne buzze : `timer_end` et `question_result` arrivent dans le même tour, « Trop tard » n'est pas lu (surplus S1).
- Un MCQ sans réponse reçoit `player_answer: null` : « Bonne réponse : B » seul (US-FW-013 CA-2 : le contenu est tenu, sur deux lignes aujourd’hui).
- Tranche `fix(rendering): tell a player who did not buzz that the question is over` : l'état « ce buzzer a buzzé » (US-FW-012 CA-7) et CA-9.

## #103 — fix(game): reset the buzzer at the start and at the end of a question

**Contexte** — La décision #101 fige le périmètre (chaque question remet le buzzer à zéro) ; cette session l'implémente. Quatre choix d'implémentation ne viennent pas du CDC.

**Décision** —
- **Un seul désarmement, quatre points d'entrée** : `BuzzerBehavior::Disarm()` (privé, remet le mode à Inerte) est partagé par `OnTimerEnd`, `OnQuestionTitle`, `OnQuestionResult` et `OnGameCompleted`. Chaque type garde sa méthode `On…` (convention existante : une méthode par type aiguillé, lisible au dispatcher) ; le corps est unique (DRY).
- **`OnQuestionOpen` = `Disarm()` puis `ArmFromInert(SpeedArmed)`**, littéralement « désarme puis arme » : le garde-fou existant de `ArmFromInert` (un Éliminé ne s'arme pas) est réutilisé, sans second test d'état.
- **`ScreenPresenter::ScreenFor`** : seul `buzz_unlocked` reste ignoré d'un buzzer armé ; `question_open` suit le chemin commun (rendu du titre). `LcdRenderer` n'a pas changé : il délègue au presenter et lit toujours l'état armé avant l'aiguillage (décision #5).
- **L'état « ce buzzer a buzzé » n'est pas touché** : il n'existe pas dans le code (US-FW-012 CA-7, non implémenté), il n'y a donc rien à remettre à faux. Le remettre à faux à chaque `question_open` rendu revient à la session qui l'implémente (tranche `fix(rendering): tell a player who did not buzz that the question is over`).

**Conséquences** —
- Dette « Remise à zéro du mode à chaque question » soldée (supprimée de `DEBTS.md`) ; les mentions de la remise à zéro dans les dettes « Première partie réelle » (A2, S4) et « Table de rendu §8.2 » sont mises à jour.
- Statuts de US-FW-002 CA-2 et CA-11, US-FW-003 CA-12, US-FW-004 CA-5, US-FW-011 CA-6, US-FW-012 CA-13, US-FW-013 CA-12 et US-FW-018 CA-6 (désarmement seulement ; le podium reste à faire) mis à jour.
- Non constaté sur le matériel : preuves en tests natifs seulement (aucun fichier de `src/` touché ; build `esp32` non exécuté dans cette session).

## #104 — feat(rendering): show the final ranking when the game is completed

**Contexte** — Tranche 1 du jalon « première partie réelle » (décisions #99 et #100) : à `game_completed` le buzzer montre le podium de 1 à 3 marches, sans minuterie, dans tous les modes sauf Éliminé (US-FW-018 CA-1 à CA-7, CA-9). Le désarmement existait déjà (#103). Des choix d'implémentation ne viennent pas du CDC.

**Décision** —
- **Lecture** : `MessageDeserializer::Parse` lit le tableau `ranking` pour tout type de message (comme `choices`), tout ou rien : tableau absent, vide ou non tableau, ligne non objet, `rank`, `cumulative_score` ou `total_time_ms` absent ou non entier, `participant_name` absent ou non texte : aucun classement. `HubMessage::Ranking()` rend des `RankingLine`, dans l'ordre et avec les rangs du hub ; `participant_order` n'est pas lu. US-FW-017 réutilisera ces lignes.
- **Modèle** : `PodiumScreen{title, rows}` (en-tête « Classement final », trois lignes au plus). `ScreenPresenter` ne le produit que pour `game_completed` portant un classement exploitable ; sinon `ScreenUnchanged`. Le mode armé n'est pas lu : le podium se rend armé ou non (CA-6).
- **Mise en page dans `lib/`** : `PodiumLayout` (colonnes de 250 px dans la bande de 776 px, première ligne au centre, deuxième à gauche, troisième à droite, marches de 128, 88 et 60 px, ordonnées du score, du nom et de la couronne, nom tronqué sur les 230 px utiles par les largeurs réelles). `GfxScreen::ShowPodium` ne fait que dessiner ce qu'elle rend. La troncature est extraite de `TopBarName::Fit` dans `EllipsizedText` (une seule règle pour le bandeau et le podium).
- **Coupure (CA-7)** : `RetainingScreen` retient le podium ; `DimmedScreen.podium` porte ses lignes (sans l'en-tête, que le bandeau rouge remplace), `GfxScreen::DrawDimmed` les redessine en gris.
- **Choix de session non observables dans la spec** : rayon des coins hauts des marches 12 px, rang en 38 px (la boîte d'encre de 50 px tient dans la marche de 60 px), couronne dessinée en un bandeau et trois pointes, score « N pts » sans singulier (la spec écrit « N pts »).
- **Constat 5 conservé tel quel** : un `game_completed` inexploitable laisse l'écran inchangé mais désarme ; un test de bout en bout le fige (`GameCompletedWiringTest`).
- **Non touchés** : `scripts/fake-hub.ps1` (pas de touche podium), CA-8 et CA-10 (`game_end`, en dette), la place du joueur, les couleurs, les sons.

**Conséquences** —
- US-FW-018 : CA-1 à CA-6 tenus par des tests natifs, CA-7 en partie (rien à remplacer tant que US-FW-014 n'existe pas), CA-9 implémenté et non constaté.
- Dette « Classement final et fin de partie : preuves manquantes » remplacée par « Podium : dessin jamais constaté… » ; nouvelle dette « Marge de 10 px écrite deux fois » ; mentions mises à jour dans « Table de rendu §8.2 », « Messages du hub vers les buzzers », « Classement intermédiaire », « `TappableZonesScreen` », « Flash de l'env `esp32` » et « Classements maquettés ».
- Preuves en tests natifs exécutés avec googletest 1.17.0 et ArduinoJson 7.4.3 (le registre PlatformIO est injoignable depuis la session) ; build `esp32` non exécuté, `GfxScreen` contrôlé en syntaxe seulement ; la CI de la PR (native-tests, esp32-build) fait foi. Impact flash attendu : quelques Ko sur 1 235 383 octets (94,3 %), à lire dans le build de la CI.

## #105 — chore(ci): pin the esp32 platform to the version flashed on the buzzer

**Contexte** — Le PC d'Olivier construit l'env `esp32` en espressif32 6.12.0 (framework Arduino 2.0.17, GCC 8.4 ; Flash 82,2 %, 1 077 953 octets) ; la CI le construisait en 8.0.0 (framework 3.3.12, GCC 14.2 ; Flash 94,8 %, 1 242 203 octets), parce que `platform = espressif32` n'était pas figée dans `platformio.ini`. Les quatre bibliothèques étaient identiques des deux côtés. Aucun CA de CDC (outillage).

**Décision** —
- **Plateforme figée en `espressif32@6.12.0`** : c'est ce qui est flashé sur le buzzer, la CI doit construire la même chose. La mesure de Flash de la CI redevient celle du binaire réel.
- **`src/` exclu de la couverture Sonar** (`sonar.coverage.exclusions=src/**`) : le rapport de couverture ne contient que `lib/` alors que `sonar.sources=lib,src` ; le code neuf de `src/`, dont `GfxScreen.h`, comptait pour 0 %. Les adaptateurs restent validés au smoke test (cohérent avec la #92). Le commentaire « Aucune exclusion » de `sonar-project.properties` est corrigé.
- **Porte Sonar toujours informative** (#95) : le câblage n'est pas touché.
- **Clé de cache PlatformIO inchangée** (`hashFiles('platformio.ini')`) : la modification de `platformio.ini` la change d'elle-même, un run à froid est accepté.
- **Pas de smoke test** : le comportement à l'exécution est inchangé, le buzzer tourne déjà en 6.12.0.

**Conséquences** —
- Mesure en CI sur la plateforme figée (run 46538435213, job `esp32-build` 142270479835) : Flash 82,3 % (1 078 401 octets sur 1 310 720), RAM 14,9 % (48 724 sur 327 680), toolchain xtensa-esp32s3 8.4.0, framework arduinoespressif32 3.20017.241212 (Arduino 2.0.17), aucun avertissement du compilateur dans le journal. Les mesures de 94,3 % citées plus haut dans ce fichier (#94 et suivantes) venaient de la plateforme 8.0.0 : elles restent exactes pour leur date.
- `DEBTS.md` : dette « Flash de l'env `esp32` » corrigée (82,3 %) ; la dette « Dépendances flottantes » ne cite plus la plateforme comme flottante.

## #106 — fix(rendering): tell a player who did not buzz that the question is over

**Contexte** — Tranche 2 du jalon « première partie réelle » (décisions #99 et #102) : avec un seul buzzer, un SPEED que personne ne buzze se ferme sur `timer_end` puis `question_result` (`correct: false`) dans le même tour, et le joueur voyait « Raté » alors qu'il n'avait rien tenté. US-FW-013 CA-9 veut « Question terminée » ; elle lit l'état « ce buzzer a buzzé » de US-FW-012 CA-7, que rien ne portait (dette « Deux instances de `DisplayState` »). Des choix d'implémentation ne viennent pas du CDC.

**Décision** —
- **Un état, pas trois** : seul « ce buzzer a buzzé » est retenu. Le titre et le numéro de la dernière question de rapidité (autres parts de CA-7) ne le sont pas : leurs lecteurs (en-tête, bandeaux de CA-8, CA-9 et CA-11) sont en dette dans le jalon, rien ne les réclame (YAGNI).
- **`BuzzedState`** (`lib/rendering/BuzzedState.h`) : objet concret partagé, sur le modèle de `VisibleTopBar`, que `main.cpp` passe à `ScreenLocalFeedback` (qui le pose dans `AcknowledgeBuzz`, à l'appui local, avant l'envoi) et à `LcdRenderer` (qui le lit et le remet à faux). Pas d'interface : un seul consommateur par opération, aucun second adaptateur. `DisplayState` reste sans état.
- **Transitions dans `LcdRenderer::Apply`**, après l'affichage : un `question_open` **rendu** (un message ignoré ne touche pas l'état) et un `auth_success` remettent l'état à faux. La réponse à un `auth_refresh` n'y arrive pas (`ConnectionEventHandler` la retient, US-FW-007 CA-6) ; `buzz_unlocked` ne le touche jamais.
- **Lecture** : `DisplayState::LcdTextFor(message, buzzerBuzzed)` et `ScreenPresenter::ScreenFor(message, questionArmed, buzzerBuzzed)` ; pour un SPEED, `correct: true` donne « Validé » (l'état n'est pas lu), sinon « Raté » si le buzzer a buzzé, « Question terminée » sinon. Un MCQ ne lit ni `correct` ni l'état. Le paramètre est **à faux par défaut** : un seul appelant de production le renseigne (`LcdRenderer`), et les messages qui ne le lisent pas n'ont pas à le porter.
- **Rendu** : texte plein écran, comme « Validé » et « Raté » avant. Bandeau d'état, « Bonne réponse » et réponse attendue (CA-7, CA-8, CA-11, CA-14) restent en dette (#102). Le surplus S1 (« Trop tard » invisible en SPEED sans buzz) est inchangé.
- **Écartés** : un état porté par `DisplayState` partagé par une instance unique (le rendu, le feedback et l'init créent chacun leur `ScreenPresenter`, il faudrait l'injecter partout) ; une interface par consommateur (`BuzzMarker`, `BuzzReader`) sans second implémenteur.

**Conséquences** —
- Un buzzer qui a appuyé voit « Raté », un buzzer qui n'a pas appuyé voit « Question terminée » ; limite assumée de la décision #26 : après une reconnexion en cours de question, « Question terminée » pour tous.
- **Cas non tranché par le CDC** : un `buzz` dont l'envoi échoue (US-FW-003 CA-11) réarme le buzzer sans remettre l'état à faux ; nouvelle dette « A buzzé » posé même si le `buzz` n'est pas parti (comportement littéral de « posé à l'appui local »).
- Un `question_open` à titre vide laisse l'écran inchangé (existant) : il ne remet pas l'état à faux ; le hub exige un titre.
- Dette « Deux instances de `DisplayState` » réécrite (trois états partagés soldés, trois restent) ; `DEBTS.md` : « Table de rendu §8.2 », « Écran de rapidité », « Écran de résultat », A9 mis à jour. Statuts de US-FW-013 CA-8 et CA-9, US-FW-012 CA-7 et CA-13, et tableau du jalon mis à jour.
- Preuves en tests natifs (29 suites, googletest 1.17.0 et ArduinoJson 7.4.3 ; le registre PlatformIO est injoignable depuis la session) ; `src/main.cpp` n'a gagné que le câblage de l'objet partagé : build `esp32` non exécuté, la CI de la PR fait foi ; rendu non constaté sur la dalle (smoke test).

## #107 — feat(rendering): show the question number above the choices

**Contexte** — Le hub émet désormais `question_index` dans `question_choices` (lu le 2026-11-30), et le jalon « première partie réelle » (décision #99) écarte le chrono du buzzer. US-FW-011 CA-3 (en-tête « Question N ») et CA-4 (zones sous le bandeau et l'en-tête) pouvaient donc être faites sans chrono. Le firmware lisait déjà `question_index` pour tout message (`MessageDeserializer`). Des choix d'implémentation ne viennent pas du CDC.

**Décision** —
- **L'en-tête est une donnée du modèle d'écran** : `ZonesScreen` gagne `headerText`, produit par `DisplayState::QuestionHeaderFor` (« Question N », N = `question_index` + 1 **du message `question_choices`** ; sans `question_index` entier, « Question » seul, libellé proposé par le CA). Aucun état retenu (#54 ; `DisplayState` reste sans état).
- **Une seule hauteur, partagée** : `ZonesScreen::HeaderHeight` (60 px), lue par `TappableZonesScreen` et `GfxScreen` : un seul découpage (`ZoneGrid`, #18). Sous un bandeau visible, les zones font 800 × 360 px (400 × 180 px, utiles 380 × 160 px) ; aucun point du bandeau ni de l'en-tête n'est tactile.
- **L'en-tête est réservé quel que soit son texte**, y compris sans bandeau du haut (cas mort depuis #73) : la mise en page de l'écran des propositions ne dépend pas du message.
- **Dessin** : « Question N » en Oswald 38 px, aligné à gauche (marge de 10 px), centré dans les 60 px ; pas de chrono à droite (#99). Taille et marge sont des choix de session (le CA ne les donne pas ; 38 px est la taille du bandeau de coupure).
- **Hors périmètre, inchangé** : CA-12 (les écrans après un appui local ou `answer_received` ne gardent pas l'en-tête), CA-7, CA-8 et CA-15 (chrono), l'habillage de la maquette, le débordement de 40 `¼` en 160 px (constat connu).
- **Écartés** : `headerText` retenu par `RetainingScreen` pour les écrans de CA-10 à CA-12 (c'est CA-12) ; un type `QuestionHeader` séparé (un seul consommateur, un seul texte : YAGNI).

**Conséquences** —
- Visible sur une partie jouée : après un appui, l'écran passe des zones de 180 px sous l'en-tête aux zones de 210 px sans en-tête (saut de mise en page, CA-12 non fait). `scripts/fake-hub.ps1` émet `question_choices` sans `question_index` : l'en-tête n'y porte que « Question ».
- Dette « Contrat hub : `question_index` absent de `question_choices` » **soldée** (supprimée) ; dette « Écran de question : preuves manquantes et tests à réécrire » mise à jour. Statuts de US-FW-011 CA-3 (sans chrono), CA-4 et CA-14, et du jalon (tableau § 3, § 4, § 5) mis à jour.
- Preuves en tests natifs (29 suites, googletest 1.17.0 et ArduinoJson 7.4.3 ; le registre PlatformIO est injoignable depuis la session) ; `src/GfxScreen.h` contrôlé en syntaxe contre LovyanGFX 1.3.0 (backend framebuffer) hors CI, puis compilé pour l'`esp32` par le job `esp32-build` de la CI de la PR (vert) ; dessin non constaté sur la dalle (smoke test à venir, écrit par un autre agent). Le texte de bandeau aligné à gauche est partagé avec le bandeau de coupure (`DrawLeftAlignedBandText`).

## #108 — chore(scripts): play a whole game against the real hub, framing

**Contexte** — Tranche 3 du jalon « première partie réelle » (décisions #99 à #102 ; tranches 1 et 2 livrées par #104 et #106). Le smoke test écrit pour elle est un script PowerShell lancé par Olivier ; cette session cadre la tranche avant qu'il soit écrit.

**Décision** (choix d'Olivier, 2026-12-01) —
- **Le script de smoke test est hors dépôt** : aucune entrée dans `scripts/`. Il joue une partie complète de 10 questions (6 QCM, 4 SPEED) contre le **hub réel local**.
- **Compte temporaire** : base jetable, comptes seedés avec des mots de passe générés, `src\secrets.h` sauvegardé puis restauré par le script (comme pour la PR #162).
- **Les écarts du hub** (`GET /games`, `/health`) sont **hors session**, traités après la première partie réelle.
- **Cette session ne contient que de la documentation** : ni `feat` ni `fix`, le comportement du firmware est inchangé.

**Conséquences** —
- `docs/specs/JALON-premiere-partie-reelle.md` : datation, § 1, § 2, ligne de la tranche 3 du § 5. `DEBTS.md` : mention « script hors dépôt » dans la dette « Messages du hub vers les buzzers… ».
- Aucun résultat de smoke test n'est consigné ici : la partie n'est pas jouée.

## #109 — chore(scripts): play a whole game against the real hub, two participants

**Contexte** — Le jalon (#99) disait « un seul buzzer » et le constat A5 prescrivait de créer la partie avec 1 participant. Avec un seul buzzer, `buzz_locked` et `buzz_unlocked` ne sont jamais reçus et `buzz_invalidated` ferme la question aussitôt (`docs/specs/JALON-premiere-partie-reelle.md` § 3).

**Décision** (choix d'Olivier, 2026-12-01) —
- **Un seul buzzer physique, un second buzzer simulé** par le script (client WebSocket) : la partie a **deux participants**.
- **Le vrai buzzer se connecte avant le simulé** : l'assignation se fait à `POST /start` par ordre de connexion (A1).
- **Le podium porte deux lignes** (A5).

**Conséquences** —
- Modifie « un seul buzzer » de #99 (le buzzer physique reste unique) et réécrit le constat A5 dans le jalon (§ 6) et dans `DEBTS.md`.
- Le buzzer simulé n'est pas un buzzer du dépôt : il ne prouve rien du firmware, seulement des messages que le vrai buzzer reçoit.

## #110 — chore(scripts): play a whole game against the real hub, crossed SPEED questions

**Contexte** — Le cas SPEED « un joueur est invalidé, puis un autre buzze » est une dette du dépôt Angular, jamais constatée sur le vrai hub, cause non établie (information donnée par Olivier, non relue ici). Le deuxième buzzer de #109 permet de le rejouer.

**Décision** (choix d'Olivier, 2026-12-01) — quatre SPEED croisées dans la partie de 10 questions (6 QCM, 4 SPEED ; ajout de S4 le 2026-12-02) :
- **S1** : le buzzer simulé buzze, est invalidé, le vrai buzze et est validé.
- **S2** : le vrai buzzer buzze, est invalidé, le simulé buzze et est validé.
- **S3** : le vrai buzzer buzze et est validé.
- **S4** : le buzzer simulé buzze et est validé, le vrai buzzer ne buzze pas.

**Conséquences** —
- Le vrai buzzer reçoit pour la première fois `buzz_locked` (S1), `buzz_unlocked` (S1) et `buzz_invalidated` avec d'autres joueurs (S2) : US-FW-012 CA-8 à CA-11 deviennent exerçables.
- S4 rend US-FW-013 CA-9 (« Question terminée », tranche 2, décision #106) exerçable au smoke de la tranche 2, resté à faire.
- Exerçables, pas constatés : aucun CA n'est marqué tenu par cette décision, ni la dette « Messages du hub vers les buzzers… » soldée ; la condition de réouverture de `participant_name` de `buzz_locked` (#99, deuxième buzzer) est réunie par le plan, pas par un constat (constaté ensuite : décision #111).

## #111 — chore(scripts): play a whole game against the real hub, smoke test

**Contexte** — Smoke test de la tranche 3 (cadrage : #108 à #110), joué le 2026-12-02 de 11:59 à 12:07 par Olivier : hub `main` `07a8ccc`, firmware `main` `6de6ca9`, PowerShell 7.7.0, Node 26.13.0, vrai buzzer sur COM4. Le script est hors dépôt, rien n'est poussé. Ce n'est pas une décision de conception : le résultat est consigné ici.

**Constat** —
- **Partie complète de 10 questions** (6 QCM, 4 SPEED, `time_limit` des SPEED 60 s) jusqu'à `game_completed` : 105 assertions sur 105 PASS, 0 FAIL, 0 SKIP ; 26 observations sur 26 « oui » (rendu plein écran du jalon).
- **SPEED croisés constatés sur le vrai hub** : S1 (Q3), S2 (Q6, chrono repris à `remaining_seconds` 52, `buzz_accepted` au simulé 6 s après l'invalidation du vrai buzzer), S4 (Q7, « Question terminée », US-FW-013 CA-9), S3 (Q9). US-FW-012 CA-8 à CA-11 exercés avec le rendu plein écran actuel.
- **Premier appui physique du bouton rouge en SPEED** : le hub a reçu `GAME_BUZZ_RECEIVED` du vrai buzzer (Q3, Q6, Q9) ; l'appui rouge en QCM est ignoré.
- **Libellé du réarmement** après `buzz_unlocked` : « À nouveau possible de buzzer » (hors CDC cible).
- **Trou du CDC, non tranché** : le vrai buzzer, invalidé en S2, a affiché « quiz_buzzer_02 a buzzé » quand l'autre a buzzé ; US-012 CA-16 (« tous les autres buzzers ») ne dit pas si un buzzer invalidé reçoit `buzz_locked`.
- **Premier passage (11:40 à 11:50)** : arrêt à Q6, 63 PASS, 5 FAIL. Le script avait posé une question à Olivier pendant que le chrono SPEED (30 s) courait ; la question était fermée côté hub quand le buzz du simulé est parti (`GAME_BUZZ_IGNORED`, `INVALID_STATE`). Trois observations « NON » attendaient la mise en page cible, hors jalon. Défauts du script, corrigés, partie rejouée en entier.
- **Limites** : le script ne voit pas l'écran et ne lit pas les messages reçus par le vrai buzzer (preuves indirectes : ce que le hub reçoit, son journal) ; port série capturé brut, aucune ligne interprétée ; aucun anti-rebond asserté ni observé.

**Conséquences** —
- `docs/specs/JALON-premiere-partie-reelle.md` : tranche 3 « jouée, conforme », smoke de la tranche 2 joué, § 3 et § 4 mis à jour, nouveau § 8.
- `DEBTS.md` : « Messages du hub vers les buzzers… » réécrite avec ce qui est constaté ; « Appui SPEED jamais testé » réduite à « Buzz envoyé » non constaté ; mentions périmées corrigées dans trois autres dettes. Dette « Anti-rebond du bouton rouge absent » non soldée.
- Le trou du CDC sur `buzz_locked` reçu par un buzzer invalidé relève d'une session `docs(specs)`.
- Dette « Le buzz d'un joueur après l'invalidation d'un autre en SPEED n'est pas constaté sur le vrai hub » (dépôt `quiz-live-angular`) : à reporter dans ce dépôt, voir le corps de la PR ; aucune cause n'est établie par cette partie.

## #112 — docs(specs): specify what an invalidated buzzer shows when another player buzzes

**Contexte** — Au smoke de la tranche 3 (#111, 2026-12-02), le vrai buzzer, invalidé en S2, a affiché « quiz_buzzer_02 a buzzé » quand l'autre joueur (buzzer simulé) a buzzé ; le libellé du réarmement après `buzz_unlocked` (« À nouveau possible de buzzer ») n'est pas celui du CDC cible. Relevé dans le hub (`07a8ccc`) : `buzz_locked` part à **tous les autres buzzers**, invalidés compris (`ws-route.ts:222-224`, décision hub #150 pt 4 ; un test du hub le fige, `src/index.test.ts:2657`) ; `buzz_unlocked` part aux seuls non-invalidés (`:194`, décision hub #152 pt 4) ; rien n'informe un invalidé que l'autre joueur est invalidé à son tour ; `buzz_invalidated` puis `question_result` partent dans le même tour pour le dernier joueur invalidé. Le firmware n'a pas de mémoire de l'invalidation : `buzz_locked` est rendu sans condition (`DisplayState::LcdTextFor`) et `buzz_unlocked` réarme tout Inerte (`BuzzerBehavior::OnBuzzUnlocked`). Le CDC §8.1 dit « ce buzzer est déjà passif », §8.2 « rendu inconditionnel » ; US-FW-012 CA-10 et la maquette `speed-05` disent que l'élimination reste « jusqu'au message suivant » ; la décision #46 supposait les « autres buzzers » non invalidés. Confusion de références relevée : le CA-16 de `buzz_locked` est celui de l'**US-012 du hub** ; le CA-16 d'US-FW-012 est le chrono. Contradiction relevée : US-FW-012 CA-9 (« le nom du participant n'est pas dans le protocole ») contre son en-tête (le hub émet `participant_name`, décision hub #148).

**Décision** (choix d'Olivier, 2026-12-02, tous sur la recommandation de Claude) —
- **Q1, l'invalidé garde son écran d'élimination** : `buzz_locked` est ignoré à l'écran jusqu'à `question_result` (exception à « rendu inconditionnel » du CDC §8.2). Écartés : afficher « X a buzzé » (statu quo : perd l'information, écran périmé quand X est invalidé à son tour) ; un message du hub vers l'invalidé quand X est invalidé (changement du hub).
- **Q2, firmware seul** : un drapeau « invalidé pour cette question » (**pas un cinquième mode** : un appui y est ignoré comme en Inerte), posé à `buzz_invalidated`, remis à faux à `question_open` et à `auth_success`, jamais à `buzz_unlocked` ni `buzz_locked` ; tant qu'il est posé, `buzz_locked` et `buzz_unlocked` sont sans effet (écran et mode). Aucun changement du hub. Écartés : filtre du hub seul (le firmware resterait sans mémoire) ; les deux (deux dépôts). Nommé « invalidé », pas « éliminé » (mode terminal, CDC §4.4).
- **Q3, « À nouveau possible de buzzer » est un texte provisoire déclaré** (2026-12-02), jusqu'au `feat` de l'écran d'ouverture ; US-FW-012 CA-11 cible inchangé. Écartés : « Appuie sur le bouton rouge » en texte provisoire ; retenir titre et numéro dès maintenant ; entériner le libellé comme cible.
- **Q4, CA-7 conservé** : « ce buzzer a buzzé » n'est jamais remis à faux à `buzz_unlocked` ; un perdant de course réarmé qui ne rappuie pas voit « Raté » (limite de #26 étendue). Écartés : remise à faux à `buzz_unlocked` ; distinguer par le drapeau d'invalidation.
- **Q5, « X a buzzé » affiche `participant_name`**, repli sur `buzzer_username` s'il est absent ou non textuel ; corrige la contradiction CA-9 / en-tête d'US-FW-012. Écartés : garder le compte ; afficher les deux.
- **Q6** est la conséquence de Q1 : l'invalidé n'a jamais d'écran périmé. **Q7 et H1 à H8 : constats reportés d'office**, comportement actuel écrit tel quel (dernier joueur invalidé sans écran d'élimination lu, `timer_end` et `question_result` d'un invalidé, appui rouge ignoré, reconnexion d'un invalidé, buzzers sans participant, `buzz_locked` hors contexte, R9, vocabulaire).

**Conséquences** —
- Session `docs` : aucun code, aucun test, aucun `fake-hub.ps1`. CA **exerçables, non constatés** : rien n'est constaté sur le matériel et le smoke du jalon n'est pas rejoué.
- US-FW-012 : CA-17 (nouveau), CA-9 réécrit, CA-10 et CA-11 précisés, constats reportés. US-FW-003 : CA-13 (nouveau), CA-2, CA-9, CA-10 précisés. US-FW-013 : limite de CA-8 étendue. US-FW-002 : CA-2 renvoie à US-FW-003 CA-13. CDC §6, §8.1, §8.2 ; jalon (§ 2, § 3, § 4, § 5, § 8 : le « trou du CDC » devient tranché) ; `docs/specs/README.md` ; `DEBTS.md` (« Messages du hub vers les buzzers… », « Nom du participant absent du protocole » soldée en partie pour `buzz_locked`, « Écran de rapidité : preuves manquantes », « Deux instances de `DisplayState` », nouvelle entrée « Invalidé pour la question : constats reportés »).
- Écart de code, en dette : un drapeau « invalidé » (lu par le rendu et par `BuzzerBehavior`), la garde de `buzz_locked` et de `buzz_unlocked`, la lecture de `participant_name`, les tests qui figent l'ancien rendu. Tranche proposée, hors lot : `fix(rendering): keep the elimination screen of a buzzer invalidated for the question` (jalon § 5).
- Hub : aucun écart à reporter. Information : le comportement du firmware ne dépend pas du filtre de `buzz_unlocked` ; si le hub cessait d'envoyer `buzz_locked` aux invalidés, la règle resterait vraie.
- Écrire « US-012 du hub, CA-16 » : les références nues « US-012 CA-16 » des décisions antérieures (#46, #111) désignent le hub, sans être modifiées (historiques).

## #113 — fix(rendering): keep the elimination screen of a buzzer invalidated for the question

**Contexte** — Tranche de code de la décision #112 (US-FW-012 CA-17, CA-9, CA-10 ; US-FW-003 CA-13) : un buzzer invalidé pour la question doit garder son écran d'élimination quand un autre buzzer buzze (`buzz_locked`) ou quand la question rouvre (`buzz_unlocked`), et « X a buzzé » doit afficher `participant_name`. #112 laissait un choix à la tranche : le drapeau « invalidé » est-il partagé comme `BuzzedState` ou porté par `BuzzerBehavior` ? Faits relevés dans le code : `BuzzerBehavior` est déjà le propriétaire de l'état « armé » que `LcdRenderer` lit par `ArmedModeReader` (US-FW-011 CA-6, CA-9, US-FW-012 CA-13) et c'est lui qui doit refuser d'armer un invalidé à `buzz_unlocked` ; `ConnectionEventHandler::OnMessageReceived` appelle `messageRenderer.Apply` **puis** `hubMessageDispatcher.Dispatch` (et, pour un `auth_success`, `OnLinkEstablished` après le rendu) ; l'`auth_success` qui répond à un `auth_refresh` est retenu avant le rendu et l'aiguillage.

**Décision** —
- **Le drapeau vit dans `BuzzerBehavior`** (`isInvalidated`), pas dans un objet partagé : `BuzzerBehavior` en est le seul écrivain et le premier lecteur (`OnBuzzUnlocked` n'arme pas un invalidé). Ce n'est pas un mode : `Mode` garde trois valeurs, un appui d'un invalidé est ignoré comme en Inerte.
- **Transitions** : posé par `OnBuzzInvalidated`, que `HubMessageDispatcher` aiguille depuis `buzz_invalidated` ; remis à faux par `OnQuestionOpen` et par `OnLinkEstablished` (l'`auth_success` d'une connexion ou d'une reconnexion : la réponse à un `auth_refresh` n'y arrive pas) ; jamais par `buzz_unlocked`, `buzz_locked` ni `question_result`. **Ordre prouvé** par `test_connection` (`InvalidatedBuzzerWiringTest`) : `buzz_invalidated` est rendu avant que le drapeau soit posé (son rendu « Raté » ne le lit pas), `question_open` et `auth_success` sont rendus avant sa remise à faux (ils ne sont pas gardés), le `buzz_locked` qui suit un `question_open` voit un drapeau à faux.
- **Lecture par le rendu** : `ArmedModeReader` gagne `IsInvalidated()`, lue **à un seul endroit**, au début de `LcdRenderer::Apply` : un invalidé ignore `buzz_locked` et `buzz_unlocked` en entier (aucun écran, bandeau et état « a buzzé » intacts). Aucun paramètre de plus pour `DisplayState::LcdTextFor` ni `ScreenPresenter::ScreenFor` (pas de troisième booléen).
- **`participant_name`** : `HubMessage` et `MessageDeserializer` le lisent (textuel seulement) ; `DisplayState::LcdTextFor` rend « X a buzzé » avec X = `participant_name`, sinon `buzzer_username`, sinon aucun texte (écran inchangé). Un `participant_name` textuel mais **vide** est rendu tel quel (lettre de CA-9), sans repli : constat reporté.
- **`OnBuzzLocked` sans garde** : « `buzz_locked` sans effet sur le mode » est tenu parce que l'invalidé est Inerte ; une garde de plus ne serait réclamée par aucun test du CA (YAGNI).
- **Écartés** : un `InvalidatedState` partagé sur le modèle de `BuzzedState` (un seul écrivain, `BuzzerBehavior`, qui devrait de toute façon le lire : l'objet partagé ne serait qu'un relais) ; une interface `InvalidationReader` distincte (5ᵉ argument de `LcdRenderer` : 57 constructions de test à réécrire) ; renommer `ArmedModeReader` (≈ 200 lignes de tests, voir dette) ; un cinquième mode `Invalidated` (écarté par #112) ; remettre le drapeau à faux à `question_result` (hors #112 ; inoffensif tant que `buzz_locked` et `buzz_unlocked` sont propres au SPEED) ; une garde dans `ScreenPresenter::ScreenFor` (il ne connaît ni le mode ni les messages ignorés autrement que par `questionArmed`).

**Conséquences** —
- Le rendu d'un invalidé suit CA-10 et CA-17 : « Raté » reste jusqu'à `question_result` (qui s'affiche normalement et désarme) ; `timer_end` laisse l'écran (Inerte) ; l'appui rouge n'envoie rien et ne fait aucun feedback.
- Aucun test existant n'a dû être réécrit : les attentes « Raté » et « À nouveau possible de buzzer » restent vraies (le second est un texte provisoire déclaré par #112) ; `MockArmedModeReader` gagne `IsInvalidated`.
- Hors périmètre, resté en dette : le texte en deux lignes de CA-10, le bandeau de CA-9, l'écran d'ouverture de `buzz_unlocked`, le chrono, R9. Aucun changement du hub, de `scripts/fake-hub.ps1` ni du CDC.
- Dette nouvelle : « Drapeau « invalidé » : cas hors contexte et nom » (survie du drapeau à `question_result`, `OnBuzzLocked` sans garde, nom de `ArmedModeReader`, `participant_name` vide). La survie du drapeau à `question_result` et à `question_choices` n'est pas figée par un test (revue : mutants « remis à faux à `OnQuestionResult` / `OnQuestionChoices` » survivants, nommés en dette) : #112 ne liste pas ces transitions et un test en ferait un contrat. Dette « Deux instances de `DisplayState` » : la part « drapeau invalidé » est soldée. Statuts mis à jour : US-FW-012 (CA-9, CA-10, CA-17), US-FW-003 (CA-13), US-FW-013 (limite de CA-8), jalon § 5, `docs/specs/README.md`, dettes « Messages du hub vers les buzzers… », « Nom du participant absent du protocole », « Table de rendu §8.2 incomplète », « Écran de rapidité : preuves manquantes ».
- **Non constaté sur le matériel** : le smoke de S2 est à rejouer avec le hub réel (le vrai buzzer invalidé doit garder « Raté » quand le simulé buzze, et afficher le nom du participant à un perdant de course). Preuves en tests natifs ; le build `esp32` n'a pas pu être exécuté (le registre PlatformIO est injoignable depuis la session), la CI de la PR fait foi.

**Condition de réouverture** — un smoke de S2 non conforme ; un `participant_name` vide reçu du hub ; un cinquième lecteur de l'état du buzzer par le rendu (renommer ou scinder `ArmedModeReader`) ; un hub qui envoie `buzz_locked` ou `buzz_unlocked` hors SPEED, ou qui informe un invalidé que l'autre joueur est invalidé à son tour (l'écran d'élimination ne serait plus toujours exact).

## #114 — feat(rendering): show the opening screen of a speed question

**Contexte** — Tranche de code de US-FW-012 CA-1, CA-2, CA-5, CA-7 et CA-11 (promise par #112, Q3 : le texte provisoire « À nouveau possible de buzzer » tient lieu d'écran d'ouverture « jusqu'au `feat` »). Périmètre figé par Olivier : l'écran d'ouverture **sans chrono** (CA-3, CA-4, CA-16 repoussés, #99), ni bandeaux de CA-8 et CA-9, ni deux lignes de CA-10, ni capsules. Point vérifié d'abord : **`Screen` sait-il dessiner un disque plein ?** `Screen::Display(topBar, screenModel)` ne dessine rien lui-même : il reçoit un modèle, et `GfxScreen` dessine déjà des disques pleins au pinceau de LovyanGFX (`fillCircle` : l'anneau de « Hors jeu », les points de tentative de la coupure, l'icône de liaison). Le disque du pied n'inventait donc aucune capacité : c'est un dessin de plus dans l'adaptateur, derrière une nouvelle alternative de `ScreenModel`. Des choix d'implémentation ne viennent pas du CDC.

**Décision** —
- **Un modèle d'écran** : `SpeedOpeningScreen {headerText, title, footerText}` (`lib/rendering/ScreenModel.h`), alternative de `ScreenModel`. L'en-tête réutilise `DisplayState::QuestionHeaderFor` (« Question N », N = `question_index` + 1 ; « Question » sans numéro si l'index est absent ou non entier : CA-2) ; le pied est `DisplayState::OpeningFooter()` (« Appuie sur le bouton rouge »). Le disque n'est pas une donnée du modèle : le pied de cet écran en a toujours un (le pied de « À toi ! », CA-8, n'en a pas : il aura son propre modèle ou un indicateur, avec son `feat`). Titre absent, vide ou non textuel : le titre du modèle est vide, l'écran est rendu quand même.
- **Géométrie (CA-5)** : `SpeedOpeningScreen::HeaderHeight` (60), `TitleZoneHeight` (280) et `FooterHeight` (80) ; un test fige que ces trois bandes et le bandeau du haut remplissent les 480 px de la dalle. `GfxScreen::ShowSpeedOpening` les lit.
- **Titre et numéro retenus (CA-7)** : par `LcdRenderer` seul, pas par un objet partagé comme `BuzzedState` (#106) : lui seul les écrit et les lit. Ce qui est retenu est **le dernier écran d'ouverture rendu** (`std::optional<SpeedOpeningScreen> retainedOpening`), pas le titre et le numéro séparément : « Question N » et le titre y sont déjà, et le comportement observable est celui de CA-7 (un `buzz_unlocked` re-retient l'écran qu'il vient de montrer, identique). Effacé quand un `auth_success` est **rendu** : la réponse à un `auth_refresh` n'arrive pas jusqu'au rendu (`ConnectionEventHandler`, US-FW-007 CA-6). `ScreenPresenter::ScreenFor` gagne un quatrième paramètre, `retainedOpening`, à `std::nullopt` par défaut (dette « `buzzerBuzzed = false` par défaut »).
- **`buzz_unlocked` (CA-11)** : un buzzer armé ou invalidé l'ignore toujours (#71, #113, CA-13, CA-17 : rien n'est rouvert) ; un Inerte non invalidé rend l'écran retenu. **Sans rien de retenu** (connexion tardive), le CDC dit « zone de titre vide » et ne dit rien de l'en-tête : choix de session, « Question » sans numéro, comme CA-2 pour un index absent. « Ce buzzer a buzzé » n'est jamais remis à faux (CA-7) ; le mode armé était déjà fait.
- **`question_open` toujours rendu** (CA-2, #101) : un titre vide ne laisse plus l'écran inchangé, donc remet « a buzzé » à faux (la dette qui le nommait est soldée).
- **Coupure (US-FW-015 CA-2)** : `RetainingScreen` retient l'écran d'ouverture comme dernier écran et l'atténue comme le texte plein écran qu'il remplace, **son titre seul** (`DimmedScreen{title}`), sans le pied ni la zone de 280 px : le CDC ne décrit pas l'atténuation d'un écran à pied ; dette nommée.
- **Adaptateur** (`GfxScreen`, smoke seulement) : l'en-tête et le titre comme les écrans existants, un trait sous l'en-tête (CA-15), le pied : disque blanc de 60 px, écart de 24 px (maquette `speed-01-open`, la spec ne le donne pas), libellé en 38 px, le groupe centré sur la dalle. Vérifié en syntaxe contre LovyanGFX 1.3.0 (back end framebuffer) hors CI ; jamais vu sur la dalle.
- **Nettoyage** : les branches `question_open` (le titre) et `buzz_unlocked` (« À nouveau possible de buzzer ») de `DisplayState::LcdTextFor`, devenues inatteignables, et les trois tests qui les figeaient, sont supprimées (`refactor:`).
- **Écartés** : retenir titre et numéro dans `BuzzedState` ou un objet partagé (un seul lecteur) ; un état « question ouverte » dans `BuzzerBehavior` (le rendu n'a pas à demander au mode) ; le disque comme primitive de `Screen` (une méthode de plus pour un seul client, et `Screen` ne dessine rien) ; lire `time_limit` (chrono repoussé).

**Conséquences** —
- Tests réécrits : les cas `question_open` des tests de `test_lcd_renderer`, `test_screen_presenter` et `test_connection` (`TextScreen` du titre → `SpeedOpeningScreen`), `AQuestionOpenWithoutTitleIsIgnored…` (devenu `…IsRenderedAndForgetsThatTheBuzzerBuzzed`), les deux cas `buzz_unlocked` de `MessageWithFixedTextTest` et celui de `ChangingScreenKeepsTheTopBarTest`.
- US-FW-012 : statuts de CA-1, CA-2, CA-5, CA-7, CA-11, CA-13, CA-14 et CA-15 ; README des specs ; jalon (§ 3 `question_open` et `buzz_unlocked`, § 4, § 5). Le texte provisoire de #112 (Q3) disparaît. Aucun changement du hub, du CDC ni de `scripts/fake-hub.ps1` (qui n'envoie pas `question_index` avec `question_open` : l'en-tête n'y porte que « Question »).
- Dettes : « Écran de rapidité : preuves manquantes », « Table de rendu §8.2 », « Deux instances de `DisplayState` », « `buzzerBuzzed = false` par défaut », « `TappableZonesScreen` : visiteur à repli générique », « Marge de 10 px écrite deux fois », « Messages du hub vers les buzzers » mises à jour ; « `question_open` à titre vide » soldée (supprimée) ; nouvelles : « Hauteur de l'en-tête écrite trois fois », « Coupure pendant une question de rapidité : seul le titre est atténué ».
- Preuves : tests natifs, 29 suites, 1 030 tests (1 015 avant), googletest 1.17.0 et ArduinoJson 7.4.3, compilés avec `-Wall -Wextra -Werror` ; couverture de `lib/` mesurée à 99,4 % des lignes (seuil de 96 %, #92). Le registre PlatformIO est injoignable depuis la session : ni `pio test`, ni build `esp32` exécutés, la CI de la PR fait foi. **Non constaté sur la dalle** : l'écran d'ouverture (smoke à venir, écrit par un autre agent).
- Cycle : le premier `green:` regroupe trois `red:` (présentateur, `RetainingScreen`, `LcdRenderer`) parce que l'ajout d'une alternative à `ScreenModel` casse à la compilation chaque visiteur exhaustif.

**Condition de réouverture** — un smoke dont le dessin n'est pas conforme (écart, centrage, trait) ; un `question_open` de plus de 250 caractères qui déborde de la zone ; l'écran « À toi ! » ou « X a buzzé » (CA-8, CA-9), qui réutilise la zone du titre ; un `buzz_unlocked` reçu sans titre retenu en partie jouée (l'en-tête « Question » seul) ; le chrono (CA-3), qui ajoute une donnée au modèle.

## #115 — docs(specs): specify how a long player name fits the status banner

**Contexte** — Préparation de la tranche `feat(rendering): show the turn to answer and who buzzed first` (US-FW-012 CA-8 et CA-9). CA-9 se contredisait : « X a buzzé » **sur une ligne** dans un bandeau d'état de 60 px, et « un nom long passe à la ligne ». La décision #55 avait posé « sans troncature » en supposant le nom d'un compte (« quiz_buzzer_03 ») ; depuis #112, X est `participant_name`, que le hub borne à 50 caractères (`src/games/default-game-service.ts:23`, `:111-112`), soit 58 avec « a buzzé ». Mesuré hors dépôt avec `TextLayout`, `EllipsizedText` et les avances réelles d'Oswald (`test/fixtures/OswaldRegular*Advances.h`), ligne de 780 px avec « a buzzé » (110 px en 38 px, 85 px en 30 px) : en 30 px, 31 `W`, 34 `M`, 56 majuscules ou 64 minuscules françaises tiennent ; en 38 px, 23 `W`, 26 `M`, 43 majuscules ou 48 minuscules. Un nom réaliste de 50 caractères tient en 688 px en 30 px, pas en 38 px. Un nom de 50 `W` fait 1185 px en 30 px : deux lignes, 80 px dans 60 px, un bloc qui déborde de 10 px sur le bandeau du haut et de 10 px sur la zone du titre, sans rognage (US-FW-008 CA-7) ; la spec disait « 40 px ». Piège relevé : `EllipsizedText::Fit` appliqué à « nom + a buzzé » fait disparaître « a buzzé ». La taille du texte des bandeaux d'état n'était pas donnée pour CA-8 et CA-9 ; la décision #56 fixe 30 px pour « Validé · +N pts », et `DrawTextIn` sur une bande de 60 px (hauteur utile 40 px) donne 30 px. La décision #114 a atténué l'écran d'ouverture à la coupure en titre seul centré dans la bande de 360 px, avec une dette nommée dont la condition de réouverture est « une description de CA-2 pour les écrans à pied » : mesuré, un titre d'environ 180 à 220 caractères change de taille (38 px sur 4 lignes dans 280 px, 48 px sur 5 lignes dans 360 px) et tout titre se décale d'environ 20 px.

**Décision** (choix d'Olivier, 2026-12-03, tous deux sur la recommandation de Claude) —
- **Q1, « X a buzzé » en 30 px sur une ligne, le nom tronqué par « … » seulement s'il ne tient pas** : si « X a buzzé » dépasse 780 px, la troncature porte sur **le nom seul**, dans une largeur de 780 px moins celle de « a buzzé » (85 px) ; « a buzzé » reste toujours entier. Le retour à la ligne disparaît de CA-9 ; **remplace le « sans troncature » de #55** ; la maquette `speed-04` (« tronqué s'il est trop long ») devient la cible. Le même bandeau d'état (800 × 60 px, texte centré en 30 px, une ligne) sert à US-FW-012 CA-8 et à US-FW-013 CA-7 à CA-9. Écartés : 38 px puis 30 px puis troncature (deux mesures, diverge de #56) ; 38 px fixe avec troncature (tronque dès 43 à 48 caractères réalistes) ; garder le retour à la ligne avec débordement non rogné (rare en 30 px, mais « sur une ligne » resterait contredit et le débordement mord sur le bandeau du haut et sur le titre).
- **Q2, atténuation à la coupure des écrans de rapidité** : l'écran d'ouverture (par cohérence, #114), « À toi ! » et « X a buzzé » s'atténuent en **titre seul, dans la même zone de 800 × 280 px** que l'écran vivant, sans bandeau (le rouge le remplace) ni pied. **Corrige le centrage dans 360 px de #114.** Écartés : titre seul centré dans 360 px (statu quo, décalage et changement de taille) ; titre et pied atténués (redessine « Appuie sur le bouton rouge » et son disque alors que le bouton est inactif, contre CDC §8.2).

**Constats reportés d'office** (hors partie jouée, écrits tels quels) —
- **Noms exotiques** : le hub refuse `""` mais accepte un nom d'espaces seuls ou contenant `\n` (aucun `trim`) ; aucun client n'en envoie. Le nom est rendu brut ; un `\n` coupe la ligne dans `TextLayout::Wrap` et n'est pas filtré par `EllipsizedText`. `participant_name` est toujours une chaîne côté hub : le repli sur `buzzer_username` n'est atteint que par `scripts/fake-hub.ps1`. Répond à la question restée ouverte dans le constat « Nom du participant » (« le hub peut-il envoyer un nom vide ? » : non).
- **`buzz_locked` ou `buzz_accepted` hors SPEED** : rendus sans condition ; `retainedOpening` n'est effacé que par l'`auth_success`, un titre périmé s'afficherait sous le bandeau. Le hub ne les envoie pas hors SPEED.
- **Pire cas de 250 caractères** : le titre déborde de 40 px sur le bandeau d'état et de 40 px sur le pied, sans rognage (déjà reporté, CA-5).
- **Géométrie** : bandeau d'état de 800 × 60 px à y 60, texte en 30 px ; pied de CA-8 « Réponds à voix haute » (38 px, 293 px), sans disque, centré seul sur la dalle et sur la hauteur du pied ; zone du titre de 280 px conservée sur CA-9, les 80 px du bas vides. L'épaisseur du trait et le retrait du cadre ne sont pas donnés (choix de la tranche de code).

**Déjà tranché, non rouvert** — #55 (bandeau cadré et statique, titre non atténué sous les bandeaux, écrans monochromes), #99 et #101 (pas de chrono, `question_open` toujours rendu), #106 (« a buzzé »), #112 et #113 (invalidé, `participant_name` avec repli), #114 (titre et numéro retenus), #26 et #58 (reconnexion : D4, question non restituée), US-FW-008 (caractère sans glyphe : `?`), US-FW-014 (aucune réaction sur `buzz_accepted` ni `buzz_locked`).

**Conséquences** —
- Session `docs` : aucun code, aucun test, aucun script. CA **spécifiés, non implémentés, non constatés**.
- US-FW-012 : statut, CA-5, CA-8, CA-9, CA-15, constats « Nom du participant », « Titre au pire cas » (réécrit), « Message de rapidité hors contexte », « Coupure pendant la question », sources. US-FW-015 : CA-2 et CA-11. US-FW-013 : statut et CA-7 (taille). US-FW-016 : CA-9 (renvoi). US-FW-008 : constat reporté (renvoi). CDC §8.2 : lignes `buzz_accepted`, `buzz_locked` et coupure. `JALON-premiere-partie-reelle.md` (§ 2, § 3, § 4), `docs/specs/README.md`, `DEBTS.md`.
- **Écart de code, en dette** : `ScreenPresenter`, `DisplayState`, `ScreenModel` (modèle de bandeau d'état, pied sans disque), un calcul de troncature du nom dans `lib/` (testable en natif avec les fixtures), `RetainingScreen` et `DimmedScreen` (zone de 280 px, titre seul), `GfxScreen` (bandeau, pied, `DrawDimmed`), `scripts/fake-hub.ps1` (`participant_name` long, `buzz_accepted`) ; tests à réécrire listés dans la dette « Écran de rapidité : preuves manquantes ». Les dettes « Coupure pendant une question de rapidité » (réécrite) et « Hauteur de l'en-tête écrite trois fois » (condition de réouverture remplie) sont mises à jour.
- Hub : aucun changement.

**Condition de réouverture** — un smoke dont le bandeau, la troncature ou l'atténuation ne sont pas conformes ; un nom du hub de plus de 50 caractères, d'espaces seuls ou avec saut de ligne reçu en partie jouée ; un `buzz_locked` ou `buzz_accepted` hors SPEED émis par le hub ; un chrono (US-FW-012 CA-3) qui revient dans le bandeau ; une police plus petite que 30 px.

## #116 — feat(rendering): show the turn to answer and who buzzed first

**Contexte** — Tranche de code de US-FW-012 CA-8 (« À toi ! ») et CA-9 (« X a buzzé »), CA-15 (géométrie), CA-5 (zone du titre de 280 px) et de US-FW-015 CA-2 et CA-11 (atténuation à la coupure), précisés par #115. Périmètre : un seul modèle d'écran pour les deux bandeaux, sans chrono ni bouton (hors jalon, #99) ; « Buzz envoyé » et « Raté » inchangés. Le constructeur de `LcdRenderer` est resté tel quel (57 constructions de test, #113).

**Décision** —
- **Un modèle, `StatusBannerScreen {name, text, title, footerText}`** (`lib/rendering/ScreenModel.h`), alternative de `ScreenModel` : le texte du bandeau est `name` suivi de `text` ; `name` est la partie tronquable (qui a buzzé, vide pour « À toi ! »), `text` la partie qui reste entière (« À toi ! », ou « a buzzé » **avec son espace de tête**, 85 px en 30 px : c'est la largeur que #115 donne). `title` est le titre retenu, `footerText` le pied (vide : aucun pied). `ScreenPresenter` l'émet pour `buzz_accepted` (pied « Réponds à voix haute ») et `buzz_locked` (sans pied ; `participant_name` puis repli `buzzer_username`, les deux absents : écran inchangé). `DisplayState` porte les textes (`YourTurnText`, `BuzzedSuffix`, `AnswerAloudFooter`) et dit qui a buzzé (`HasWhoBuzzed`, `WhoBuzzed`) ; ses branches « texte plein écran » de `buzz_accepted` et `buzz_locked` sont supprimées (mortes, `refactor:`).
- **Troncature dans `lib/`, mesure à l'adaptateur** : `StatusBannerText::Fit(measurer, size, name, fixedText, panelWidth)` tronque **le nom seul** (`EllipsizedText::Fit`) dans 800 − 2 × 10 − largeur de la partie fixe ; `GfxScreen` l'appelle avec son `TextMeasurer` et le modèle porte le nom entier (un test le fige). Tronquer « nom a buzzé » d'un bloc ferait disparaître « a buzzé » (piège de #115) : un mutant qui le fait est tué. Testée en natif avec `OswaldRegular30Advances.h` : nom réaliste de 50 caractères entier (688 px avec la partie fixe), nom à la limite (695 px) entier, un pixel de plus (696 px) tronqué.
- **Titre retenu** : `buzz_accepted` et `buzz_locked` **ne remplacent pas** `retainedOpening` (seul un `SpeedOpeningScreen` le fait) ; un `buzz_unlocked` qui suit redonne l'écran d'ouverture (CA-11), un invalidé garde son élimination (CA-17). Sans titre retenu : bandeau (et pied) seuls.
- **Zone du titre et pied** : `StatusBannerScreen::TitleZoneHeight` et `FooterHeight` relisent `SpeedOpeningScreen` (une seule définition de 280 et 80 px) ; la hauteur de 60 px du bandeau est une constante de plus (`BannerHeight`), **sans extraction** : dette « Hauteur de la bande de 60 px écrite plusieurs fois ». Pied de « À toi ! » : 38 px, centré seul sur la dalle et sur la hauteur du pied, sans disque.
- **Coupure** : `DimmedScreen` gagne `title` et `TitleZoneHeight` ; `RetainingScreen` atténue l'écran d'ouverture, « À toi ! » et « X a buzzé » en titre seul (`DimTitleOnly`, qui efface aussi ce que l'écran d'avant aurait atténué) ; `GfxScreen::DrawDimmed` le dessine dans la zone de 800 × 280 px à y 120, même taille et mêmes lignes que l'écran vivant. **Corrige le centrage dans 360 px de #114.** Sans titre retenu : rien d'atténué.
- **Géométrie fine (choix de session, non donné par la spec)** : cadre du bandeau en **trait de 1 px** (comme le trait sous l'en-tête de l'écran d'ouverture et celui du bandeau du haut) avec un **retrait de 2 px** (`zoneBorderInset` des zones de US-FW-011) : son bord bas est à 3 px du bas de la bande, pas à 1 px comme le trait de l'écran d'ouverture.
- **Écart de spec relevé** : #115 (et son « à écrire » de CA-9) disait « 50 `W` tronqués à 34 `W` et « … » ». Mesuré avec les avances d'Oswald 30 px : 50 `W` sont tronqués à **30 `W` et « … »** (677 px dans les 695 px laissés par « a buzzé ») ; **34 est le nombre de `M` qui tiennent entiers**, pas de `W`. Les tests posent 30 `W` ; le texte de US-FW-012 CA-9 est corrigé.
- **Filtre `?` (`GlyphFilter`)** : non spécifié pour la mesure de troncature. Comportement le plus simple : le nom est mesuré brut (le `FontMetrics` donne l'avance de `?` à tout code sans glyphe, ce que `TextLayout` dessinera) ; un code de contrôle, que le filtre supprime, est compté comme un `?` (tronqué un peu tôt). Non tranché au-delà ; dette.
- **Écartés** : un modèle par écran (« À toi ! » et « X a buzzé » ne diffèrent que par le texte et le pied) ; la troncature dans le présentateur (il n'a pas la police) ; `DisplayText` mesuré par `LcdRenderer` (nouveau paramètre de constructeur) ; extraire la constante de 60 px dans cette PR (décision de cadrage) ; un `retainedOpening` écrasé par le bandeau.
- **Reportés d'office (#115), non traités** : nom vide, d'espaces ou à `\n` rendu brut (un nom vide donne « a buzzé » dont `TextLayout` ignore l'espace de tête) ; `buzz_locked` et `buzz_accepted` hors SPEED avec titre périmé ; pire cas de 250 caractères ; `scripts/fake-hub.ps1` non étendu.

**Conséquences** —
- Revue : deux tests tautologiques (alias de la zone du titre) retirés, `DrawFooterLabel` factorise le réglage de police des pieds, la taille de 30 px sur une ligne du bandeau est figée par `StatusBannerLayoutTest`.
- Tests réécrits (ils figeaient le texte plein écran, remplacé par le CDC §8.2) : le cas `buzz_accepted` de `MessageWithFixedTextTest` (`test_lcd_renderer`, `test_rendering`), `BuzzLockedTest`, `NotInvalidatedBuzzerRenderingTest.BuzzLockedShowsTheParticipantWhoBuzzed`, `WhoBuzzedWiringTest` et les attentes « X a buzzé » de `InvalidatedBuzzerWiringTest` (`test_connection`), les trois tests `LcdRendererTopBarTest` qui prenaient « À toi ! » pour un écran quelconque, `DisplayStateTest.BuzzLocked*`, `TheConnectionLostScreenDimsTheOpeningScreenAsItsTitle` (titre seul dans la zone). Aucun test supprimé qui ne fige pas un comportement remplacé.
- Preuves : tests natifs, 29 suites, 1 061 tests (1 030 avant), googletest 1.17.0 et ArduinoJson 7.4.3, `-Wall -Wextra -Werror` ; couverture de `lib/` mesurée à 99,4 % des lignes (seuil de 96 %, #92). Mutants tués à la main, listés dans les commits `spec:`. Le registre PlatformIO est injoignable depuis la session : ni `pio test`, ni build `esp32` exécutés ; `src/GfxScreen.h` vérifié en syntaxe contre LovyanGFX 1.3.0 (back end framebuffer, rien lié ni exécuté) ; la CI de la PR fait foi.
- Statuts : US-FW-012 (CA-8, CA-9, CA-15, CA-5, CA-14), US-FW-015 (CA-2, CA-11), US-FW-013 (CA-7, bandeau partagé), `docs/specs/README.md`, jalon § 3 et § 5. Dette « Coupure pendant une question de rapidité » soldée (supprimée) ; « Écran de rapidité : preuves manquantes », « Hauteur de la bande de 60 px », « Marge de 10 px », « Table de rendu §8.2 », « Messages du hub vers les buzzers » mises à jour. « `LcdRenderer::Apply` : deux remises à zéro » inchangée (aucune troisième donnée retenue).
- **Non constaté sur la dalle** : le bandeau, le pied, la troncature réelle, l'atténuation dans la zone de 280 px (smoke à venir : script hors dépôt, hub réel).

**Condition de réouverture** — un smoke dont le bandeau, le cadre, la troncature ou l'atténuation ne sont pas conformes ; un nom du hub de plus de 50 caractères, d'espaces seuls ou avec saut de ligne ; un `buzz_locked` ou `buzz_accepted` hors SPEED ; un chrono (CA-3) qui revient dans le bandeau ; une police plus petite que 30 px ; le rendu de US-FW-013 CA-7 à CA-9, qui réutilise `StatusBannerScreen`.

## #117 — refactor(rendering): share the 60 px band height

**Contexte** — Dette « Hauteur de la bande de 60 px écrite plusieurs fois » soldée (supprimée de `DEBTS.md`). La décision #116 avait cadré de ne pas extraire la constante dans la tranche du bandeau d'état et de la laisser en dette ; la condition de réouverture (un cinquième usage) était remplie. Comportement observable inchangé : pas de smoke test, pas de nouveau test.

**Décision** —
- **Une constante, `HeaderBand::Height = 60`** (`lib/rendering/ScreenModel.h`, avant `ZonesScreen`) : la bande juste sous le bandeau du haut (en-tête des écrans, bandeau d'état, bandeau de coupure rouge qui remplace l'en-tête, en-tête du podium).
- **Les noms existants restent comme alias** (choix d'Olivier) : `ZonesScreen::HeaderHeight`, `SpeedOpeningScreen::HeaderHeight`, `StatusBannerScreen::BannerHeight`, `GfxScreen::lostBannerHeight` et `GfxScreen::podiumHeaderHeight` lisent `HeaderBand::Height`, dans le style de chaque déclaration (`static constexpr` côté `lib/`, `static const int` dans `GfxScreen`).
- **Pas fusionné, 60 par coïncidence ou autre chose** : `TopBar::Height` (le bandeau du haut), `GfxScreen::openingDiscDiameter` (diamètre d'un disque), la marche basse de `PodiumLayout::Places` (`{2, 60}`, une hauteur de marche) et `PodiumLayout::BandTop = 124` (60 + 60 + 4, laissé en dur : couplage nommé dans la dette « `PodiumLayout::BandTop = 124` : 60 + 60 + 4 écrit en dur »).
- **Écartés** : supprimer les alias (`HeaderHeight` et `BannerHeight` sont lus par `test_text_layout` et `test_screen_presenter`, dont les assertions ne changent pas dans un refactor) ; fusionner `TopBar::Height` (deux règles qui coïncident aujourd'hui, la maquette donne 44 px au bandeau du haut, #19).

**Conséquences** — `ScreenModel.h` et `GfxScreen.h` seuls ; aucun test modifié. Reste en dette, non touché : marge de 10 px, indices de police 30 px, double remise à zéro sur `auth_success`, `scripts/fake-hub.ps1`, filtre `?`.

**Condition de réouverture** — un écran dont la bande n'a plus 60 px (la hauteur ne change alors plus que pour lui : découpler cet alias) ; `BandTop` à dériver de `TopBar::Height` et `HeaderBand::Height` si le podium change de bande.

## #118 — docs(specs): frame the second milestone on the buzzer

**Contexte** — Le jalon 1 (« première partie réelle », #99 à #117) a livré une partie complète en rendu plein écran, puis les bandeaux d'état et l'écran d'ouverture de la rapidité. Il reste la mise en page cible des maquettes, en monochrome, pour l'accusé de réponse, « Buzz envoyé », l'élimination, les deux résultats et le podium. Relevé du 2026-12-03 (firmware `bcc9fce`, hub `96e8e50`) : US-FW-011 CA-14 donne l'en-tête « Question N » en 38 px alors qu'US-FW-013 CA-2 et CA-5 donnent celui du résultat en 30 px (`GfxScreen::DrawLeftAlignedBandText` dessine en 38 px) ; le trait sous l'en-tête est demandé par US-FW-013 CA-13 et US-FW-012 CA-15 mais `ShowZones` n'en trace pas ; rien ne dit ce que la coupure atténue pour les nouveaux écrans ; le gain avait été repoussé par #102 alors que le hub émet `points_earned` ; les choix de session du podium (rayon, rang, couronne) ne sont pas donnés. US-FW-013 CA-6 citait `GfxScreen::lastZoneTexts`, qui n'existe plus (la rétention est dans `RetainingScreen`).

**Décision** (choix d'Olivier, 2026-12-03, quatre questions, toutes sur la recommandation de Claude ; lot de cinq cibles validé) —
- **Q1, style des en-têtes** : tous les en-têtes de 60 px à gauche en 38 px ; un trait sous l'en-tête seulement quand rien de cadré n'est dessous (écran d'ouverture, « Buzz envoyé »), aucun au-dessus des zones. US-FW-013 CA-2, CA-5 et CA-13 corrigés en 38 px (la largeur de la ligne du résultat est estimée à environ 512 px par proportion, à mesurer). Écartés : 38 px pour la question et 30 px pour le résultat ; 30 px partout.
- **Q2, coupure** : seul le contenu est atténué (MCQ : zones et zone en évidence, sans double cadre ; SPEED : réponse attendue seule, sans « Bonne réponse » ; « Buzz envoyé » : rien ; accusé : zones et zone choisie). Écartés : tout redessiner atténué ; le bandeau rouge seul.
- **Q3, points** : « +N pts » dans le bandeau SPEED seulement (US-FW-013 CA-7), MCQ sans gain, bandeau du haut sans points ni rang, `cumulative_score` non lu. Écartés : gain aussi en MCQ ; points du bandeau du haut.
- **Q4, podium** : le constat sur la dalle juge US-FW-018 CA-2, CA-3, CA-4 et CA-9 tels qu'écrits ; les choix de session ne comptent que s'ils rendent l'écran illisible ; un écart donne un `fix(rendering)` hors lot. Écartés : juger l'allure contre la maquette ; figer d'abord les choix en CA.
- **Rouverture de #102** pour US-FW-013 CA-4 (double cadre) et le gain de CA-7 : le hub émet `player_answer`, `points_earned` et `cumulative_score`.
- **Lot** (une PR chacune, dans cet ordre, smoke dans chacune) : 1 `feat(rendering): show the recorded answer under its header` ; 2 `feat(rendering): show the sent buzz and the elimination on two lines` ; 3 `feat(rendering): show the result of an MCQ question under its header` ; 4 `feat(rendering): show the result of a speed question in a status banner` ; 5 `chore(scripts): check the podium on the panel for one to eight players`.

**Choix de Claude, à relire en PR** — l'en-tête du podium reste centré en 30 px (US-FW-018 CA-9 non modifié : « tous les en-têtes » est lu comme ceux de la question, de l'accusé, de « Buzz envoyé » et du résultat) ; les libellés « proposés » (« En attente de confirmation », « Éliminé pour cette question ») sont tenus pour validés par le lot ; la géométrie fine de « Buzz envoyé » et du double cadre est laissée à la tranche de code ; l'ordre 1, 2, 3, 4, 5 (la cible 4 dépend du bandeau d'état de #116 et de l'effacement des propositions de la cible 3).

**Conséquences** —
- Session `docs` : aucun code, aucun test, aucun script. CA **spécifiés, non implémentés, non constatés**.
- Nouveau `docs/specs/JALON-rendu-cible-de-la-partie.md` ; jalon 1 corrigé (en-tête, lignes périmées de § 3 sur #113, tableau § 5 d'après le réel : PR #166, #167, #169 fusionnées, smoke non joués, PR #170 ajoutée) ; US-FW-011, 012, 013, 015, 018 ; `docs/specs/README.md` ; `DEBTS.md` (« Résultat : gain et double cadre rouverts », cinq entrées nouvelles pour le surplus, renvois dans les entrées d'écrans).
- Hub : aucun changement.

**Condition de réouverture** — un smoke dont l'en-tête, le trait, la coupure ou le podium ne sont pas conformes ; une ligne de résultat de 38 px qui ne tient pas dans 780 px ; une demande de voir le gain en MCQ ou les points dans le bandeau du haut ; un hub qui change `player_answer` ou `points_earned`.


## #119 — feat(rendering): show the recorded answer under its header

**Contexte** — Cible 1 du jalon « rendu cible de la partie » (#118, US-FW-011 CA-12). L'appui local sur une zone (#16) et `answer_received` (#17) redessinaient l'écran en plein écran sans en-tête, ou avec un bandeau d'un quart de la dalle et des zones rétrécies : un saut de mise en page à chaque étape. Relevé du réel : les producteurs (`ScreenPresenter`, `ScreenLocalFeedback`) ne portent pas la mise en page ; `RetainingScreen` y met les propositions et la zone choisie, `GfxScreen` la dessine. Aucun test natif ne figeait 120 px ni les zones rétrécies (ce sont des constantes de `GfxScreen`) : les attentes du brief sur `AcknowledgeAnswerTest`, `TappedAnswerTest`, `ScreenPresenterAnswerReceivedTest` et `LcdRendererTest.AnswerReceivedShows…` restent vraies telles quelles (le producteur n'a pas changé), seuls deux d'entre eux sont renommés.

**Décision** (comportement observable : celui de CA-12, #118) —
- Appui local et `answer_received` ont la mise en page de la question : bandeau du haut, en-tête de 60 px à gauche en 38 px sans trait, zones de 400 × 180 px au même endroit. L'appui garde « Question N » ; l'accusé met « Réponse enregistrée » ; la zone choisie reste en blanc plein, texte noir ; sans appui préalable aucune zone.
- Remplace #16 (zones plein écran sans en-tête) et #17 (bandeau d'un quart, zones rétrécies) pour ces deux écrans seulement. `question_result` n'est pas touché : `HighlightedZoneScreen` garde son bandeau et `GfxScreen::HighlightZone` (cible 3).

**Choix de session, non observables ou de géométrie** (aucun n'est donné par la spec) —
- **L'en-tête de l'appui local est retenu par `RetainingScreen`**, avec les propositions : `ChosenZoneScreen` gagne `headerText`, rempli au transfert par le dernier `ZonesScreen` (même cycle de vie que `zoneTexts`). Le producteur reste sans état. Écartés : `ScreenLocalFeedback` lit l'en-tête dans `LastScreen()` (une seconde règle de rétention) ; `DisplayState` retient « Question N » (état de plus, #54 l'écarte).
- **Un seul dessin, `GfxScreen::ShowZonesUnderHeader`**, appelé par `ShowZones`, `ChosenZoneScreen` et `BannerScreen` : la mise en page est une pour les trois, donc sans saut par construction. `HighlightChosenZone` et `ShowBanner` supprimés. Le dessin de l'en-tête (`DrawQuestionHeader`), le cadre des zones (retrait de 2 px) et la zone en évidence (remplissage plein, texte noir) sont ceux de `ShowZones` : aucune constante nouvelle.
- **Les noms de modèle ne changent pas** (`BannerScreen`, `ChosenZoneScreen`) : les renommer touchait les cibles 2 à 4 ; la duplication de forme est nommée en dette.
- **Libellé « Réponse enregistrée » inchangé** (CDC §8.2, pas un libellé « proposé »).
- **Coupure** (#118 Q2) : `DimmedScreen` d'un accusé ou d'un appui est inchangé (zones et zone choisie, texte d'en-tête non redessiné) ; le dessin atténué est déjà dans les 400 × 180 px de la bande, sous le bandeau rouge.
- **Constat reporté d'office, non traité** : `answer_received` sans propositions retenues redessine des propositions périmées (aucun client ne l'envoie) ; `RetainingScreen` retenant aussi l'en-tête, il est périmé dans le même cas. Aucun test ajouté hors périmètre.

**Conséquences** —
- Tests : `RetainingScreenTest` (3 réécrits ou ajoutés) et `test_connection` (3 réécrits) rouges pour la bonne raison avant le vert ; deux tests nés verts de bout en bout (accusé après appui, accusé sans appui) avec mutants tués ; aucun test des suites tactiles ni de la table de rendu ne bouge.
- `src/GfxScreen.h` non compilable ici (build `esp32`) : relu contre les appels existants, vérifié par une compilation de syntaxe contre un LovyanGFX factice ; la CI `esp32-build` fait foi. Dessin non constaté sur la dalle : smoke de la tranche.
- Dettes touchées : « Table de rendu §8.2 incomplète », « Écran de question : preuves manquantes… », « Propositions retenues jamais effacées » ; nouvelle : « `ChosenZoneScreen` et `BannerScreen` de même forme ».

**Condition de réouverture** — un smoke dont l'en-tête, la zone en évidence ou le saut de mise en page ne sont pas conformes ; la cible 3 (fusion des modèles d'écran de propositions) ; un client qui envoie `answer_received` sans propositions.

## #120 — feat(rendering): show the sent buzz and the elimination on two lines

**Contexte** — Cible 2 du jalon « rendu cible de la partie » (#118 ; US-FW-012 CA-6, CA-10, CA-15 ; US-FW-015 CA-2 pour ces écrans). L'appui local sur le bouton rouge affichait « Buzz envoyé » en texte plein écran, `buzz_invalidated` « Raté » seul. Numéro : la consigne de session disait #119, mais #119 est déjà pris par la cible 1 (relevé de `DECISIONS.md` à `1f8c033`) : celle-ci est la #120.

**Décision** (comportement observable : celui des CA, #118) —
- **« Buzz envoyé »** : bandeau du haut, en-tête de 60 px avec « Buzz envoyé » à gauche en 38 px et un trait de 1 px dessous, sans chrono (#99) ; le titre disparaît ; dans la bande de 360 px, un disque blanc plein de 120 px au-dessus du libellé « En attente de confirmation ». Nouveau modèle `BuzzSentScreen` (en-tête et libellé), produit par `ScreenPresenter::ScreenForBuzzSent` ; remplace le `TextScreen` de #3.
- **Élimination** : `buzz_invalidated` rend « Raté… » puis « Éliminé pour cette question » dans un `TextScreen` sur deux lignes, comme D4 : même taille (48 px, la plus grande : 474 px pour la seconde ligne, mesuré avec les largeurs réelles d'Oswald), sans titre, chrono ni bouton. La conservation jusqu'à `question_result` (#113) ne change pas.
- **Coupure** (#118 Q2, US-FW-015 CA-2) : « Buzz envoyé » n'atténue rien (`RetainingScreen` remet l'atténuation à vide : ni en-tête, ni disque, ni libellé, pas même le titre de l'écran d'ouverture d'avant). L'élimination est un texte plein écran : CA-2 ne la distingue pas et ne l'exclut pas de « le dernier écran effectivement affiché », elle est atténuée telle quelle sur ses deux lignes (rien à retirer). Le texte est dessiné de y 120 à la fin de la dalle (CA-11), comme tout texte plein écran : lecture littérale, aucun écart de spec.

**Choix de session** (géométrie, non donnée par la spec) —
- **Libellé en 38 px** (la taille des pieds, 370 px sur 780 ; 462 px en 48 px tiendrait aussi) : le plus petit écart avec l'en-tête et les pieds de l'écran d'ouverture ; `openingLabelFontSize` est réutilisé. Écarté : 48 px, taille du titre.
- **Écart disque-libellé de 32 px** : la maquette `speed-02` donne 4 unités de 8 px (`--u` = 1 % de la largeur). Écarté : 24 px (celui du pied de l'ouverture : c'est un écart horizontal d'un disque de 60 px).
- **Groupe centré dans la bande** : disque (120), écart (32) et ligne du libellé (50, `LineHeight` de 38 px) font 202 px, centrés dans les 360 px sous l'en-tête ; le disque et le libellé sont centrés sur la largeur. Avec le bandeau du haut visible : groupe de y 199 à 401, disque centré à y 259, libellé à y 376. Écarté : disque seul centré dans la bande, libellé dessous (la spec dit « centré dans la bande, au-dessus du libellé », le groupe est la lecture qui garde le libellé dans la bande).
- **Trait de 1 px**, comme celui de l'écran d'ouverture : `GfxScreen::DrawRuledHeader` (en-tête et trait) est partagée avec `ShowSpeedOpening`. Constantes `BuzzSentScreen::DiscDiameter` (120) et `DiscLabelGap` (32) dans le modèle, lues par le dessin et par un test de géométrie.
- **`LcdTextForBuzzSent` garde son nom** (il porte désormais l'en-tête seul) et `WaitingForConfirmationText` porte le libellé ; renommer touchait des tests hors périmètre.

**Conséquences** —
- Tests : 5 attentes de « Raté » seul et 7 de « Buzz envoyé » en texte réécrites, rouges pour la bonne raison avant le vert ; un test rouge puis vert pour la coupure (`TheConnectionLostScreenDimsNothingOfTheBuzzSentScreen`) ; six tests nés verts (`EliminationLayoutTest`, `TheLossAfterTheEliminationDimsItsTwoLinesOfText`, `ABuzzSentScreenDeactivatesTheZonesAndForwardsItsTopBar`, `ForwardsTheBuzzSentScreenWithItsTopBarAsItIs`, `BuzzSentLayoutTest` x2), mutants tués à la main.
- `src/GfxScreen.h` : pas de test natif ni de build `esp32` ici ; compilation de syntaxe contre un LovyanGFX factice hors dépôt ; la CI `esp32-build` fait foi. **Dessin non constaté sur la dalle** : smoke de la tranche (qui rejoue S1 et S2 des PR #166, #167 et #169).
- Dette « Rendu local SPEED sans effet d'écran » soldée (supprimée) ; mises à jour : « Appui SPEED : « Buzz envoyé » non constaté », « Écran de rapidité : preuves manquantes », « Rendu cible : géométrie fine », « Table de rendu §8.2 incomplète », « Réactions du personnage : preuves manquantes ».
- Hub : aucun changement.

**Condition de réouverture** — un smoke dont l'en-tête, le trait, le disque (taille, centrage) ou le libellé de « Buzz envoyé » ne sont pas conformes ; un libellé qui ne tient pas sur une ligne ; une coupure qui atténue encore « Buzz envoyé » ; une demande d'atténuer l'élimination autrement (par exemple sans son texte) ; le chrono (#99) qui revient dans l'en-tête.

## #121 — feat(rendering): show the result of an MCQ question under its header

**Contexte** — Cible 3 du jalon « rendu cible de la partie » (#118 ; US-FW-013 CA-2, CA-4, CA-5, CA-6, CA-12, CA-13). Le résultat MCQ s'affichait dans un bandeau d'un quart de la dalle (`HighlightedZoneScreen`, `GfxScreen::HighlightZone`), zones rétrécies, texte sur deux lignes, sans double cadre. Les propositions retenues par `RetainingScreen` n'étaient jamais effacées : un résultat après reconnexion ou après une question sans propositions redessinait celles d'avant. Relevé du réel : `ChosenZoneScreen`, `BannerScreen` et `HighlightedZoneScreen` avaient la même forme.

**Décision** (comportement observable : celui des CA, #118) —
- Le résultat MCQ a la mise en page de la question : bandeau du haut, en-tête de 60 px sur une ligne « Bonne réponse : B · Votre réponse : C » en 38 px à gauche, sans trait ni chrono, quatre zones de 400 × 180 px au même endroit. Sans `player_answer` textuel (absent, `null`, nombre) : « Bonne réponse : B » seul. Largeurs mesurées avec les avances réelles d'Oswald 38 px : 517 à 526 px sur 780 utiles.
- La zone de la bonne réponse reste en blanc plein, texte noir (CA-3). Si `player_answer` est une lettre A à D différente de `correct_answer`, un second cadre blanc, 4 px à l'intérieur du premier et sans texte, marque la zone du joueur. Lu dans le message seul, sans état retenu ni lecture de `correct`.
- Les propositions retenues sont effacées à l'`auth_success` d'une connexion ou d'une reconnexion (pas celui qui répond à un `auth_refresh`, déjà retenu par `ConnectionEventHandler`) et à chaque `question_open` rendu. Sans proposition retenue, le résultat MCQ est le texte sur deux lignes plein écran sous le bandeau du haut. Zones tactiles inactives dans les deux cas (CA-12).
- Coupure : seul le contenu est atténué (zones et zone en évidence, sans double cadre).
- Remplace #17 (bandeau d'un quart) pour `question_result` MCQ.

**Choix de session, non observables ou de géométrie** (aucun n'est donné par la spec) —
- **Un seul modèle `MarkedZonesScreen`** (en-tête, zones, zone en évidence, zone du joueur, texte sans zones) remplace `HighlightedZoneScreen`, `BannerScreen` et `ChosenZoneScreen` : même forme, même dessin, sans saut par construction. Deux refactors à comportement inchangé (appui, accusé) ; la fusion de `HighlightedZoneScreen` ne pouvait pas l'être (le dessin change) : elle est dans la livraison, puis le modèle est supprimé par un refactor.
- **Effacement par un port `RetainedZonesEraser`**, implémenté par `RetainingScreen` et lu par `LcdRenderer` (principe I : un seul consommateur). Écartés : un drapeau dans `TextScreen`, une méthode de plus sur `Screen`. Coût : le constructeur de `LcdRenderer` gagne un paramètre, une soixantaine de sites de test.
- **La zone en évidence retenue est écrasée** par celle du résultat, et effacée avec les propositions.
- **Second cadre : trait de 1 px, écart de 4 px** (`ZoneGrid::PlayerFrameGap`), le même trait que le premier cadre ; la spec donne « 4 px à l'intérieur ».
- **L'en-tête `zonesHeader` retenu n'est pas effacé** : il n'est dessiné qu'avec des zones, et le résultat porte le sien.
- **CA-6 limité à deux déclencheurs** : une `question_choices` ignorée ou inexploitable laisse les propositions d'avant ; déclencheur `question_title` à trancher avec la spec (dette).
- **Dépassement d'un `player_answer` textuel long** : le hub n'envoie qu'une lettre ou `null` ; au-delà d'environ quinze caractères l'en-tête dépasserait 780 px (dette).

**Conséquences** —
- Tests : 1072 à 1117 (29 suites). Rouges vus pour la bonne raison avant chaque vert ; sept tests nés verts (largeur, zone du joueur sans réponse exploitable, messages qui gardent les propositions, bout en bout, coupure sans double cadre) avec mutants tués à la main (largeur allongée, zone A pour une réponse absente, plage étendue à E, minuscule acceptée, effacement à chaque message ou à `game_resumed`, rendu de l'`auth_success` d'un `auth_refresh`, effacement absent ou sans effet, zones tactiles actives, atténuation de la mauvaise zone).
- `src/GfxScreen.h` : pas de test natif ni de build `esp32` ici ; compilation de syntaxe contre un LovyanGFX factice hors dépôt, deux contrôles négatifs ; `src/main.cpp` non compilé ; la CI `esp32-build` fait foi. **Dessin non constaté sur la dalle** : smoke de la tranche.
- Dettes soldées : « Propositions retenues jamais effacées », « `ChosenZoneScreen` et `BannerScreen` de même forme ». Mises à jour : « Écran de résultat : preuves manquantes », « Table de rendu §8.2 incomplète », « Rendu cible : géométrie fine ». Nouvelles, chacune avec sa propre entrée (la dette « Buzzer armé sans zone tactile » n'a pas été touchée) : « Propositions retenues non effacées si `question_choices` manque » (les propositions périmées), « Résultat MCQ : zone choisie écrasée, repli éparpillé, effacement par canal latéral » et « Retrait de cadre en double » (soldée ensuite par la décision #122).
- Hub : aucun changement.

**Condition de réouverture** — un smoke dont l'en-tête, la zone en évidence, le double cadre ou le saut de mise en page ne sont pas conformes ; un `question_choices` inexploitable suivi d'un résultat avec les propositions d'avant ; un `player_answer` textuel long ; une demande d'atténuer le résultat avec son double cadre.


## #122 — feat(rendering): show the result of a speed question in a status banner

**Contexte** — Cible 4 du jalon « rendu cible de la partie » (#118 ; US-FW-013 CA-7 à CA-9, CA-11, CA-14 ; US-FW-015 CA-2 pour cet écran). Le résultat d'une question de rapidité s'affichait en texte plein écran (« Validé », « Raté » ou « Question terminée », décision #106), sans « Bonne réponse », sans réponse attendue et sans gain ; `HubMessage` ne lisait pas `points_earned`. Le bandeau d'état (`StatusBannerScreen`, #116) existait pour la rapidité. Numéro : #121 est la dernière décision de `DECISIONS.md` à `d40a9fc`.

**Décision** (comportement observable : celui des CA, #118) —
- Un résultat SPEED (`correct_answer` autre qu'une lettre de A à D seule, `correct` booléen) est un bandeau d'état de 60 px (cadre blanc, texte centré, 30 px, une ligne) : « Validé · +N pts » (N = `points_earned` entier d'au moins 1, sinon « Validé » seul), « Raté » (`correct` faux, ce buzzer a buzzé), « Question terminée » (`correct` faux, il n'a pas buzzé). Dessous, « Bonne réponse » (30 px, une ligne, dans 800 × 60 px) puis `correct_answer` centré dans le reste (800 × 300 px, la plus grande taille qui tient). Ni chrono, ni bouton, ni titre ; zones tactiles inactives. `correct: true` fait foi (l'état « a buzzé » n'est pas lu) ; ni gain ni perte quand `correct` est faux, même si le hub envoie `points_earned`.
- `HubMessage` lit `points_earned` quand c'est un entier (`is<int>()` : texte, décimal, `null`, booléen et dépassement sont ignorés) ; absent ou non entier, le gain vaut 0 et l'écran s'affiche quand même (CA-10). Pas de drapeau de présence (`HasPointsEarned`, supprimé en revue : aucun consommateur de production, YAGNI).
- Coupure (US-FW-015 CA-2, #118 Q2) : seule la réponse attendue est atténuée, à sa place de l'écran vivant (y 180, 800 × 300 px) ; ni le bandeau d'état ni « Bonne réponse » ne sont redessinés.
- Statique : pas de clignotement (US-FW-016).

**Choix de session, non observables ou de géométrie** (aucun n'est donné par la spec ; ceux d'Olivier sont marqués) —
- **Retrait de cadre en double (Olivier)** : `GfxScreen::statusBannerFrameInset` supprimé, le bandeau lit `ZoneGrid::FrameInset` (comportement inchangé, commit `refactor:`). Écarté : porter la constante dans un type neutre à côté de `HeaderBand` (dette « Retrait de cadre : constante vivant dans `ZoneGrid` »).
- **Géométrie du bandeau SPEED (Olivier)** : celle de #116, reprise (cadre de 1 px, retrait de 2 px), par un dessin partagé `GfxScreen::DrawStatusBanner` ; le SPEED n'ajoute aucune constante de dessin.
- **Un modèle `SpeedResultScreen`** (bandeau, libellé, réponse) plutôt qu'un `StatusBannerScreen` : la zone du titre de 280 px et le pied de 80 px de ce dernier n'ont pas de sens ici, et le libellé et la réponse n'y ont pas de champ. Le libellé est dans le modèle comme celui de `BuzzSentScreen`, écrit une fois dans `DisplayState::AnswerLabel` (repris par l'en-tête MCQ).
- **Le présentateur traite le SPEED avant tout texte** : `LcdTextFor` ne rend plus rien pour un résultat SPEED et perd son paramètre « a buzzé » (que seul `SpeedResultBannerFor` lit) ; la branche morte est supprimée par un `refactor:`.
- **`DimmedScreen.answer`** : un cinquième contenu atténuable, à côté de `text`, `zoneTexts`, `podium` et `title` (dette « `DimmedScreen` : cinq contenus exclusifs en cinq champs »). Écarté : réutiliser `title` (la zone de 280 px est à y 120, la réponse est à y 180).
- **Gain 0 ou négatif : « Validé » seul** (la spec dit « entier d'au moins 1 ») ; « +1 pts » sans singulier, comme la spec écrit « +N pts ».
- **La hauteur de la zone de la réponse atténuée est celle de l'écran vivant (300 px) quand le bandeau du haut est visible** (comme tout `DrawDimmed`, qui part de `topBarHeight`).
- Trou de CDC en partie jouée : aucun relevé.

**Conséquences** —
- Tests : 1117 à 1166 (29 suites). Rouges vus pour la bonne raison avant chaque vert (échec de compilation sur l'API absente : `HasPointsEarned`, `SpeedResultBannerFor`, `SpeedResultScreen`, `DimmedScreen::answer`) ; l'attente de « Validé », « Raté » et « Question terminée » en texte plein écran est réécrite dans `test_rendering`, `test_screen_presenter`, `test_lcd_renderer` et `test_connection`. Nés verts avec mutants tués à la main : désactivation tactile du résultat (zones non vidées), gain du hub jusqu'au bandeau, largeurs réelles (bandeau, libellé, réponse de 40 caractères), réponses « b », « AB » et « Berlin » lues comme SPEED. Équivalents survivants : `is<long long>()` pour `points_earned` (un entier hors plage se lit 0). Revue : `operator==` de `SpeedResultScreen` et `DimmedScreen::answer` éprouvés par des tests d'inégalité par champ (cinq mutants tués) ; `TheAnswerLabelOfASpeedResultIsBonneReponse`, né vert commité dans un `red:`, est muté (« Bonne » : 10 tests rouges).
- `src/GfxScreen.h` : pas de build `esp32` ici ; compilation de syntaxe (`g++ -fsyntax-only -Wall -Wextra`) contre un LovyanGFX factice hors dépôt, avec un contrôle négatif ; la CI `esp32-build` fait foi. **Dessin non constaté sur la dalle** : smoke de la tranche.
- Dettes soldées : « Retrait de cadre en double », « Résultat : gain rouvert (jalon 2, décision #118) ». Mises à jour : « Écran de résultat : preuves manquantes », « Table de rendu §8.2 incomplète », « Rendu cible : géométrie fine », « `buzzerBuzzed = false` par défaut sur `ScreenFor` » (`LcdTextFor` n'a plus le paramètre). Nouvelles : « Retrait de cadre : constante vivant dans `ZoneGrid` », « `DimmedScreen` : cinq contenus exclusifs en cinq champs », « Réponse SPEED atténuée : position liée à la hauteur du bandeau rouge, réponse vide », « Opérateurs d'égalité des modèles d'écran : aucun test d'inégalité ».
- Hub : aucun changement. `scripts/fake-hub.ps1` n'est pas étendu (smoke hors dépôt).

**Condition de réouverture** — un smoke dont le bandeau, « Bonne réponse », la réponse (taille, centrage) ou la réponse atténuée à la coupure ne sont pas conformes ; un `points_earned` que le hub envoie autrement qu'en entier ; une demande de voir le gain en MCQ ou dans le bandeau du haut ; une réponse SPEED de plus de 40 caractères ou d'une seule lettre de A à D.

## #123 — docs(specs): settle the contradictions found on the final screens

**Contexte** — Le constat du podium sur la dalle (PR #176, 2026-12-05, cible 5 du jalon « rendu cible de la partie ») a relevé, sans verdict, que US-FW-018 CA-9 veut l'en-tête « Classement final » centré à 30 px alors que la décision #118 Q1 dit « tous les en-têtes de 60 px à gauche en 38 px ». Dans #118, « Choix de Claude, à relire en PR » lisait « tous les en-têtes » comme ne visant pas le podium. Code : `GfxScreen::ShowPodium` (`src/GfxScreen.h:302`) dessine l'en-tête par `DrawTextIn` dans 800 × 60 px, centré ; le 30 px est la plus grande taille qui tient dans les 40 px utiles. Maquettes `rank-01`, `rank-02`, `rank-02b` : `.bar.single`, centré. US-FW-017 CA-7 centre aussi « Classement provisoire ».

**Décision** (choix d'Olivier du 2026-12-05, option recommandée par Claude) —
- L'en-tête « Classement final » **reste centré en 30 px**, sans trait dessous. La décision #118 Q1 vise les en-têtes de la question, de l'accusé « Réponse enregistrée », de « Buzz envoyé » et du résultat MCQ ; elle **ne vise pas le podium**. US-FW-018 CA-9 n'est pas modifié sur ce point (précisé : « centré », « sans trait »).
- Écartés : à gauche en 38 px comme les autres en-têtes (changement de code, trait à trancher, US-FW-017 CA-7 à suivre) ; centré en 38 px (ne suit ni #118 ni les maquettes).

**Conséquences** —
- Aucun code, aucun test, aucun script. US-FW-018 (statut, CA-9) ; `JALON-rendu-cible-de-la-partie.md` (portée de #118 Q1, lignes #123 à #125).
- `DEBTS.md` : le point (b) de l'entrée « Podium : ordre du nom et du score ambigu (CA-3 / CA-9) et en-tête centré contre la décision #118 Q1 » est soldé ; l'entrée est supprimée avec le point (a) (#124).
- Hub : aucun changement.

**Condition de réouverture** — une demande de changer l'en-tête du podium (alignement, taille, trait) ; la rédaction de US-FW-017 si le classement intermédiaire doit suivre une autre règle.

## #124 — docs(specs): settle the contradictions found on the final screens

**Contexte** — Même constat du 2026-12-05 : US-FW-018 CA-3 dit « le nom puis le score » au-dessus de la marche, CA-9 dit « le score puis le nom ». CA-9 peut se lire de bas en haut, ce qui l'accorde à CA-3 : la contradiction est en partie de rédaction. Code : `PodiumLayout::ColumnFor` (`lib/rendering/PodiumLayout.h:77-78`) pose `scoreTop = stepTop - 44` puis `nameTop = scoreTop - 44` : le score juste au-dessus de la marche, le nom au-dessus du score, la couronne au-dessus du nom. La décision #104 écrit « ordonnées du score, du nom et de la couronne » (de bas en haut). Maquettes `rank-02` et `rank-02b` : le nom avant le score dans le DOM, donc le nom en haut. Smoke du 2026-12-05 : observation O10 « oui ».

**Décision** (choix d'Olivier du 2026-12-05, option recommandée par Claude) —
- Au-dessus de la marche, **le nom est en haut et le score juste au-dessus de la marche** : c'est CA-3, la maquette `rank-02b` et le rendu actuel. US-FW-018 CA-9 est reformulé pour dire la même chose que CA-3 (« de bas en haut : le score juste au-dessus de la marche, puis le nom au-dessus du score »), et CA-3 précise « dessous et juste au-dessus de la marche ».
- Écarté : le score en haut et le nom juste au-dessus de la marche (lettre de l'ancien CA-9) : contredit CA-3 et les maquettes, échange des ordonnées de `PodiumLayout` et de ses tests, couronne au-dessus du score.

**Conséquences** —
- Aucun code, aucun test, aucun script. US-FW-018 CA-3 et CA-9.
- `DEBTS.md` : l'entrée « Podium : ordre du nom et du score ambigu (CA-3 / CA-9) et en-tête centré contre la décision #118 Q1 » est supprimée (points (a) et (b) soldés, rien ne reste ; règle « soldé = supprimé »).
- Hub : aucun changement.

**Condition de réouverture** — une demande d'inverser le nom et le score, ou l'habillage de la maquette (pastille du nom, couleurs : US-FW-018 constat 3).

## #125 — docs(specs): settle the contradictions found on the final screens

**Contexte** — O16 de la PR #175 (observations hors dépôt, non relues ici) : une réponse SPEED de 40 caractères. US-FW-013 CA-11 et la décision #122 disent « la plus grande taille qui tient » (une ligne en 48 px pour une réponse réaliste) ; la maquette `speed-07b` la montre « en taille réduite, repliée sur deux lignes » (échelle propre à la maquette, `mockup.css:338-339`, pas les trois tailles d'Oswald). Code : `GfxScreen::ShowSpeedResult` (`src/GfxScreen.h:468-476`) appelle `DrawTextIn` sur 780 × 280 px utiles ; `TextLayout::Compute` (`lib/rendering/TextLayout.h:35`) prend la plus grande taille dont les lignes tiennent en hauteur, jusqu'à quatre lignes en 48 px. Mesures refaites le 2026-12-05 avec les avances de `test/fixtures/OswaldRegular48Advances.h` : « Le Palais des Papes à Avignon, en France » (la phrase de `speed-07b`) 701 px, une ligne ; « Le fleuve le plus long de France : Loire » (la phrase du test `SpeedResultLayoutTest.ARealisticAnswerOfFortyCharactersIsOnOneLineAtTheLargestSize`) 656 px ; 40 majuscules 800 px (deux lignes) ; 40 `W` 1400 px (deux lignes). Le « 734 px » de CA-11 n'est reproductible avec aucune de ces phrases.

**Décision** (choix d'Olivier du 2026-12-05, option recommandée par Claude) —
- **On garde le code** : la réponse SPEED est dessinée dans la plus grande taille qui tient, **le nombre de lignes n'est pas figé** (une ligne pour une réponse courante ou réaliste, deux lignes en 48 px pour les plus larges). `speed-07b` est une **illustration de la borne de 40 caractères, pas une cible de rendu**.
- US-FW-013 CA-11 est corrigé : mesures refaites (656 et 701 px à la place de 734 px, 800 et 1400 px sur deux lignes), nombre de lignes non figé, `speed-07b` requalifiée. Le constat reporté « Réponse de plus de 40 caractères » renvoie à CA-11.
- Écartés : réduire à 38 px sur deux lignes équilibrées au-delà d'une ligne (règle propre au SPEED, `TextLayout` n'a pas de plafond de lignes, tests à écrire, revient sur #122) ; plafonner la réponse à 38 px (« La Loire » ne serait plus en grand).

**Constats reportés d'office** (hors partie jouée, écrits tels quels, sans question) —
- `DEBTS.md:24`, entrée « Table de rendu §8.2 incomplète » : la phrase « son désarmement est implémenté (décision #101), pas son rendu (écran inchangé) » est périmée (rendu implémenté par #104, constaté sur la dalle le 2026-12-05) : corrigée.
- `DEBTS.md:148` renvoyait à une dette « réponse SPEED de 40 caractères » qui n'a jamais existé dans `DEBTS.md` (entrées voisines : « Réponse SPEED d'un seul caractère de A à D prise pour un MCQ », « Réponse SPEED atténuée… », le faux hub sans réponse de 40 caractères dans « Messages du hub vers les buzzers… ») : le renvoi disparaît avec l'entrée.
- `US-FW-018` : « Aucun smoke test n'a été lancé pour cette US » périmé (smoke de la PR #176) ; `US-FW-013` : « Aucun test ni smoke test n'a été écrit ou lancé pour cette US » périmé (tests natifs écrits, dessins CA-13 et CA-14 non constatés) ; `US-FW-015` CA-2 : « cibles 3 et 4 à écrire (non implémentées) » périmé (#121 et #122) ; `docs/specs/README.md` : US-FW-018 « CA-1 à CA-10 » et « écran « Merci d’avoir joué ! » » cochés alors que CA-8 et CA-10 sont repoussés par #100. Tous corrigés.
- **`speed-07b` n'est pas modifiée** : `docs/mockups/` est le domaine des sessions `docs(mockups)` (historique de `git log -- docs/mockups`) et une session `docs(specs)` n'y touche pas (précédent : décisions #87 et #88, notes de `fail-02-out.html` et `fail-03-refused.html` laissées). Sa note (« taille réduite et repliée sur deux lignes ») reste fausse pour le firmware ; la nuance est dans US-FW-013 CA-11 et ici. À rouvrir par une session `docs(mockups)`.
- Non traité, non contradictoire : un podium à égalité (rangs 1, 1, 3) montre deux « 1 » sur des marches de 128 et 88 px (CA-3, test d'égalité, smoke du 2026-12-05) ; l'entrée « Table de rendu §8.2 incomplète » (`DEBTS.md:24`, environ 6,4 Ko) reste démesurée (entrée « Entrées de DEBTS.md démesurées », `DEBTS.md:135`) : non scindée ici.

**Conséquences** —
- Aucun code, aucun test, aucun script. `US-FW-013` (CA-11, constat, mention de tests), `US-FW-015` (CA-2), `US-FW-018` (statut, mention de smoke, CA-3, CA-9), `docs/specs/README.md`, `JALON-rendu-cible-de-la-partie.md`, `DEBTS.md` (« Table de rendu §8.2 incomplète » corrigée ; « Podium : ordre du nom et du score ambigu… » supprimée).
- Hub : aucun changement. Pas de smoke test.

**Condition de réouverture** — un smoke dont une réponse SPEED de 40 caractères est illisible ou déborde de la zone de 780 × 280 px ; une demande de réduire la taille ou de figer le nombre de lignes ; la correction de `speed-07b` par une session `docs(mockups)`.

## #126 — test(rendering): prove that the screen model equality operators catch a forgotten field

**Contexte** — Les 14 `operator==` de `lib/rendering/ScreenModel.h` sont écrits à la main, champ par champ. Les tests du présentateur et de `RetainingScreen` comparent des modèles par `==` : une clause oubliée ou remplacée par `true` les laisse verts. Seuls `SpeedResultScreen` (3 champs) et `DimmedScreen::answer` (décision #122) avaient un test d'inégalité (dette « Opérateurs d'égalité des modèles d'écran : aucun test d'inégalité »).

**Décision** (choix d'Olivier) —
- Nouvelle suite `test/test_screen_model` ; les 3 tests de `SpeedResultScreen` y sont **déplacés** de `test_screen_presenter` (commit `refactor:` séparé, comportement inchangé). `DimmedScreenEqualityTest.ScreensThatDifferByTheAnswerAreNotEqual` reste dans `test_retaining_screen`.
- **39 champs prouvés** de plus dans 12 modèles (avec `SpeedResultScreen` et `DimmedScreen::answer`, déjà prouvés, tous les champs des 13 modèles à champs le sont) (`ScreenUnchanged`, sans champ, exclu) : un test `<Modèle>EqualityTest.ScreensThatDifferByThe<Champ>AreNotEqual` par champ, qui ne change que ce champ ; `std::optional` : `nullopt` contre une valeur, puis deux valeurs ; vecteurs : un seul élément diffère ; `PodiumScreen::rows` : une seule ligne diffère, d'un seul champ.
- Tests nés verts (contrat), commités `spec:` un modèle à la fois, **chacun muté** : la clause du champ remplacée par `true` dans l'`operator==`, la suite compilée et lancée, le test attendu seul rouge, l'en-tête restauré (script hors dépôt). 43 mutants tués sur 43 : les 39 nouveaux, les 3 de `SpeedResultScreen` et `DimmedScreen::answer` (leurs tests existants). Aucun champ non mutable.
- Pas de test « deux modèles égaux » pour les autres modèles : un `operator==` qui renverrait `false` fait rougir les tests du présentateur dans les 12 modèles (mutant `return false` joué). Le précédent de `SpeedResultScreen` est gardé tel quel.
- Écartés : l'égalité par défaut de C++20 ou `std::tie` (l'environnement est en gnu++17, et ce serait un refactor de production, hors périmètre).

**Conséquences** —
- Aucun code de production. `test_screen_model` (43 tests : 39 nouveaux, 4 déplacés), `test_screen_presenter` (83), `DEBTS.md`.
- `DEBTS.md` : l'entrée « Opérateurs d'égalité des modèles d'écran : aucun test d'inégalité » est supprimée ; une entrée courte la remplace : l'égalité écrite à la main reste fragile à chaque champ ajouté, son test est à écrire avec lui.
- Le build `esp32` n'est pas concerné (aucun fichier de `src/` ni de `lib/` modifié) ; la CI de la PR fait foi pour `pio test -e native`.

**Condition de réouverture** — un champ ajouté à un modèle d'écran (son test à écrire avec lui) ; le passage à C++20 (l'égalité par défaut supprime la dette).

## #127 — refactor(rendering): rename the stale names of the sent-buzz screen

**Contexte** — Quatre noms de l'écran « Buzz envoyé » (#120) étaient périmés ou dupliqués, relevés par trois dettes de `DEBTS.md` (« `LcdTextForBuzzSent` : nom périmé », « « Buzz envoyé » : noms partagés », « `test_text_layout` : taille du libellé dupliquée »). La dette annonçait « cinq tests » qui lisent `LcdTextForBuzzSent` : c'était faux, un seul (`DisplayStateTest.BuzzSentShouldDisplayBuzzEnvoyeOnScreen`) ; l'entrée est supprimée, rien d'autre à corriger.

**Décision** (cible du lot, comportement observable inchangé) —
- `DisplayState::LcdTextForBuzzSent` devient **`BuzzSentHeaderText`** : elle ne porte que l'en-tête, comme sa sœur `WaitingForConfirmationText` porte le libellé (les voisines `YourTurnText`, `LoginRefusedTitle`, `PodiumTitle` suivent « rôle + Text/Title », pas le préfixe `LcdTextFor` des écrans de texte plein). Sites : `ScreenPresenter::ScreenForBuzzSent` et le test ci-dessus (dont le nom ne portait pas l'ancien nom, inchangé).
- `GfxScreen::openingLabelFontSize` devient **`labelFontSize`** (lue par les pieds de l'écran d'ouverture) ; `DrawFooterLabel` reçoit la taille en paramètre, pour que « Buzz envoyé » dessine avec la taille qu'il mesure.
- `BuzzSentScreen::HeaderHeight`, second nom de `HeaderBand::Height`, est **supprimé** : `GfxScreen::ShowBuzzSent` et `test_text_layout` lisent `HeaderBand::Height`. Les alias des autres écrans (#117) restent.
- **`BuzzSentScreen::LabelFontSize = 1`** (Oswald 38 px, indice 1 de `ThreeRealFonts`) est portée dans `lib/` : `GfxScreen::ShowBuzzSent` et `test_text_layout` la lisent, la copie `WaitingLabelFontSize` du test disparaît.
- Écartés : **une seule constante partagée** entre pieds et « Buzz envoyé » (couple deux écrans qui peuvent changer de police séparément ; son emplacement, `lib/` ou `src/`, était à trancher sans besoin démontré) ; **extraire un `BuzzSentLayout`** dans `lib/` (hors périmètre : la géométrie reste dans `GfxScreen`, deux constantes de plus sans second consommateur).

**Conséquences** —
- Aucun comportement, aucun rendu ni message modifié ; suites natives vertes avant, à chaque commit et après (30 sur 30). Build `esp32` non compilable ici (`src/GfxScreen.h`) : la CI `esp32-build` de la PR fait foi.
- `DEBTS.md` : les trois entrées sont supprimées ; une entrée courte reste : les deux constantes `BuzzSentScreen::LabelFontSize` et `GfxScreen::labelFontSize` valent 1 sans lien.

**Condition de réouverture** — le libellé de « Buzz envoyé » ou un pied change de police (relier ou séparer les deux constantes) ; un second consommateur de la géométrie de « Buzz envoyé » (`BuzzSentLayout`).

## #128 — docs(specs): frame the mockup milestone on the buzzer

**Contexte** — Le jalon 2 (« rendu cible de la partie », #118 à #125) est terminé : la mise en page des maquettes est posée en monochrome (#55). Relevé du 2026-12-05 (firmware `cd23b5f`, hub `aa7293a`) : le fond est noir sur tous les écrans (`GfxScreen.h:125`, `:153`, `:351`, `:402`, intérieur de l'anneau `:184`, pied du podium `:324`) ; trois teintes sont calculées pour ce noir (`colorDimmed = 0x666666`, ondes de liaison `#8C4E5B`, pied du podium) ; les couleurs ne vivent que dans `src/GfxScreen.h`, sans test natif ; le hub **émet** désormais `game_resumed` (`connection-session.ts:206-207`), `token_expiring_soon` et `token_expired`, que `README.md`, `DEBTS.md` et le jalon 2 disent « non émis » ; `start-02` n'a plus d'écran (`auth_success` rend D4, #81) ; la maquette utilise Barlow en 56 à 88 px et des hauteurs de 44 et 72 px, le code Oswald en 30, 38 et 48 px et des bandes de 60 px partagées avec le tactile (`TopBar::Height`, `HeaderBand::Height`).

**Décisions du 2026-12-05, avant la session** (cadrage d'Olivier) —
- Jalon « **Écrans des maquettes** ». Périmètre : les écrans joignables avec le hub actuel, `start-01` à `start-04`, `qcm-*`, `speed-*`, `fail-*`, `rank-02`. Hors jalon : `start-05`, `rank-01*`, `rank-03`, `pre-*`, variantes « urgent », réactions, batterie, configuration.
- **#55 rouverte** pour la palette (or, rose, violet, rouge, estompé) et les formes statiques (pastilles, anneau, coche, bouton en relief). Exclus : capsules, chrono (#99), avatars, animations. Le logo de l'init passe en dette.
- Découpage, palette d'abord, une PR et un smoke sur la dalle par tranche : 1 `feat(rendering): paint the result and feedback screens with the mockup palette` ; 2 `feat(rendering): show the question and its choices like the mockup` (`qcm-01` à `qcm-03`) ; 3 `feat(rendering): show too late under the question header` ; 4 `feat(rendering): show the speed opening, the turn and the lock like the mockup` (`speed-01`, `speed-03`, `speed-04`) ; 5 `feat(rendering): show the start and waiting screens like the mockup` (`start-01` à `start-04`, sans logo) ; 6 `chore(scripts): check the fine geometry of the target screens on the panel`.
- Dettes à nommer : logo de l'init (condition : décision sur son format et son poids) ; écrans pilotés par des messages non émis (`start-05`, `rank-01`, `rank-03`, `pre-*` ; condition : le hub émet `game_started`, `intermediate_ranking`, `game_end`, `question_media`) ; réactions, animations et chrono inchangés (US-FW-014, US-FW-016, #99) ; plusieurs vrais buzzers (condition : un deuxième CrowPanel ; Olivier n'a qu'un CrowPanel 5″ Basic).

**Décision** (choix d'Olivier du 2026-12-05, 15:34 et 15:35 UTC, sept questions, toutes sur la recommandation de Claude) —
- **Q1, fond et bandeaux** : fond violet **uni** `#5228d4` (milieu du dégradé de la maquette), bandeau du haut `#25107f` sans trait, en-têtes et bandeaux sobres `#4a27d6`. Chaque teinte estompée devient une seule valeur précalculée (blanc à 40 % : `#977ee5`), les ondes de liaison sont recalculées (`#9d5694`). Écartés : le dégradé dessiné ligne à ligne (teintes estompées et ondes dépendant de y, banding du RVB 565) ; fond et bandeaux noirs, couleurs sur les seuls éléments.
- **Q2, géométrie** : la géométrie actuelle est gardée (bandes de 60 px, zones de 400 × 180 px, Oswald en 30, 38 et 48 px) ; seules la palette et les formes sont posées. Aucun test natif de mise en page ni du tactile ne bouge. Écartés : les hauteurs de la maquette (44 et 72 px, bandeaux de 128 px) avec Oswald ; les mêmes avec Barlow aux tailles de la maquette.
- **Q3, « Trop tard »** : en-tête « Question N » de 60 px avec son trait, puis l'anneau rose `#ff8fa6` **vide** (sans chiffre) et « Trop tard » en 48 px, sans zones ; même règle pour un SPEED armé. La rupture de mise en page avant le résultat MCQ reste. Écartés : « Trop tard » dans l'en-tête avec les propositions estompées (solde la rupture, mais renomme la tranche et perd l'anneau) ; la maquette stricte sans en-tête (contredit le titre de la tranche).
- **Q4, gain SPEED** : il reste dans le bandeau « Validé · +N pts » (**#118 Q3 gardée**), avec la coche. Écartée : une capsule or « +N pts » sous le bandeau (rouvre #118 Q3, nouvelle zone).
- **Q5, lignes secondaires** : lavande `#d9ccff` partout où la maquette la met, coupures comprises : **rouvre #88** (les lignes de cause de « Hors jeu » et de « Connexion refusée » passent du blanc à la lavande). Écartés : lavande sauf sur les coupures (deux règles) ; blanc partout.
- **Q6, états clignotants** : dessinés **allumés**, en or, fixes : « À toi ! » et « Validé » en bandeau or, zone choisie et bonne réponse en or plein. US-FW-016 CA-9 est réécrit (allumé : or ; éteint : `#4a27d6`) ; le clignotement reste hors jalon. Écarté : l'état éteint en fixe (bandeau `#4a27d6` cadré, l'or disparaît de ces écrans).
- **Q7, podium** : couleurs de la maquette, marches or, argent `#d9dcec` et orange `#ff9a2e`, couronne et scores or, noms blancs, en-tête sur `#4a27d6` (centré en 30 px, #123 gardée), sans pastille du nom ni ligne « Tu es Ne sur M » ; géométrie de US-FW-018 CA-9 inchangée. Écartés : or pour la première seule, les autres marches blanches ; aucune couleur sur le podium.
- **Palette figée** (hex et RVB 565 calculés en session) : `docs/specs/JALON-ecrans-des-maquettes.md` §3.

**Reportés, sans réponse** (relevés au temps 1, S1 à S9 ; chacun à trancher par une session `docs(specs)` dédiée avant la tranche indiquée, JALON §5) — S1 bandeau « Raté » rouge ou rose (avant la tranche 1) ; S2 cadre rouge de 6 px contre le double cadre de #121 (tranche 1) ; S3 segments de couleur dans un même texte (tranches 1 et 4) ; S4 propositions et titre estompés contre US-FW-011 CA-10, opacité 0,4 ou 0,45 (tranches 1 et 4) ; S5 pastilles de lettre et largeur de texte d'environ 288 px (tranche 2) ; S6 pastille « Question N » (tranche 2) ; S7 forme du bouton en relief et du bouton enfoncé (tranches 1 et 4) ; S8 police, Barlow contre Oswald (Q2 garde Oswald pour ce jalon ; hors jalon) ; S9 encre `#1b1058` contre noir pour le texte sur or et sur blanc (tranche 1).

**Constats reportés d'office** (hors partie jouée, écrits tels quels, sans question) —
- `start-02` « Connecté » n'a pas d'écran (`auth_success` rend D4, #81) : le périmètre « `start-01` à `start-04` » compte trois écrans.
- `start-03` est joignable : `game_resumed` émis (`connection-session.ts:207`) ; mentions « non émis » corrigées dans `README.md`, `DEBTS.md`, US-FW-010 et le jalon 2, avec `token_expiring_soon` et `token_expired`.
- `start-01` : trois lignes de texte gardées dans la palette, sans logo ; bandeau « Connexion… » en pied et clignotement reportés (démarrage bloquant).
- `fail-03` : écrans de #87 à #89 inchangés sauf le fond (Q1) et la lavande (Q5).
- Ligne « Tu es Ne sur M » et pastille du nom du podium : sans source (le hub ne dit pas au buzzer quel participant il est) ; non dessinées.
- Flash : le build `esp32` de la CI à `cd23b5f` (run 47520727384, job `esp32-build` 145676273666) occupe **82,8 %** (1 085 309 octets sur 1 310 720 ; RAM 14,9 %, 48 988 octets). La valeur de `DEBTS.md` (82,3 %, 1 078 401 octets) était celle d'un build antérieur ; le « environ 76 % » cité au cadrage ne se retrouve ni dans le dépôt ni dans la CI.
- US-FW-019 (D4, `start-04`) manquait à la liste des US à amender : amendée (CA-1, CA-8, constat 2).

**Choix de Claude, à relire en PR** —
- `speed-02`, `speed-05`, `qcm-04`, `fail-*` et `rank-02`, qu'aucun titre de tranche ne nomme, sont rangés dans la tranche 1, qui porte aussi le **socle** (fond, bandeau du haut, en-têtes, teinte estompée) pour qu'aucun écran ne reste sur noir entre deux PR.
- D3 et D4 reprennent la pile de « Hors jeu » (`DrawRingStack` : anneau de 128 px, titre en 48 px, ligne en 38 px), anneau or avec un triangle ou une horloge : aucune géométrie nouvelle. « En attente du maître du jeu » mesure 472 px en 48 px (`OswaldRegular48Advances.h`) : une ligne.
- « Trop tard » (tranche 3) : à la coupure, seul le contenu (l'anneau et « Trop tard ») est atténué, par la règle de #118 Q2 ; le numéro de l'en-tête vient de l'écran ou de la question retenus (`timer_end` ne porte aucun champ), « Question » seul sinon.
- Seul le blanc estompé à 40 % (règle de US-FW-015 CA-11) est figé ; les autres teintes estompées attendent S4.
- Tranche 6 : aucun outil de mesure n'existe dans le dépôt ; le moyen de constat n'est pas décidé (précédent : faux hub embarqué, PR #176, et relevés d'Olivier).
- Une seule entrée de décision pour le cadrage et les sept réponses (format de #118).

**Conséquences** —
- Session `docs` : aucun code, aucun test, aucun script, pas de smoke. CA **visés, non implémentés, non constatés**.
- Nouveau `docs/specs/JALON-ecrans-des-maquettes.md` ; US-FW-008, 009, 010, 011, 012, 013, 015, 016, 018, 019 ; `docs/specs/README.md` ; `JALON-rendu-cible-de-la-partie.md` (#55 rouverte, `game_resumed` émis) ; `DEBTS.md` (entrées « … : habillage de la maquette reporté » et « Rendu cible des maquettes partiellement reporté » réduites à ce qui reste ; « Messages du hub vers les buzzers… », « Flash… », « Rendu cible : géométrie fine… », « « Trop tard » MCQ… » et le point (6) du bandeau du haut mis à jour ; cinq entrées nouvelles).
- `docs/mockups/` non modifié (précédent #125).
- Hub : aucun changement.

**Condition de réouverture** — une réponse à S1 à S9 (elle peut changer les CA d'une tranche) ; un smoke dont une couleur ou une forme n'est pas lisible sur la dalle ; une demande de dessiner le dégradé, de suivre les hauteurs de la maquette ou de passer à Barlow ; un hub qui émet `game_started`, `intermediate_ranking`, `game_end` ou `question_media` ; un deuxième CrowPanel.

## #129 — docs(specs): settle the open points of the mockup palette

**Date** : 2026-12-05. **Contexte** : le jalon « écrans des maquettes » (#128) a laissé neuf points de rendu (S1 à S9, `JALON-ecrans-des-maquettes.md` §5) à trancher avant la tranche 1. Interview d'Olivier, une question à la fois ; toutes les réponses suivent la recommandation de Claude.

**Décisions** —
- **S1** : bandeau « Raté » rouge `#e8174f`, texte blanc (le dessin fait foi, précédent #87).
- **S2** : réponse fausse du joueur marquée par un cadre intérieur rouge `#e8174f` de 6 px ; le double cadre blanc de #121 est retiré (US-FW-013 CA-4) ; à la coupure, « sans double cadre » (#118 Q2) devient « sans cadre rouge ».
- **S3** : modèle en segments (texte, couleur), testé en natif, pour les lettres colorées du résultat MCQ, « Raté… » / « Éliminé pour cette question » et le nom or de « X a buzzé ».
- **S4** : zones non choisies et titre sous « X a buzzé » estompés, une seule opacité de 0,4 (le 0,45 de la maquette est ramené à 0,4) ; US-FW-011 CA-10 (« les trois autres restent cadrées ») réécrit.
- **S5, S6** : pastilles A à D et pastille « Question N » séparée du titre décidées ; tailles mesurées en tranche 2, pastille réductible.
- **S7** : bouton en relief et bouton enfoncé aux formes de la maquette, tailles actuelles (Q2).
- **S8** : hors jalon, Oswald gardé.
- **S9** : texte sur or, sur blanc et rang du podium en encre `#1b1058`.

**Conséquences** — session `docs` : aucun code, aucun test, pas de smoke. Mis à jour : `JALON-ecrans-des-maquettes.md` (§5 réécrit, palette), US-FW-008, 011, 012, 013, 016, 018, `docs/specs/README.md`, `DEBTS.md` (entrée S1 à S9 réduite à S8 et aux mesures). Aucun CA n'est implémenté ni constaté. Hub : aucun changement.

**Choix de Claude, à relire en PR** — S4 ramène 0,45 à 0,4 (un seul calcul de teintes) ; la préparation (temps 1) n'a pas relancé d'agent, les points et leurs recommandations étant déjà dans le jalon ; teintes 565 calculées en session, non vues sur la dalle.

**Condition de réouverture** — une teinte ou une forme illisible sur la dalle au smoke de la tranche 1 ; une mesure de la tranche 2 qui ne tient pas avec la pastille réduite ; une demande de Barlow.

## #130 — feat(rendering): paint the result and feedback screens with the mockup palette

**Date** : 2026-12-05. **Contexte** : tranche 1 du jalon « écrans des maquettes » (#128, points S1 à S9 tranchés par #129) : socle (fond, bandeaux), résultat, retours, coupure et podium aux couleurs de la maquette, géométrie gardée (Q2).

**Décision** — le CDC et #129 tranchent tout ce qui est visible ; la session ne prend que les choix de réalisation ci-dessous, à relire en PR.
- **Où vivent les couleurs** : `lib/rendering/Palette.h` (valeurs du JALON §3, `Mix`, `Dimmed`, `DimmedIf`), testé en natif ; le choix par rôle est en `lib/` (`ZoneStyle`, `BannerStyle`, `SpeedVerdict`, `PodiumColumn::stepColor`) ; `GfxScreen` ne choisit aucune teinte hors un `constexpr` (les ondes) et lit ces types.
- **Segments (S3)** : `ColoredText` (segments texte et couleur, conversion implicite depuis une chaîne) est le type de `TextScreen::text`, `MarkedZonesScreen::headerText` et `textWithoutZones` ; `Split` rend les morceaux de chaque ligne mise en page, `WithoutMissingGlyphs` filtre comme `TextLayout`. Le repli sans propositions garde les couleurs de l'en-tête (même règle, un seul `McqResultText`). `StatusBannerText::Fit` et le nom or de « X a buzzé » : tranche 4, non touchés.
- **Estompé (S4)** : une seule opacité de 0,4, `Dimmed(couleur) = Mix(couleur, #5228d4, 40)`, arrondi au plus proche canal par canal (blanc `#977ee5`, or `#976c98`, encre `#3c1ea2`, argent `#8870de`, orange `#975692`). Sur l'écran de coupure, la même règle vaut pour **toutes** les teintes : la zone en évidence passe en or et encre estompés (et non en un gris), les autres zones ne sont estompées qu'une fois, le podium garde ses trois marches estompées chacune. US-FW-015 CA-11 ne donne que le blanc.
- **Cadre rouge (S2)** : 6 px, posé un pixel à l'intérieur du trait blanc du cadre de la zone (`ZoneGrid::WrongFrameAt`, `WrongFrameStroke`) ; `PlayerFrameAt` et `PlayerFrameGap` supprimés. La zone du joueur reste blanche, non estompée.
- **Verdict (S1)** : `SpeedResultScreen::verdict` (Validated, Missed, Over) porte la couleur ; le texte du bandeau en dérive. « À toi ! » et « X a buzzé » prennent le bandeau sobre `#4a27d6` (`BannerStyle::Calm`) en attendant la tranche 4 ; le cadre blanc du bandeau d'état est retiré (aplat).
- **Formes, à relever** : coche de 30 px (tracé de la maquette, pinceau de 4 px, écart de 12 px au texte, centrée avec le texte sur le bandeau « Validé », à gauche de « Buzz envoyé ») ; bouton enfoncé : disque rouge de 120 px, anneau blanc de 8 px, halo or de 12 px (1 et 2,5 unités de la maquette) ; le trait blanc de 1 px sous l'en-tête de l'ouverture et de « Buzz envoyé » est gardé sur le fond `#4a27d6` (la décision #128 ne retire que celui du bandeau du haut).
- **Hors CA, non fait** : la coche de « Réponse enregistrée » (`qcm-04`) n'est visée par aucun CA de la tranche.

**Conséquences** — code : `lib/rendering/` (Palette, ColoredText, ZoneStyle, BannerStyle, SpeedVerdict ; ScreenModel, DisplayState, ScreenPresenter, RetainingScreen, PodiumLayout, ZoneGrid) et `src/GfxScreen.h`, `src/main.cpp` ; quatre suites natives nouvelles (`test_palette`, `test_colored_text`, `test_zone_style`, `test_banner_style`) et des attentes réécrites (cadre rouge, segments, verdict). Docs : `DEBTS.md`, US-FW-009, 011, 012, 013, 015, 018, jalon. Le dessin n'est ni testé en natif ni constaté sur la dalle ; le build `esp32` n'a pas tourné dans la session (la CI fait foi).

**Condition de réouverture** — un smoke de la tranche 1 dont une couleur, une coche, un halo ou le contraste de la zone estompée sont illisibles ; une demande de ne pas estomper l'or de la zone en évidence à la coupure.


## #131 — feat(rendering): show the question and its choices like the mockup

**Date** : 2026-12-05. **Contexte** : tranche 2 du jalon « écrans des maquettes » (#128, points S5 et S6 tranchés par #129, palette posée par #130) : la question et ses quatre propositions, avec la pastille « Question N » séparée du titre et les cartes aux pastilles A à D, géométrie gardée (Q2).

**Décision** — le CDC, #128 et #129 tranchent tout ce qui est visible ; la session ne prend que les choix de réalisation ci-dessous, à relire en PR.
- **Où vit le choix** : `lib/rendering/ZoneStyle.h` (carte, texte, pastille, lettre, par zone), `ChoiceCardLayout.h` (taille de la pastille, place de la pastille et du texte), `QuestionTitleLayout.h` (pastille et titre), `TextArea.h` (la marge de 10 px de `DrawTextIn`, lue par les deux mises en page) ; `GfxScreen` ne choisit ni teinte ni taille et ne fait que dessiner (`ShowQuestionTitle`, `DrawZones`, `DrawBadge`).
- **Sans préfixe** : `DisplayState::ZoneTextsFor` rend les propositions du hub telles quelles ; la lettre est celle de la position de la zone (`ZoneStyle::letter`), couleurs `Palette::LetterA` à `LetterD`.
- **Pastille A à D, mesurée avec `TextLayout`** (largeurs réelles des trois polices) : 72 px (9 u de la maquette), retrait de 24 px, écart de 20 px au texte, réduite par pas de 8 px jusqu'à 40 px tant qu'un des quatre textes ne tient pas dans les 160 px de la zone ; une taille commune aux quatre cartes (la maquette n'en a qu'une). À 72 px il reste 256 × 160 px : 40 `W` tiennent pile (4 lignes de 30 px), les propositions réalistes de 40 caractères en 3 lignes de 38 px, 40 `¼` imposent 48 px (4 lignes ; ils débordaient de 40 px avant), 40 `—` débordent de 40 px même à 40 px (constat reporté inchangé). La lettre est en 38 px à partir de 56 px de pastille, en 30 px en dessous.
- **Pastille « Question N » et titre, mesurés** : pastille or (`.chip`), texte en encre, 50 px de haut (ligne de 40 px et deux retraits de 5 px), retraits de 20 px, 24 px d'écart au titre, groupe centré en hauteur ; le titre dispose de 780 × 326 px. Un titre réaliste de 243 caractères passe de 48 px à 38 px (5 lignes en minuscules, 6 en majuscules), 250 `W` tiennent (8 lignes de 30 px), 250 `—` ou `¼` (10 lignes, 400 px) débordent de 74 px et le bas du titre sort de 54 px de la dalle (la pastille ne remonte pas sous le bandeau du haut ; constat reporté figé par test).
- **Style de la carte** : aplat blanc (décision #129 S9 : texte en encre), or pour la zone en évidence avec une pastille inversée (fond encre, lettre or, comme `.card.hit .badge`) ; les autres cartes sont estompées en entier, pastille comprise (carte, texte, pastille et lettre à 0,4, comme `.card.dim`, une seule opacité : #129 S4) ; la zone du joueur reste vive avec son cadre rouge. La même règle vaut au résultat MCQ, à l'accusé, à l'appui et à la coupure (même `DrawZones`) ; à la coupure, les teintes sont estompées une fois.
- **Texte centré dans la place à droite de la pastille** (US-FW-008 CA-13 : texte centré), non aligné à gauche comme la maquette ; cartes de coins arrondis de 20 px (2,5 u), constante de `GfxScreen`.
- **Cadre rouge** : toujours posé un pixel à l'intérieur du bord de la carte (`ZoneGrid::WrongFrameAt` inchangé, le trait blanc de #130 n'existe plus : un pixel de carte blanche reste visible hors du rouge) ; ses coins suivent ceux de la carte et son intérieur est repeint de la couleur de la carte, plus du fond.
- **Écran du titre** : `QuestionTitleScreen` (pastille et titre) remplace le `TextScreen` « Question N : titre » ; sans `question_index` ou sans titre, l'écran reste inchangé comme avant. **À la coupure**, `RetainingScreen` atténue ce titre comme avant, en texte plein écran « Question N : titre » (US-FW-015 CA-2 ne dit rien de la pastille ; dette « Coupure sur l'écran du titre »).
- **Édition de liens** : `GfxScreen::zoneCount` devient `constexpr` ; `std::min` en lit la référence et une `static const` sans définition ne se lie pas en C++17 (le build `esp32` seul le montre ; vu à l'édition de liens du rendu hors dépôt).
- **Nombre de zones** : `ZoneGrid::ZoneCount` (4, zones A à D) est lu par `ZoneStyle` (une couleur de lettre par zone, au lieu d'un `% 4` en dur) et par `GfxScreen::zoneCount`.
- **Préfixe de la coupure** : « Question N : » est reconstruit dans `RetainingScreen` (`label + " : " + title`), dit dans la dette « Coupure sur l'écran du titre » avec sa condition de réouverture.
- **Historique repris des dettes** (raccourcies, 2026-12-05) : garantie des 250 caractères, sonde du 2026-11-22 sur les largeurs d'Oswald 30 px (interligne de 40 px, dalle utile de 780×460 px, soit 11 lignes) : un titre français réaliste de 250 caractères, en minuscules ou en majuscules, tient en 4 lignes (160 px) ; 250 caractères en mots de 18 `W` donnent 13 lignes, soit 520 px (60 px de trop), en mots de 14 `¼` (28 px, le glyphe le plus large) 16 lignes, soit 640 px (180 px de trop) ; 250 `¼` collés font 10 lignes (400 px) et tiennent (l'ancien chiffre « 13 lignes, 520 px » était inexact). Depuis la tranche 2, le titre dispose de 780 × 326 px : 250 `W` tiennent (8 lignes), 250 `—` ou `¼` débordent de 74 px et le bas sort de 54 px de la dalle. Preuves manquantes de l'écran de question : l'`esp32-build` de la CI compile `GfxScreen::ShowZones` et `ShowZonesUnderHeader` ; CA-12 est tenu en natif (`RetainingScreen` retient l'en-tête pour l'appui local, l'accusé a le sien), son dessin est à constater au smoke ; les propositions sont effacées à l'`auth_success` et à `question_open` depuis la décision #121 ; la pastille et les cartes se rendent dans une sprite hors dépôt. Marge de 10 px : `StatusBannerText::Margin` (décision #116, 780 px de la ligne du bandeau), `TitleZoneTest` de `test_text_layout` (décision #114, 800 px et 10 px en dur), les indices de taille de police 30 px de `GfxScreen` (`barFontSize`, `podiumNameFontSize`, `statusBannerFontSize`) et les quatre lignes de réglage de police des autres dessins de texte (hors `DrawFooterLabel`) ; `GfxScreen` ne peut pas lire une constante de `lib/` sans toucher à ses autres écrans ; un nom qui déborderait de `DrawTextIn` se verrait sur la dalle (deux lignes).
- **Hors CA, non fait** : la coupure ne dessine pas la pastille « Question N » ; la coche de « Réponse enregistrée » ; le texte aligné à gauche des cartes ; le trait de 1 px de la carte sous le cadre rouge.

**Conséquences** — code : `lib/rendering/` (Palette, ZoneStyle, DisplayState, ScreenModel, ScreenPresenter, RetainingScreen ; ChoiceCardLayout, QuestionTitleLayout, TextArea nouveaux) et `src/GfxScreen.h` ; deux suites natives nouvelles (`test_choice_card_layout`, `test_question_title_layout`), `test/mocks/RealFonts.h` (largeurs réelles, une copie de moins), les attentes de `« A : »` et de `« Question N : titre »` réécrites, les tests de `test_text_layout` qui figeaient le préfixe repris par les nouvelles suites. Flash `esp32` (CI de la PR #184) : 1 085 309 octets à `cd23b5f` (82,8 %), 1 091 065 après la tranche 1 (83,2 %), **1 092 389 après la tranche 2 (83,3 %, +1 324 octets)** ; RAM 14,9 %. Docs : `DEBTS.md`, US-FW-008, 011, 013, README des specs, jalon. Le dessin n'est ni testé en natif ni constaté sur la dalle (rendu seulement dans une sprite LovyanGFX 1.3.0 hors dépôt).

**Condition de réouverture** — un smoke de la tranche 2 dont une pastille, une couleur de lettre, le contraste d'une carte estompée ou le titre à 38 px est illisible ; un texte réel de quiz qui déborde de la place à côté de la pastille ; une demande d'aligner le texte à gauche ou de dessiner la pastille à la coupure.


## #132 — feat(rendering): show too late under the question header

**Date** : 2026-12-05. **Contexte** : tranche 3 du jalon « écrans des maquettes » (#128 Q3, palette posée par #130, question par #131) : « Trop tard » (`qcm-05`) à `timer_end` d'un mode armé, MCQ ou SPEED, et ce que la coupure en atténue (US-FW-011 CA-9, US-FW-012 CA-12, US-FW-015 CA-2). `timer_end` ne porte aucun champ et `LcdRenderer::retainedOpening` n'est pas effacé par une question MCQ : le numéro de l'en-tête demandait un choix de réalisation.

**Décision** — le CDC, #118 Q1/Q2, #128 Q3, #130 et #131 tranchent tout ce qui est visible ; la session ne prend que les choix de réalisation ci-dessous, à relire en PR.
- **Écran** : `TimeUpScreen` (`headerText`, `text` fixe « Trop tard ») remplace le `TextScreen` ; sous le bandeau du haut, l'en-tête de 60 px à gauche en 38 px sur `#4a27d6` avec son trait blanc (`DrawRuledHeader`, comme l'ouverture SPEED), puis, centrés dans la bande restante de 360 px, l'anneau rose `#ff8fa6` vide de 128 px (trait de 9 px, `DrawRing` de « Hors jeu ») et « Trop tard » en 48 px blanc. Ni zones, ni chrono ; `TappableZonesScreen` désactive les zones (branche générique, test `spec:`). Le libellé est un champ à valeur par défaut du modèle (pas de producteur qui le varie) plutôt qu'un littéral de `GfxScreen`.
- **Quel en-tête (choix de Claude)** : `LcdRenderer` retient, dans un seul champ `retainedQuestionHeader`, l'en-tête de la **dernière question affichée**, quel que soit son type : l'ouverture SPEED (`SpeedOpeningScreen::headerText`), le titre MCQ (`QuestionTitleScreen::label`) ou les propositions (`ZonesScreen::headerText`). Un message ignoré (propositions reçues par un buzzer armé, titre sans numéro) ne le touche pas ; l'`auth_success` l'efface ; `ScreenPresenter::ScreenFor` reçoit la valeur en paramètre et rend « Question » seul si elle est vide. Une question sans numéro (« Question » seul) remplace donc le numéro de la précédente. Écartés : réutiliser `retainedOpening` (jamais effacé par une question MCQ : « Question 5 » d'une SPEED sur un QCM) ; le lire dans `RetainingScreen` (`zonesHeader` n'est pas effacé à `question_open`, et c'est le décorateur de l'écran, pas du rendu des messages) ; ajouter le numéro à `timer_end` (le hub n'envoie rien, hors périmètre). Dette « Question retenue en deux champs ».
- **Coupure** : `DimmedScreen::timeUp` (avec `text` : le libellé) ; `GfxScreen::DrawDimmed` redessine l'anneau (`Palette::Dimmed(Pink)` = `#9751c2`) et « Trop tard » (`#977ee5`) par `DrawTimeUpGroup`, la même fonction que l'écran vivant avec `dimmed`, dans la bande de y 120 à 480 : mêmes positions (anneau centré en (400, 257), libellé à y 376), vérifiées par une trace d'appels sur un faux `LGFX_Device` hors dépôt. L'en-tête n'est pas redessiné (le bandeau rouge le remplace, #118 Q2). Sixième contenu exclusif de `DimmedScreen` : dette mise à jour.
- **Refactor** : `DrawRingAndTitle` porte l'anneau puis le titre en 48 px, commun à `DrawRingStack` (Hors jeu, Connexion refusée) et à « Trop tard » ; `DrawRing` prend `dimmed`.
- **Inchangé, comme demandé** : SPEED sans buzz (`timer_end` puis `question_result` dans le même tour, l'écran n'est jamais lu, S1) ; la rupture de mise en page avant le résultat MCQ (dette nommée, mise à jour) ; un buzzer Inerte garde son écran.

**Conséquences** — code : `lib/rendering/` (ScreenModel, DisplayState, ScreenPresenter, RetainingScreen, LcdRenderer) et `src/GfxScreen.h` ; aucune suite nouvelle, des attentes réécrites (`TextScreen{"Trop tard"}` dans `test_lcd_renderer`, `test_screen_presenter`, `test_retaining_screen`, `test_connection`) et des tests ajoutés (`LcdRendererTimeUpHeaderTest`, `TimeUpHeaderRenderingTest`, coupure de `test_retaining_screen`, zones tactiles). Le dessin n'est pas testé en natif (rendu seulement contre un faux `LGFX_Device` hors dépôt, pas contre LovyanGFX 1.3.0) ni constaté sur la dalle ; le build `esp32` n'a pas tourné dans la session (plateforme PlatformIO injoignable) : flash à lire dans la CI (83,3 % après la tranche 2, 1 092 389 octets). Docs : `DEBTS.md`, US-FW-011, 012, 015, jalon, README des specs.

**Condition de réouverture** — un smoke de la tranche 3 dont l'anneau, le trait de l'en-tête, le libellé ou leur atténuation à la coupure sont illisibles ou sautent ; un joueur qui voit « Question » seul alors qu'une question est jouée ; l'arrivée de la tranche 4 (ouverture, « À toi ! », « X a buzzé »), qui peut fondre `retainedOpening` et `retainedQuestionHeader` ; un chrono (#99) qui rendrait l'anneau non vide.


## #133 — feat(rendering): show the speed opening, the turn and the lock like the mockup

**Date** : 2026-12-06. **Contexte** : tranche 4 du jalon « écrans des maquettes » (#128, points S3, S4, S7 et S9 tranchés par #129, palette posée par #130) : l'ouverture d'une question de rapidité (`speed-01`), « À toi ! » (`speed-03`) et « X a buzzé » (`speed-04`), géométrie gardée (Q2). US-FW-012 CA-1, CA-5, CA-8, CA-9, CA-15 ; US-FW-015 CA-2 ; US-FW-016 CA-9.

**Décision** — le CDC, #128 et #129 tranchent tout ce qui est visible ; la session ne prend que les choix de réalisation ci-dessous, à relire en PR.
- **Où vit le choix** : `lib/rendering/ReliefButton.h` (couches du bouton, hauteur, centrage), `StatusBannerStyle.h` (bandeau, couleur du nom, du titre et du pied), `StatusBannerText::Colored` (segments du bandeau), `BannerStyle::YourTurn`, `Palette::ButtonHighlight` (`#ff6a6a`) ; `GfxScreen` ne choisit ni teinte ni mesure et lit ces types (`DrawReliefButton`, `ShowStatusBanner`, `DrawStatusBanner` qui prend maintenant un `ColoredText`).
- **Bouton en relief (S7, mesures laissées à la session)** : une pile de disques pleins, la dalle n'ayant ni dégradé ni ombre portée : ombre (noir à 35 % sur `#5228d4` = `#351a8a`, décalée de 5 px vers le bas), anneau blanc (rayon 35), disque rouge `#e8174f` (rayon 30, les 60 px actuels), reflet `#ff6a6a` (disque plein de rayon 9 centré à (-9, -12) du centre : le 35 % / 30 % de la maquette ramené à 60 px, sans le dégradé). Anneau et ombre de 5 px : 0,9 u sur 10 u de la maquette, ramenés à 60 px. Le dessin fait 75 px de haut (haut de l'anneau, bas de l'ombre) et est centré dans le pied de 80 px (disque à y 37, 3 px sous le bord bas pour l'ombre) ; le libellé est centré sur le disque. L'écart de 24 px du libellé est compté depuis le disque, comme la maquette : l'anneau le mord de 5 px. L'ombre à 35 % est un `Mix` (une seule teinte, le fond étant uni), pas une transparence.
- **« À toi ! » (CA-8, Q5, Q6, S9)** : bandeau or `#ffd23f` plein, fixe, texte en encre `#1b1058`, titre retenu blanc, pied « Réponds à voix haute » lavande `#d9ccff`. **« X a buzzé » (CA-9, S3, S4)** : bandeau `#4a27d6` (`BannerStyle::Calm`, inchangé), nom en or et « a buzzé » en blanc (deux segments), titre retenu blanc estompé à 0,4 sur `#5228d4` = `#977ee5` (RVB 565 `0x93FC`), pas de pied.
- **Quel bandeau (choix de Claude)** : `StatusBannerStyle::For(screen)` lit `screen.name` : vide, c'est « À toi ! » (déjà la convention du modèle, commentée sur `StatusBannerScreen`) ; non vide, c'est « X a buzzé ». Écarté : un champ ou une variante de plus dans `StatusBannerScreen` (changerait tous les constructeurs positionnels de ses tests et producteurs sans qu'un cas le demande). Dette « Bandeau d'état : « À toi ! » reconnu à un nom vide ».
- **Segments (S3)** : `StatusBannerText::Colored` réutilise la troncature du nom seul (`FitName` ; `Fit`, restée sans appelant de production, a été supprimée en revue) ; sans nom, la partie fixe seule dans la couleur du texte. `GfxScreen::DrawStatusBanner` dessine le `ColoredText` par `DrawTextIn` (qui met en page `Plain()` et dessine chaque morceau de sa couleur) ; avec coche (« Validé »), il garde le texte d'une couleur.
- **Coupure (US-FW-015 CA-2)** : rien à changer. `RetainingScreen::DimTitleOnly` atténue déjà le titre seul dans la zone de 280 px, `GfxScreen::DrawDimmed` le dessine en `Palette::Dimmed(White)` : la même teinte que le titre vivant de « X a buzzé » (il ne bouge pas à la coupure), et le titre blanc de « À toi ! » et de l'ouverture passe à `#977ee5` comme avant ; ni bandeau, ni pied, ni bouton à la coupure.
- **US-FW-016 CA-9** : seul l'état allumé de « À toi ! » est dessiné, fixe ; l'état éteint `#4a27d6` n'est pas dessiné (pas de clignotement : Q6).
- **Inchangé** : en-tête « Question N » de l'ouverture sur `#4a27d6` avec son trait blanc (posés par la tranche 1) ; libellé « Appuie sur le bouton rouge » blanc (la maquette ne le teint pas) ; bouton enfoncé de « Buzz envoyé » (tranche 1) ; géométrie des trois zones (60, 280, 80 px).
- **Hors CA, non fait** : dégradé du reflet, animation du bouton, capsules, chrono, variante « urgent ».

**Points à challenger (revue de la PR #186)** — (1) le commit `4c7a313` est préfixé `green:` alors qu'il câble seulement l'adaptateur `GfxScreen.h` (non testable en natif, sans red ni mutation, assumé dans DEBTS) : un préfixe `refactor:` ou adaptateur aurait été plus honnête ; non réécrit faute de force push. (2) Le mutant survivant sur les décalages du reflet (-9, -12, rayon 9, testés par inégalités seulement) est tué par un test d'égalité né vert, ajouté en revue (`TheHighlightIsAtMinusNineAndMinusTwelveWithARadiusOfNine`, mutant dy -11 constaté rouge). (3) Deux doublons nommés ou levés en revue : le blanc estompé est désormais `Palette::DimmedWhite` ; la règle « nom vide = À toi ! » (`StatusBannerStyle::For` et `StatusBannerText::Colored`) reste en deux copies, ajoutée à la dette « Bandeau d'état : « À toi ! » reconnu à un nom vide ».

**Conséquences** — code : `lib/rendering/` (BannerStyle, Palette, StatusBannerText ; ReliefButton et StatusBannerStyle nouveaux) et `src/GfxScreen.h` ; deux suites natives nouvelles (`test_relief_button`, `test_status_banner_style`) et des tests ajoutés à `test_banner_style`, `test_palette`, `test_text_layout`. Le dessin n'est pas testé en natif : compilé contre les en-têtes réels de LovyanGFX 1.3.0 (plate-forme framebuffer, `-Werror=switch -Wall`, sans avertissement) et rendu hors dépôt dans une sprite 800 x 480 (ouverture, « À toi ! », « X a buzzé », nom de 50 `W` tronqué), non constaté sur la dalle ; le build `esp32` n'a pas tourné dans la session (plateforme PlatformIO injoignable) : flash à lire dans la CI (83,3 % après la tranche 3 ; aucune police ni aucun asset ajouté). Docs : `DEBTS.md`, US-FW-012, 015, 016, jalon, README des specs.

**Condition de réouverture** — un smoke de la tranche 4 dont le bouton (reflet, anneau, ombre), l'encre sur or de « À toi ! », le nom or ou le titre estompé est illisible ; une demande du dégradé du reflet ou de l'animation du bouton ; le clignotement de « À toi ! » (US-FW-016), qui dessinerait l'état éteint ; un nom vide réellement émis par le hub.

## #134 — feat(rendering): show the start and waiting screens like the mockup

**Date** : 2026-12-06. **Contexte** : tranche 5 du jalon « écrans des maquettes » (#128, palette posée par #130, pile de « Hors jeu » de #86 à #89) : l'init (`start-01`), D4 (`auth_success`, `start-04`) et D3 (`game_resumed`, `start-03`), géométrie gardée (Q2). US-FW-010 CA-1, CA-4, CA-5, CA-7 ; US-FW-019 CA-1, CA-8. Périmètre « A » figé : ni logo, ni `start-02`, ni D5, ni clignotement, chrono, batterie, capsules.

**Décision** — le CDC, #128 et #129 tranchent tout ce qui est visible ; la session ne prend que les choix de réalisation ci-dessous, à relire en PR.
- **Init (CA-1, CA-7)** : rien à changer. Depuis la tranche 1 (#130), `GfxScreen::Show` peint le fond `#5228d4` et `main.cpp` l'efface en `Palette::Background` (plus en noir) ; les trois lignes « Buzz’ », « O’Live », « Connexion… » restent un `TextScreen` blanc sous le bandeau, sans logo ni bandeau en pied (rendu hors dépôt relu). Aucun test ajouté pour l'init : les tests existants figent déjà le texte.
- **Un modèle d'écran, `WaitingScreen`** (`ScreenModel.h`) : `title`, `subtitle`, `symbol` (`WaitingSymbol::Kind::Clock` pour D4, `Play` pour D3). `ScreenPresenter` le rend pour `auth_success` et `game_resumed` (aussi quand une question est armée) ; `DisplayState` porte les quatre textes (`WaitingForGameMasterTitle` et `…Subtitle`, `GameResumedTitle` et `…Subtitle`) et `LcdTextFor` ne connaît plus ces deux messages. Texte, routage, bandeau, zones inactives et mode inchangés. Écarté : garder un `TextScreen` de deux lignes séparées par `\n` et couper la chaîne dans l'adaptateur (logique de présentation dans `src/`, non testable).
- **Les formes, `lib/rendering/WaitingSymbol.h`** : le tracé de la maquette (viewBox 36, centre 18) ramené à l'échelle 128/36 de l'anneau, comme le cadenas, arrondi au pixel et relatif au centre de l'anneau. Horloge : ligne brisée ouverte (0, -30), (0, 2), (21, 14), trait de 11 px (`M18 9.5V18.5L24 22`, 3 u). Triangle : polygone plein (-12, -23), (25, 0), (-12, 23), trait de 7 px aux jointures rondes (`M14.5 11.5L25 18L14.5 24.5Z`, 2 u). Testé en natif (valeurs et contrat « le symbole tient dans l'anneau »).
- **Le dessin (`GfxScreen`)** : `ShowWaiting` reprend `DrawRingStack`, qui prend maintenant les lignes en liste et la couleur de l'anneau (« Hors jeu » et « Connexion refusée » : deux lignes, rose, inchangés) ; D3 et D4 : anneau or `#ffd23f` de 128 px (trait de 9 px), titre blanc en 48 px, **une** ligne lavande en 38 px. La pile d'une ligne fait 288 px (128 + 24 + 62 + 24 + 50) et est centrée sous le bandeau, comme le `flex` de la maquette ; ce n'est pas la hauteur de 362 px de « Hors jeu » (choix de Claude, à relire). Le symbole est un pinceau rond (rayon = trait / 2, 5 px et 3 px), le triangle rempli puis cerné. Mesures : « En attente du maître du jeu » 472 px et « Partie en cours » 261 px en 48 px tiennent sur une ligne de 780 px (test `WaitingScreenLayoutTest`).
- **Coupure (US-FW-015 CA-2, choix de Claude)** : `RetainingScreen` atténue D3 et D4 comme avant, en texte plein écran de deux lignes (`titre\nsous-titre`) : à la coupure, l'anneau disparaît. Précédent #131 (la pastille). Dette « D3 et D4 atténués à la coupure comme un texte de deux lignes ».
- **Hors CA, non fait** : logo, bandeau « Connexion… » en pied, `start-02`, D5, animations.

**Points à challenger** — (1) les deux `red:` de `WaitingSymbol` et le `red:` du modèle échouent à la **compilation** (type, en-tête ou méthode absents), faute d'un squelette qui compile : la raison est la bonne (l'unité n'existe pas) mais ce n'est pas un échec de valeur ; (2) le dernier commit d'adaptateur est préfixé `feat:` (pas `green:`), sans test natif ni mutation : le dessin n'a que le rendu hors dépôt ; (3) la pile d'une ligne centrée sur 288 px et la coupure en deux lignes sans anneau sont des choix de Claude ; (4) l'horloge et le triangle : deux tracés de la maquette, arrondis au pixel (trait de 11 et 7 px, pinceau de 5 et 3 px).

**Conséquences** — code : `lib/rendering/` (`WaitingSymbol.h` nouveau ; `ScreenModel`, `DisplayState`, `ScreenPresenter`, `RetainingScreen`) et `src/GfxScreen.h` ; une suite native nouvelle (`test_waiting_symbol`) et des tests réécrits ou ajoutés dans `test_screen_presenter`, `test_lcd_renderer`, `test_connection`, `test_rendering`, `test_retaining_screen`, `test_text_layout`. Le dessin n'est pas testé en natif : compilé contre les en-têtes réels de LovyanGFX 1.3.0 (plate-forme framebuffer, `-Wall -Wextra -Werror=switch`) et rendu hors dépôt dans une sprite 800 x 480 (D4, D3, init, « Hors jeu » relus), **non constaté sur la dalle**. Le build `esp32` n'a pas tourné dans la session (PlatformIO injoignable) : flash à lire dans la CI (83,5 % attendu, quelques centaines d'octets de plus ; aucune police ni aucun asset). Docs : `DEBTS.md`, US-FW-010, US-FW-019, jalon, README des specs.

**Condition de réouverture** — un smoke de la tranche 5 où l'anneau, l'horloge ou le triangle est mal centré ou illisible, où la pile d'une ligne paraît trop haute ou trop basse, ou où le saut à la coupure gêne ; le logo de l'init (dette) ; le clignotement du bandeau d'init (US-FW-016) ; US-FW-015 CA-2 qui demande l'anneau estompé.


## #135 — fix(rendering): keep the ring and icon dimmed under the connection loss on the waiting screens

**Date** : 2026-12-06. **Contexte** : à la coupure, D4 (`auth_success`) et D3 (`game_resumed`) perdaient leur anneau et leur symbole : la décision #134 les retenait en texte plein écran de deux lignes (comme #131 pour la pastille). Olivier a constaté l'écart au smoke O13 de la PR #187 et demande que l'anneau et l'icône restent visibles, atténués : la condition de réouverture de la dette « D3 et D4 atténués à la coupure comme un texte de deux lignes » est remplie.

**Décision** — comportement demandé par Olivier (smoke O13 de la PR #187), écrit comme amendement de US-FW-015 CA-2 : « D3 et D4 : à la coupure, l'anneau or et son symbole (horloge pour D4, triangle de lecture pour D3), le titre et le sous-titre sont redessinés estompés (chaque teinte à 40 % sur le fond, `Palette::Dimmed`), sous le bandeau rouge, aux mêmes positions que l'écran vivant (pas de saut). » Les choix de réalisation :
- **Modèle** : `DimmedScreen::waiting`, un `std::optional<WaitingScreen>` (titre, sous-titre, symbole), septième contenu exclusif ; `operator==` le compare (test du champ obligatoire, dette « Égalité des modèles écrite à la main »). `RetainingScreen` y met le `WaitingScreen` retenu tel quel au lieu du texte `titre\nsous-titre` : une seule définition du contenu, celle de l'écran vivant. Écarté : recopier titre, sous-titre et symbole en trois champs de `DimmedScreen` (trois sources pour une même chose).
- **Dessin** : `GfxScreen::DrawDimmed` appelle `DrawDimmedWaiting`, qui reprend les mêmes fonctions que `ShowWaiting` avec `dimmed` : `DrawRingStack` est scindée en `DrawRingStack` (fond et bandeau du haut) et `DrawCenteredStack` (pile centrée dans une bande, `dimmed` : anneau or, titre blanc 48 px et sous-titre lavande 38 px estompés), `DrawWaitingSymbol` prend `dimmed` (or estompé). Aucune copie du dessin.
- **Position** : la pile est centrée dans la bande sous le bandeau du haut seul (`topBarHeight`, y 60 à 480), comme l'écran vivant, et non sous le bandeau rouge : anneau de y 126 à 254 (centre (400, 190)), titre à y 278 à 340, sous-titre à y 364 à 414, soit 288 px de pile ((420 - 288) / 2 = 66 au-dessus). Le bandeau rouge (y 60 à 120) est peint après et ne touche pas l'anneau (6 px d'écart) : vérifié par calcul, pas à la dalle. Centrer sous le bandeau rouge (y 120 à 480) aurait fait descendre la pile de 30 px (saut).
- **Hors périmètre, inchangé** : « Hors jeu » et « Connexion refusée » (même pile, rose, non estompés), le texte d'en-tête, les animations, tout autre écran.

**Points à challenger** — (1) la teinte estompée du sous-titre : lavande `#d9ccff` à 40 % sur le fond (`Palette::Dimmed(Lavender)`), non fixée par le CDC (la règle « chaque teinte à 40 % » le couvre sans le nommer) ; (2) la position identique à l'écran vivant (centrage avec `topBarHeight`), choix de session : le CDC dit « mêmes positions » sans chiffre ; (3) le commit `green:` qui câble `RetainingScreen` touche aussi l'adaptateur `GfxScreen.h`, sans test natif possible, pour que le dessin ne régresse pas entre deux commits (précédent : dette `db5b905`) ; (4) `DimmedScreen::waiting` est un septième champ exclusif : la dette « sept contenus » reste ouverte.

**Conséquences** — code : `lib/rendering/` (`ScreenModel.h`, `RetainingScreen.h`) et `src/GfxScreen.h` ; tests : `test_screen_model` (égalité), `test_retaining_screen` (D4, D3, remplacement de l'écran d'avant), `test_connection` (D4 réécrit, D3 de bout en bout `spec:`). Le dessin n'est pas testé en natif et jamais constaté sur la dalle (smoke : oui) ; il a été compilé en syntaxe contre LovyanGFX 1.3.0 (`-Wall -Werror=switch`, backend framebuffer). Docs : `DEBTS.md` (dette « D3 et D4 atténués… » soldée et supprimée, « sept contenus » mise à jour), US-FW-015, jalon.

**Condition de réouverture** — un smoke où l'anneau ou le symbole estompé est illisible, saute à la coupure ou mord le bandeau rouge ; une demande d'un autre rendu du sous-titre estompé ; un huitième contenu de `DimmedScreen` (dette « sept contenus »).


## #136 — chore(scripts): check the fine geometry of the target screens on the panel

**Date** : 2026-12-06. **Contexte** : les tranches 1 à 5 du jalon « écrans des maquettes » (#130 à #134, #135) ont posé la palette et les formes statiques, sans jamais les voir sur la dalle : le dessin n'est pas testable en natif et le dépôt n'a aucun outil de mesure (ni capture, ni `readRect`). La tranche 6 (JALON §7) devait choisir le moyen de constat, que le cadrage (#128) laissait ouvert.

**Décision** — le constat se fait **à l'œil d'Olivier, sur la dalle**, par un script de smoke PowerShell 7 **hors dépôt** (comme tous les smokes précédents), avec le faux hub embarqué (précédent PR #176) :
- **Moyen** : questions guidées, écran par écran, réponses courtes et en positif (couleur nommée, forme, position relative « centré / décalé », « lisible oui / non »). Écarté : des photos de la dalle (angle et lumière faussent les mesures fines), un outil de mesure dans le firmware (hors d'une tranche `chore`).
- **Ce qui n'est pas constaté** : toute mesure au pixel (disque de 120 px, anneau de 8 px, halo de 12 px, coche de 30 px, cadre de 6 px, pile de 288 px, marches de 128, 88 et 60 px) reste « non constatée » (précédent #118). Les valeurs chiffrées sont une cible, jamais une assertion. La dalle est une TN : les teintes voisines (or et jaune, lavande et blanc, estompé et violet) sont jugées de face, sans valeur exacte.
- **Périmètre** : les écrans des tranches 1 à 5 et les dessins monochromes du jalon 2 (tranches 2 à 4), jamais vus sur la dalle : init, D3, D4 ; MCQ (titre, propositions, appui, enregistré, « Trop tard », résultats) ; SPEED (ouverture, « Buzz envoyé », « À toi ! », « X a buzzé », « Raté », résultats) ; coupure sur un MCQ, un SPEED, D3 et D4 ; podium, « Hors jeu », « Connexion refusée » ; socle de la palette.
- **Aucun code touché** : la PR ne contient que de la documentation ; le titre `chore(scripts)` est celui du lot (#128), gardé tel quel bien que le script reste hors dépôt (point à challenger).

**Points à challenger** — (1) le titre `chore(scripts)` pour une PR de documentation seule ; (2) 85 observations et 60 à 75 minutes la première fois : le script sait ne rejouer que certaines scènes (`-Scenes`) ; (3) le podium est joué avec le format `game_completed` lu dans US-FW-018, jamais émis par le hub réel ; (4) le faux hub est seul à parler : aucun message réel du hub n'est exercé ; (5) le CDC et la maquette `start-04` se contredisent (titre sur une ligne ou deux) : le script suit le CDC.

**Conséquences** — documentation : cette entrée, la ligne « Avancement » du JALON et la dette « Rendu cible : mesures au pixel non constatées sur la dalle » (reformulée avec le constat). Aucun code, aucun test. Le résultat du smoke est consigné dans le corps de la PR.

**Constat (2026-12-06, `main` à `875ff63`)** — smoke joué par Olivier sur le CrowPanel 5″ Basic : 14 assertions sur 14, 85 observations dont 84 « oui ». Le seul « non », O42 (« coche au centre du disque » de « Buzz envoyé »), est une question mal posée : la coche est dans l'en-tête, avant le texte (JALON S7, US-FW-012 CA-6) ; la photo de la dalle la montre en or. Aucun écart de dessin : la dette devient « mesures au pixel non constatées ».

**Condition de réouverture** — un écart constaté au smoke (couleur, forme ou position non conforme à la maquette) : une session `fix(rendering)` par écart ; un outil de mesure au pixel ; un deuxième CrowPanel (IPS).


## #137 — docs(specs): frame the game ambiance milestone on the buzzer

**Date** : 2026-12-06. **Contexte** : cadrage transverse d'Olivier du 2026-12-06 (`grill-cadrage`, sept questions : jalon « ambiance de partie », lot A = `game_started` / `start-05` et `intermediate_ranking` / `rank-01`, ordre hub puis Angular et firmware ; `cadrage-jalons-2026-12-06.md`, hors dépôt). Cette session est la part firmware (tranche 1, docs seule). Relevé du réel (firmware `6ff051f`, hub `7295620` en lecture seule) : le hub n'émet ni `game_started` ni `intermediate_ranking` (`trigger_intermediate_ranking` n'est pas dans la table des traitements de `ws-route.ts` ; `POST /start` ne diffuse rien, US-010 CA-61 repoussé par la décision hub #162) ; le firmware n'a ni lecture de ces messages (`HubMessage` : ni `quiz_name`, ni `question_count` ; `RankingLine` : ni `participant_order`, ni `buzzer_username`), ni écran, ni aiguillage ; aucune minuterie d'écran ; flash à environ 83,5 %. US-014 du hub fixe la forme de `intermediate_ranking` (`ranking[]` de `{rank, participant_name, participant_order, cumulative_score, total_time_ms}`, tous les participants, ex æquo 1, 1, 3, identique pour tous, accepté avant toute question, refusé hors partie active) ; le hub expose `buzzer_username` par participant (US-010 CA-68) et `buzz_locked` le porte déjà.

**Décision** (choix d'Olivier du 2026-12-06) —
- **D1, forme de `rank-01`** : **trois lignes dans le style de la maquette `rank-01`** (cercle or, argent, orange, rang du hub, nom, score), plus la ligne du buzzer s'il est hors podium. Ce **n'est pas** le podium de US-FW-018 (qui reste distinct : `game_completed`, trois marches, « Classement final »). La liste de sept lignes de US-FW-017 (décision #60) est **abandonnée**. De la maquette `rank-01-interim.html` et de `mockup.css`, la spec reprend : le cercle de rang (or `#ffd23f`, argent `#d9dcec`, orange `#ff9a2e`, encre `#1b1058`, par place d'arrivée), le fond de ligne translucide aux coins arrondis (mélange précalculé sur `#5228d4`), le nom à gauche en blanc, le score à droite en or, l'en-tête centré, les cotes `.rows`, `.row`, `.pos` à 8 px l'unité ; elle ne reprend pas : le temps, la ligne blanche `.me`, le rang et les points du bandeau, `rank-01b`, `rank-01c`. **L'en-tête peut rouvrir #123** : #123 (2026-12-05) a tranché le seul podium (« Classement final » centré en 30 px, sans trait) et notait que US-FW-017 CA-7 centrait aussi « Classement provisoire » ; la maquette `rank-01` montre un en-tête centré. **Par défaut, US-FW-017 CA-2 étend #123** (centré, 30 px, `#4a27d6`, sans trait) ; si Olivier veut l'en-tête à gauche en 38 px (#118 Q1), #123 est rouverte et le trait est à trancher. Écartés : le podium de US-FW-018 réutilisé ; la liste de sept lignes avec temps.
- **D2, identification** : chaque ligne du `ranking` porte **`buzzer_username`** (texte, ou `null` sans siège) ; le firmware le compare à l'`username` reçu dans `auth_success` ; le message reste **identique pour tous** (US-014 CA-12). **Contrat à porter par le hub** (cadré dans sa propre session) : `buzzer_username` sur chaque ligne de `intermediate_ranking`. Écartés : un message d'identité propre à chaque buzzer, un champ « moi » (contredisent CA-12), `participant_name` = `username` (décision #31, contredite par le hub).
- **D3, ligne du buzzer** : hors podium, « Ne · nom · N pts » (rang du hub, nom, score), **sans temps** ; **aucune ligne de plus** et **aucune marque** s'il est sur le podium. Rendu retenu par la spec (à confirmer en revue) : le rang du hub en nombre dans un cercle neutre, comme les autres lignes, sans « e » ni ligne « … ».
- **D4, `start-05`** : du texte sur le fond violet comme D4 : nom du quiz en blanc à 48 px, « N questions » en lavande à 38 px, **sans anneau ni capsule**, **aucune géométrie neuve** (la pile de D4 sans l'anneau).
- **D5, sans minuteur** : `start-05` est **tenu par le maître** jusqu'à la première question, **sans minuteur** ; `rank-01` **sans minuteur** ; le classement se montre **sur action du maître**, optionnel entre deux questions ; `game_started` **n'enchaîne pas seul** sur la première question (bouton Angular « Lancer la première question »).
- **D6, `player_count` retiré** (écart signalé, avalisé par défaut) : `game_started` ne porte que le nom du quiz et le nombre de questions ; D5 sur deux lignes ; US-FW-019 CA-2, CA-3, CA-5, CA-8 et le constat associé réécrits.
- **Hors jalon** : `game_end` et `rank-03` (lot B), `question_media` et `pre-*` (lot C, après un CrowPanel Advanced), plusieurs vrais buzzers, classement intermédiaire automatique.

**Constats reportés d'office** (écrits tels quels, **points à challenger en PR**) —
1. Sortie de `start-05` : le premier message qui produit un écran la remplace (`question_title` en QCM, `question_open` en rapidité).
2. Sortie de `rank-01` : idem, le prochain message qui produit un écran.
3. Perte de liaison pendant D5 ou `rank-01` : écran retenu et atténué sous le bandeau de coupure (US-FW-015) ; branches à ajouter dans `RetainingScreen` et `GfxScreen` au code.
4. Reconnexion : `auth_success` donne D4, puis `game_resumed` donne D3 ; D5 et `rank-01` ne sont pas rejoués (un buzzer connecté après `/start` ne voit jamais D5).
5. `game_started` rendu dans tous les modes sauf Éliminé, le buzzer repasse Inerte (US-FW-019 CA-4) ; un message inexploitable désarme quand même (vérifié : le répartiteur lit le type seul).
6. `intermediate_ranking` reçu par un buzzer armé : ignoré (US-FW-017 CA-5) ; reçu par un buzzer Inerte, y compris après réponse, buzz ou invalidation : remplace l'écran.
7. Bandeau du haut : nom seul ; capsules, `rank-01b` (« Tu es en tête ! ») et `rank-01c` non faits (remplacés par D1).
8. Ex æquo : rangs du hub repris sans recalcul (1, 1, 3) ; moins de trois participants : autant de lignes que de participants ; plafond hub : dix.
9. Buzzer sans siège ou absent de la liste : trois lignes seules.
10. Éliminé : silence total, rien reçu.
11. Noms longs tronqués par « … » selon les largeurs réelles (US-FW-018 CA-3).
12. Smoke futur : touches `game_started` et `intermediate_ranking` à ajouter au faux hub (`scripts/fake-hub.ps1`).
13. Temps total : non affiché.

**Conséquences** — documentation seule : aucun code, aucun test, aucun script, aucun smoke, aucune maquette (leurs blocs de spec disent encore « à définir » : à reporter hors de cette session) ni CDC (lecture seule). Nouveau : `docs/specs/JALON-ambiance-de-partie.md` (périmètre, hors jalon, tranches, contrat attendu du hub, constats, dettes). Modifiés : US-FW-017 (réécrite, CA-1 à CA-10), US-FW-019 (D5, D6), US-FW-018 (constat 1 : le podium reste distinct de `rank-01`, rien ne change à `game_completed`), les jalons 1, 2 et 3 (mentions « hors jalon »), `docs/specs/README.md`, `DEBTS.md` (entrées reformulées ; nouvelles : classement intermédiaire automatique, géométrie fine et polices lissées, constats d'office). Tranches firmware ensuite : `feat(rendering): show the game start like the mockup` (US-FW-019 D5), puis `feat(rendering): show the intermediate ranking like the mockup` (US-FW-017). **Hub** : aucun changement ici ; contrat attendu dans le jalon §6 pour la session de cadrage hub.

**Points à challenger** — (1) l'en-tête de `rank-01` (étend #123 par défaut) ; (2) « Ne » de D3 rendu en nombre sans ordinal, séparation sans « … » ; (3) le buzzer Inerte qui a répondu, buzzé ou est invalidé perd son écran au classement (constat 6) ; (4) D5 reste indéfiniment si le maître n'envoie rien (constat 1) ; (5) les cotes de `rank-01` (lignes de 50 px, colonne du nom de 566 px) sont reprises de `mockup.css` et calculées en session, non mesurées ; (6) `player_count` retiré sans avis du hub, qui ne l'émet pas.

**Condition de réouverture** — Olivier demande l'en-tête à gauche en 38 px (rouvre #123) ; un smoke où les lignes, le cercle de rang ou la ligne du buzzer sont illisibles ou mal placés ; le hub refuse `buzzer_username` dans `intermediate_ranking` (retour à une autre identification) ou émet `game_started` avec d'autres champs ; un maître du jeu qui oublie le bouton (classement automatique) ; le lot B (`game_end`, `rank-03`).

## #138 — docs(specs): frame the smooth fonts spike on the buzzer

**Date** : 2026-12-06. **Contexte** : le crénelage des textes et des formes (polices Oswald 1 bit, `fillCircle`, `fillRoundRect`, `fillTriangle`) ; Olivier a chiffré les options dans une session d'investigation du 2026-12-06 puis choisi le spike « A + B » sur le CrowPanel 5″ Basic. Cette session est le cadrage (docs seule) ; le code suit en tranches. Détail : `docs/specs/SPIKE-polices-et-formes-lissees.md`.

**Décision** (choix d'Olivier du 2026-12-06 : spike A + B d'abord, cadrage `docs(specs)` en premier) —
- **S1, périmètre** : A (polices VLW lissées) et B (`fillSmoothCircle`, `fillSmoothRoundRect`) sur **un seul écran pilote**, la question à choix multiples (proposé, à confirmer en revue), avec un jeu de glyphes réduit. Triangle et arc non lissés, hors périmètre.
- **S2, écartés** : sprite plein écran (C, n'adoucit rien), LVGL (D, à reconsidérer après le spike, avec l'Advanced ou pour de vraies animations).
- **S3, ordre** (proposé par la session) : B d'abord (`feat(rendering)`, sans flash), puis A (`chore(rendering)`, derrière un drapeau de build), puis une décision `docs(specs)`.
- **S4, flash et partition** : marge de 218 331 octets pour un surcoût estimé à environ 200 Ko (non mesuré) ; la partition (table sans OTA, environ 2 Mo) n'est décidée qu'au vu de la mesure, jamais dans une PR de rendu.
- **S5, rouvre** la dette « Polices en 1 bit » et « Géométrie fine et polices lissées » : l'évaluation se fait d'abord sur le Basic, plus seulement sur l'Advanced. Le spike est **hors du jalon « ambiance de partie »** mais précède ses tranches 2 et 3.

**Fichiers** : `docs/specs/SPIKE-polices-et-formes-lissees.md` (nouveau), `docs/specs/README.md`, `docs/specs/JALON-ambiance-de-partie.md` (§1), `DEBTS.md` (deux entrées reformulées).

**Condition de réouverture** : le surcoût de flash ne tient pas sans changer de partition ; le temps de dessin devient visible ; l'écart de largeurs casse la géométrie validée ; Olivier choisit un autre écran pilote.

---

## #139 — feat(rendering): smooth the cards and badges of the question choices

**Date** : 2026-12-06. **Contexte** : tranche 2 du spike « formes et polices lissées » (décision #138, option B). `DrawZones`, `DrawBadge` et `DrawWrongFrame` dessinaient avec `fillRoundRect` et `fillCircle`, aux bords crénelés. Signatures lues dans LovyanGFX 1.3.0 (`LGFXBase.hpp`, `LGFXBase.cpp`) : `fillSmoothRoundRect(x, y, w, h, r, color)` et `fillSmoothCircle(x, y, r, color)` acceptent toute couleur par `const T&` (les `uint32_t` de `Palette` sont du RVB 888, comme pour les formes non lissées) ; elles n'ont **pas de paramètre de fond** : le lissage lit le pixel déjà dessiné (`fillRectAlpha`, panneau relu) et le mélange.

**Décision** —
- **S1** : les trois fonctions passent aux formes lissées, mêmes rayons, couleurs et cotes ; rien d'autre ne change.
- **S2, fond** : aucune couleur de fond à passer, l'API n'en prend pas. Les cartes sont posées sur le fond déjà peint (tous les appelants font `fillScreen` avant `DrawZones`), la pastille sur la carte, le rouge sur la carte, l'intérieur du cadre sur le rouge : chaque bord se mélange avec la bonne couleur.
- **S3, cotes** : `fillSmoothCircle` occupe le même carré (2r+1) que `fillCircle` ; `fillSmoothRoundRect` peut différer d'un pixel sur les coins, à voir au smoke.
- **S4, non lissés** : `fillTriangle` et l'arc (aucune version lissée dans 1.3.0), podium, anneau, cadenas, autres écrans.

**Conséquences** : aucun test natif possible (`src/` non compilable en natif, décision #92, dette D3/D4) ; la CI `esp32-build` prouve la compilation et mesure la flash. Dette ajoutée dans `DEBTS.md` (« Formes lissées : cartes et pastilles seulement »). Un seul commit `feat`, sans `red:` ni `green:` faute de test possible.

---

## #140 — chore(rendering): measure smooth fonts on the question choices screen

**Date** : 2026-12-06. **Contexte** : tranche 3 du spike (décision #138, option A). Format lu dans LovyanGFX 1.3.0 (`lgfx_fonts.cpp`, `VLWfont::loadFont`, `drawChar`) : en-tête de six entiers gros-boutiens, 28 octets par glyphe triés par code (code, hauteur, largeur, avance, dY, dX, 0), puis les bitmaps 8 bits ; `loadFont` calcule `yAdvance = maxAscent + maxDescent` d'après l'en-tête et les glyphes ASCII et hors Latin-1, `setFont` libère la police chargée.

**Décision** —
- **S1, deux envs sans CI** : `esp32-draw-time` (GFXfont, trace) et `esp32-smooth-fonts` (VLW, trace), qui étendent `esp32` ; `esp32` et la CI ne changent pas. Contrat avec le smoke : ces deux noms et la ligne série `DRAW_TIME_US zones <µs>`, une par dessin de `ShowZonesUnderHeader`.
- **S2, mêmes mesures que le GFXfont** : avances, montée et descente du VLW sont celles du GFXfont (le générateur reprend `generate-gfx-font.py`), donc ni lecteur de métriques VLW (YAGNI) ni changement de mise en page. Les bitmaps lissés qui dépassent l'enveloppe sont rognés.
- **S3, un point de choix** : `GfxScreen::UseFont` remplace les dix `lcd.setFont(fonts[...])` ; sous le drapeau, `loadFont` si la taille change, repli sur le GFXfont si le chargement échoue ; hors drapeau, `always_inline` pour que le binaire d'`esp32` garde la même taille (sans lui, +40 octets).
- **S4, jeu réduit refusé hors liste** (CDC §9.3) : `Ÿ` est omis (pas de glyphe GFX, filtré en `?`) ; `“ ” – —` et le Latin-1 hors français sont dessinés comme des blancs sous le drapeau. Alternative écartée : repli GFXfont par texte, qui demande de connaître le texte au point de choix.
- **S5, partition** : `default.csv` suffit (98,7 %) ; la table sans OTA n'est pas nécessaire et n'est pas décidée ici (CDC §5).
- **S6, Ÿ et mesure** : le temps de dessin et le coût d'un `loadFont` ne se mesurent pas dans la session (pas de carte) ; Olivier les lit sur la dalle.

**Conséquences** : dette « Polices lissées : spike derrière un drapeau… » ajoutée. Vérifié : 39 suites natives (1 310 tests) compilées à la main, trois builds `esp32` avec une chaîne locale (le registre PlatformIO est bloqué dans la session). Commits `red:`, `green:` pour le générateur Python ; pas de test natif possible pour `src/` (décision #92).

**Condition de réouverture** : la décision `docs(specs): decide the smooth fonts after the spike`, ou un smoke qui voit un défaut de rendu.

## #141 — docs(specs): decide the smooth fonts after the spike

**Date** : 2026-12-06. **Contexte** : tranche 4 du spike (décision #138). Mesures de #140 et du smoke d'Olivier (PR #193, CrowPanel 5″ Basic, firmware `069ea91`, 29/29 assertions, 15/15 observations « oui ») : flash +198 368 o (98,7 % de `default.csv`, marge 16 635 o), temps de dessin de l'écran des propositions 83,6 ms (GFXfont) contre 104,1 ms (VLW), rapport 1,25, aucun retard perçu à l'appui, bords plus doux aux trois tailles, mise en page identique. Les formes lissées (B) sont généralisées depuis #139. Le CDC (US-FW-008 CA-1, CA-11 et CA-12) exige déjà tout Latin-1 plus `Œ œ – — ’ “ ” … €`.

**Décision** (choix d'Olivier du 2026-12-06, carte « Généraliser sur le Basic ») —
- **P1, généraliser A sur le Basic** : les polices VLW lissées deviennent la police de tous les écrans de l'env `esp32` (plus de drapeau `SMOOTH_FONTS` ; les envs `esp32-smooth-fonts` et `esp32-draw-time` sont retirés ou réduits à la trace, à trancher dans la tranche de code).
- **P2, parité de glyphes avec le GFXfont** : les 233 glyphes de US-FW-008 CA-11 (U+0020 à U+00FF plus `Œ œ – — ’ “ ” … €`) aux trois tailles. Le jeu réduit de 133 glyphes (S4 de #140) est abandonné : il dessinait en blanc `“ ” – — ñ ß ¿`, une régression du CDC. `Ÿ` reste absent (le GFXfont ne l'a pas, `GlyphFilter` le remplace par `?`). Surcoût attendu : environ +90 Ko par rapport aux 188 Ko actuels des tableaux, **estimation non mesurée**, à relever dans la tranche de code.
- **P3, partition** : table sans OTA d'environ 2 Mo pour l'application, à la place de `default.csv` (1 310 720 o), pour l'env `esp32` du Basic. Aucun `ArduinoOTA`, `esp_ota` ni `HTTPUpdate` dans `src/` ni `lib/`. Le changement de table s'applique par un flashage complet : Olivier le joue une fois, la procédure est donnée à la tranche de code. Le choix de la table exacte (taille de `nvs`, présence de `spiffs`) est fait dans la tranche de code après lecture des usages de `nvs` et `spiffs` (aucun relevé dans `src/` ni `lib/`). Les CrowPanel Advanced (16 Mo) auront leur propre table, à décider à leur arrivée.
- **P4, mêmes mesures** : on garde les avances du GFXfont dans les VLW (S2 de #140) ; pas de lecteur de métriques VLW.
- **P5, hors périmètre** : triangle, arc, anneau, couronne et symboles restent crénelés (rien de lissé dans LovyanGFX 1.3.0) ; Barlow (S8 de #128) ; LVGL reste écarté tant qu'il n'est pas décidé (les VLW seraient alors remplacés, le générateur et le jeu de glyphes survivent).
- **P6, suite** : une session `feat(rendering): show smooth quiz fonts on every screen` (glyphes complets, partition, défaut dans `esp32`, mesure de flash et de temps de dessin au smoke), puis le retrait du code de mesure si Olivier n'en veut plus.

**Fichiers** : `docs/specs/SPIKE-polices-et-formes-lissees.md` (§10), `docs/specs/US-FW-008-afficher-des-textes-lisibles.md` (CA-11), `DEBTS.md` (quatre entrées), `docs/decisions/DECISIONS.md`.

**À challenger** : (1) texte lissé mais anneau, triangles et podium crénelés : le contraste se verra ; (2) l'estimation de +90 Ko ; (3) le coût de dessin 1,25 × mesuré sur un seul écran ; (4) la partition sans OTA ferme la porte à une mise à jour sans fil sur le Basic ; (5) le lecteur de son (US-FW-021) est supposé tenir dans la marge de la nouvelle table.

**Condition de réouverture** : la flash mesurée par la tranche de code dépasse la table choisie, un smoke voit une frange, un décalage de ligne de base ou un retard à l'appui, ou LVGL est adopté.

---

## #142 — feat(rendering): show smooth quiz fonts on every screen

**Date** : 2026-12-06. **Contexte** : tranche de code annoncée par la décision #141 (P1 à P6). Aucun CA nouveau : CA-11 de US-FW-008 (233 glyphes) est tenu avec des polices à 8 bits d'alpha.

**Décision** —
- **S1, VLW par défaut** : `GfxScreen::UseFont` charge toujours le VLW (plus de `#ifdef SMOOTH_FONTS`) ; le GFXfont reste pour la mesure (`ReadFontMetrics`) et comme repli si `loadFont` échoue. Les envs `esp32-smooth-fonts` et `esp32-draw-time` et la trace `DRAW_TIME_US` sont retirés (P6 : Olivier n'a plus à comparer les deux rendus).
- **S2, 233 glyphes** : `scripts/generate-vlw-font.py` produit Latin-1 (U+0020 à U+00FF) plus `EXTRA_CODES` du générateur GFXfont, un contrôle absent de la police recevant le glyphe de `?` comme dans le GFXfont. Test Python en `red:` puis `green:`. Tableaux : 72 063, 104 869 et 163 538 octets (340 470 au total, +152 Ko sur le jeu réduit : l'estimation de +90 Ko de #141 était trop basse).
- **S3, partition** : relevé des usages dans `src/` et `lib/` (aucun `ArduinoOTA`, `esp_ota`, `HTTPUpdate`, `Update.h`, `Preferences`/NVS, SPIFFS ni LittleFS) ; `partitions-no-ota.csv` : `nvs` 20 Ko et `phy_init` 4 Ko (par prudence, la pile Wi-Fi les lit), `factory` 0x1F0000 (2 031 616 o) à la place des deux `app` de 1,25 Mo, `spiffs` 0x1E0000 conservé pour les sons de US-FW-021 (LittleFS), `coredump` 128 Ko. Flash complète exigée une fois (nouvelle table et plus d'`otadata`).
- **S4, repli GFXfont conservé** : coût du GFXfont encore lié (quelques dizaines de Ko), gardé pour qu'un échec de `loadFont` (mémoire) ne laisse pas un écran sans texte. Alternative écartée : retirer le repli et les en-têtes GFX du binaire, qui oblige à un autre lecteur de métriques.

**Fichiers** : `src/GfxScreen.h`, `platformio.ini`, `partitions-no-ota.csv`, `scripts/generate-vlw-font.py`, `scripts/test_generate_vlw_font.py`, `src/fonts/*Vlw.h`, `src/fonts/README.md`, `DEBTS.md`, US-FW-008 CA-11.

**À challenger** : (1) +152 Ko mesurés sur les tableaux, la flash réelle est celle du job `esp32-build` ; (2) repli GFXfont gardé ; (3) `phy_init` explicite ; (4) pas de mise à jour sans fil sur le Basic ; (5) temps de dessin non mesuré sur tous les écrans ; (6) build `esp32` et tests natifs non exécutés dans la session (registre PlatformIO inaccessible), la CI fait foi.

---

## #143 — feat(rendering): show the game start like the mockup

**Date** : 2026-12-06. **Contexte** : tranche 2 du jalon « ambiance de partie » (décision #137, D4 à D6) : le buzzer rend D5 (`start-05`) à `game_started`. CA : US-FW-019 CA-2 à CA-8 (partie D5), US-FW-015 CA-2 (D5 retenu et atténué sous le bandeau de coupure).

**Décision** —
- **G1, lecture** : `HubMessage` porte `quiz_name` et `question_count` (`WithQuizName`, `WithQuestionCount`, `HasQuizName`, `HasQuestionCount`) ; `MessageDeserializer::Parse` ne les pose que s'ils sont exploitables (texte non vide ; entier d'au moins 1), comme le classement. `player_count` n'est pas lu (D6).
- **G2, modèle** : `GameIntroScreen{quizName, questionCountLabel}` (`ScreenModel.h`), produit par `ScreenPresenter` quand le type est `game_started` et que les deux champs sont exploitables ; sinon `ScreenUnchanged`. Le libellé « N questions » vient de `DisplayState::QuestionCountLabel`. Écarté : un modèle de texte à deux segments de couleur (le jalon §7 le proposait) : le nom peut passer sur deux lignes et le libellé a sa police, un modèle nommé suit les autres écrans.
- **G3, aiguillage** : `BuzzerBehavior::OnGameStarted` (`Disarm()`), appelé par `HubMessageDispatcher::Dispatch` sur le type seul (désarme même un message inexploitable, constat 7). `LcdRenderer` est inchangé : il ne lit pas l'état armé pour ce type.
- **G4, coupure** : `RetainingScreen` retient D5 dans `DimmedScreen.gameIntro` (huitième contenu) ; `GfxScreen::DrawDimmed` le redessine estompé à la place de l'écran vivant (`DrawGameIntroStack(topBarHeight, …, true)`), sans saut.
- **G5, dessin** : `GfxScreen::ShowGameIntro` : fond violet, bandeau du haut, puis `DrawGameIntroStack` : le nom en 48 px blanc (`TextLayout::Wrap` compte les lignes, `DrawTextIn` les dessine, la boîte étant juste assez haute pour garder 48 px), écart de 24 px (`stackGap`), « N questions » en 38 px lavande dans la boîte de 50 px (`lineBoxHeight`), la pile centrée sous le bandeau du haut ; aucune constante nouvelle. Mesures (`GameIntroLayoutTest`) : 435 px (25 caractères), 716 px (40 caractères, une ligne), 40 « W » en deux lignes de 770 et 630 px sans caractère perdu ; « 12 questions » 173 px et « 10 questions » 175 px à 38 px ; pile la plus haute 202 px sur 420 px.
- **G6, pluriel** : « N questions » pour tout N, « 1 questions » compris : le CDC ne dit rien du singulier, le plus simple a été retenu (US-FW-019 constat 10).
- **G7, faux hub** : trois touches, `p` (nom de 40 caractères), `r` (40 « W »), `s` (« Culture générale saison 1 »), chacune 12 questions, message `{"type":"game_started","quiz_name":…,"question_count":12,"player_count":4}` ; `player_count` est envoyé comme le hub pour prouver qu'il est ignoré.

**Fichiers** : `lib/serialization/HubMessage.h`, `MessageDeserializer.cpp`, `lib/rendering/DisplayState.h`, `ScreenModel.h`, `ScreenPresenter.h`, `RetainingScreen.h`, `lib/game/BuzzerBehavior.h`, `lib/dispatch/HubMessageDispatcher.h`, `src/GfxScreen.h`, `scripts/fake-hub.ps1`, tests de `test_deserialization`, `test_game`, `test_dispatch`, `test_rendering`, `test_screen_presenter`, `test_retaining_screen`, `test_tappable_zones`, `test_connection`, `test_text_layout`, `test_screen_model`, US-FW-019, US-FW-015 (CA-2), `JALON-ambiance-de-partie.md`, `DEBTS.md`.

**Points à challenger** — (1) « 1 questions » au singulier (G6) ; (2) D5 reste indéfiniment si le maître n'envoie rien (constat 9 de US-FW-019, hérité de #137) ; (3) un buzzer connecté après `/start` ne voit jamais D5 (constat 5) ; (4) le dessin de `GfxScreen` n'est pas compilé pour l'`esp32` dans la session (seulement un contrôle de syntaxe contre une doublure de LovyanGFX hors dépôt) et n'est pas constaté sur la dalle ; la CI `esp32-build` et le smoke font foi ; (5) le script `fake-hub.ps1` n'a pas été exécuté (pas de PowerShell dans la session) ; (6) le nom du quiz n'est pas plafonné à deux lignes (40 caractères au plus : le plafond n'est pas atteint) ; (7) numéro de décision pris à la suite de #142 de `main` : à renuméroter si une autre PR l'a pris.

---

---

## #144 — docs(specs): frame the images and sounds milestone on the buzzer

**Date** : 2026-12-06. **Contexte** : le jalon « ambiance de partie » est presque terminé (rank-01 en cours dans une autre session) ; Olivier veut que les jalons suivants portent sur les images et les sons. Contraintes du Basic : table sans OTA de 2 Mo (#141), flash à 71,2 % (#195), `spiffs` de 1 920 Kio ; LVGL reporté à l'Advanced. Le hub n'émet aucun son et ne sert aucun fichier (US-FW-020 constat 2, US-FW-021 constat 1). Cadrage `grill-cadrage`, six questions, les six recommandations retenues. Olivier demande ensuite de partir **directement sur l'Advanced** (16 Mo, IPS, qu'il compte acheter). Fiches Elecrow : le Basic a un ampli intégré (I²S 17, 18, 42) ; l'Advance 5.0 a un ampli intégré sur PH2.0 2 broches (I²S LRCLK 6, BCLK 5, DIN 4) et sa fente microSD **partage** les broches 4 à 6 avec le haut-parleur.

**Décision** (détail : `docs/specs/JALON-images-et-sons.md`) —
- **D1, ordre** : lot A sons système, lot B photo de question, lot C jingles et son de question. Écartés : la photo d'abord (trois dépôts, décodeur non mesuré), tout dans un seul jalon.
- **D2, lecteur** : lecteur WAV maison pour le lot A (+20 à 40 Ko estimés, pas de GPL, analyse testable en natif) ; ESP32-audioI2S rouvert au lot C. **Reconfirmé** après le passage à l'Advanced (la flash n'est plus l'argument). Écarté : ESP32-audioI2S tout de suite (+150 à 350 Ko, GPL-3.0), un spike de mesure des deux.
- **D3, fichiers** : dix WAV 16 kHz mono générés par un script versionné, non commités, gravés en LittleFS par le smoke (`uploadfs`). Écartés : des WAV commités (469 Kio dans git), des tableaux dans l'application (469 Ko sur 585 libres), des sons CC0 ou enregistrés (dépendance à Olivier).
- **D4, périmètre** : hub et buzzer seulement ; pas de bouton Angular d'ambiance dans le lot A.
- **D5, volume** : constante de configuration ; broches I²S en constantes (l'Advanced diffère).
- **D6, cible** : CrowPanel Advance 5.0 ; tranche 0 = environnement de build de la carte (écran IPS, table de 16 Mo, broches par carte) ; le Basic ne reçoit pas les médias. Écarté : spécifier pour les deux cartes, attendre l'achat pour cadrer.
- **D7, formats** : le hub n'accepte que jpeg et wav (PR #332 du hub) ; lot B = décodeur JPEG seul, lot C = flux WAV avec le lecteur maison ; mp3, ogg, PNG et ESP32-audioI2S abandonnés tant qu'aucun besoin ne revient. Confirmé par Olivier le 2026-12-06.
- **Conséquences sur les US** : US-FW-021 CA-7 et CA-12 passent au lot C, CA-11 est confirmé avec la partition de 1 920 Kio, la bibliothèque candidate de #64 n'est plus retenue pour le lot A ; US-FW-020 est tout entière le lot B.

**Fichiers** : `docs/specs/JALON-images-et-sons.md`, `docs/specs/README.md`, `docs/specs/US-FW-021-sons.md`, `DEBTS.md`.

**À challenger** : (1) tous les chiffres de flash et de PSRAM sont des estimations ; (2) taille de la PSRAM et pilote d'écran de l'Advanced non lus sur la fiche ; (3) Olivier n'a ni l'Advanced ni haut-parleur (2026-12-06) : F0 et F3 attendent l'achat, F1 et F2 non ; (3 bis) la décision #141 (sans OTA, 2 Mo) ne vaut que pour le Basic ; (4) le lot C, donc les jingles, attend l'Advanced ; (5) le contrat hub (`play_system_sound`) est repris de US-FW-021 lue à `ed6bd31`, non relu ; (6) le numéro #144 peut entrer en conflit avec celui de la tranche rank-01 en cours.

**Condition de réouverture** : l'Advanced arrive (F0 : broches, pilote, version de la carte, PSRAM mesurée), le haut-parleur n'est pas audible sans claquement, ou le lot B ou C est cadré.


## #145 — chore(scripts): generate the system sounds

**Date** : 2026-12-06. **Contexte** : tranche F1 du jalon « images et sons » (décision #144, D3) : produire les dix WAV du catalogue de US-018 sans commiter de binaire. Aucun comportement du buzzer ne change ; aucun smoke test (pas de carte ni de haut-parleur).

**Décision** —
- `scripts/generate-system-sounds.py` écrit `data/<sound_id>.wav` (casse exacte, WAV PCM 16 bits mono 16 kHz), bibliothèque standard seulement, sortie déterministe. Dossier de sortie en argument, `data/` par défaut. `data/` est ignoré par git ; la gravure LittleFS (`uploadfs`) reste au script de smoke de F3.
- Sons synthétisés (notes sinus, carré, dent de scie, fondu de 10 ms contre les claquements), de 0,12 s à 1,5 s, pic à 80 % de la pleine échelle : le volume final reste la constante du firmware (D5). Total mesuré : environ 265 Kio sur 469 Kio de budget. Leur tonalité est un premier jet, à juger à l'oreille avec le haut-parleur ; on les remplace en modifiant `SOUNDS`.
- Test : `python3 scripts/test_generate_system_sounds.py` (huit cas : catalogue, format, durée, pic, absence de claquement, sons distincts, déterminisme, budget).

**À challenger** : (1) le test Python n'est pas lancé par la CI (comme `test_generate_vlw_font.py`) ; (2) `math.sin` peut différer d'un bit selon la plateforme : le déterminisme vaut sur une même machine ; (3) le numéro #145 peut entrer en conflit avec une autre session en cours ; (4) aucun son n'a été écouté.

**Fichiers** : `scripts/generate-system-sounds.py`, `scripts/test_generate_system_sounds.py`, `.gitignore`, `docs/specs/US-FW-021-sons.md` (constat 3).

**Condition de réouverture** : les sons sont écoutés (F3), ou le lot C change le format.


## #146 — docs(specs): frame the buzzer enclosure

**Date** : 2026-12-06. **Contexte** : Olivier veut modéliser le boîtier du buzzer avec ses éléments intérieurs, pour le CrowPanel Advance 5.0 (décision #144, D6) qu'il n'a pas encore. Aucune pièce en main : cahier des charges avant toute modélisation. Six questions courtes, recommandations acceptées (« go »).

**Décision** (détail : `hardware/enclosure/CDC-boitier.md`) —
- **B1-B2** : impression 3D **commandée à une entreprise** (choix d'Olivier, 2026-12-07), FDM multicolore PETG recommandé (repli : PA12 teinté + logo peint ; PolyJet écarté, fragile), livrables 3MF multicorps + STEP + STL ; modèle écrit en **CadQuery**, paramétré, cotes inconnues en paramètres « à mesurer ». Écartés : OpenSCAD, CAO à la souris.
- **B3** : pupitre, écran incliné ≈ 20°, bouton sur le dessus devant l'écran, base lestée.
- **B4** : bouton d'arcade 60 mm par défaut.
- **B5** : batterie en option (logement réservé).
- **B6** : USB-C à l'arrière, RST/BOOT par trous d'épingle, sélecteur S1/S0 réglé au montage, microSD sans accès.
- **B7** : dossier `hardware/enclosure/` de ce dépôt. Écarté : un dépôt dédié.
- **B8** (demande d'Olivier, 2026-12-07) : logo Buzz'O'Live gravé au centre de la **face arrière**, visible des autres joueurs (précision d'Olivier), en couleur : incrustation multicolore par le service (défaut), sinon gravure en creux de 0,8 mm remplie à la peinture. Le logo n'existe qu'en CSS : le modèle le construit en CadQuery depuis la police Barlow Semi Condensed 800, écho simplifié.
- **B9** (demande d'Olivier, 2026-12-07) : trous d'aération en cheminée, bas sous le fond et au bas de l'arrière, hauts en haut de l'arrière, le centre laissé au logo, l'USB-C en coin bas ; aucun trou au-dessus de la carte ni sur le plan du bouton.
- **Constat** : l'Advance n'expose aucun GPIO libre comme l'IO38 du Basic. Recommandation : bouton sur **IO19** (UART1-OUT), à vérifier sur le schéma ; IO20 exclu (sortie du micro). La broche du bouton devient une constante par carte en F0.

**À challenger** : (1) aucune cote de fixation ni position de connecteur n'est publiée : le modèle attend les mesures ; (2) l'encombrement 136,4 × 84,7 × 15,4 mm ne dit pas s'il inclut la coque ; (3) IO19 non vérifié sur le schéma ; (4) prix et volume d'impression du service inconnus avant le devis ; (5) le numéro #146 peut entrer en conflit avec une autre session en cours.

**Fichiers** : `hardware/enclosure/CDC-boitier.md`, `docs/specs/README.md`.

**Condition de réouverture** : la carte, le haut-parleur ou le bouton arrivent et contredisent une cote ou le câblage, ou Olivier choisit un autre bouton.

## #147 — feat(rendering): show the intermediate ranking like the mockup

**Date** : 2026-12-06. **Contexte** : tranche 3 du jalon « ambiance de partie » (décision #137, D1 à D3, D5) : le buzzer rend `rank-01` à `intermediate_ranking`. CA : US-FW-017 CA-1 à CA-10, US-FW-015 CA-2 (classement retenu et atténué sous le bandeau de coupure). Porte 1 accordée par Olivier : trois lignes style maquette (pas le podium de US-FW-018) plus la ligne du buzzer hors podium, identification par `buzzer_username`, en-tête étendant #123, cotes de `mockup.css` à mesurer.

**Décision** —
- **R1, lecture** : `RankingLine` gagne `buzzerUsername` (`std::optional<std::string>`) : le texte reçu, sans valeur pour `null`, absent ou un autre type (la ligne reste exploitable, `game_completed` ne change pas) ; `participant_order` n'est ni lu ni porté. L'égalité des lignes le compare.
- **R2, modèle** : `RankingScreen{title, rows, buzzerRow}` (`ScreenModel.h`) : l'en-tête (`DisplayState::RankingTitle`, « Classement provisoire »), les trois premières lignes reçues au plus, dans l'ordre et avec les rangs du hub (`FirstRows`, partagé avec le podium), et la ligne du buzzer s'il est reconnu sous elles. `PodiumRow` sert aussi de ligne du classement (dette « place et ligne dupliquées »). Un `intermediate_ranking` sans classement exploitable : `ScreenUnchanged`.
- **R3, identification** : `ScreenPresenter::ScreenFor` reçoit l'`username` de la dernière `auth_success` (`LcdRenderer` lui passe le nom du bandeau du haut, qu'un `auth_success` écrit) et le compare, **exactement**, au `buzzerUsername` des lignes **sous les trois premières** ; la première qui correspond ajoute la ligne. Sur le podium : aucune ligne de plus. Sans siège, absent ou sans `username` retenu : trois lignes seules. Une ligne sans siège (`nullopt`) ne reconnaît jamais un `username` vide.
- **R4, armé, aiguillage** : un buzzer armé (`IsArmed()`) ignore le message en entier (`ScreenUnchanged`, aucun changement de mode) ; l'état est lu avant, comme `question_choices`. `HubMessageDispatcher` n'aiguille pas ce type. Un buzzer Inerte (y compris après réponse, buzz ou invalidé) voit son écran remplacé ; il reste jusqu'au prochain message qui produit un écran, sans minuterie (D5).
- **R5, mise en page** : `RankingLayout` (`lib/rendering/`), sur le modèle de `PodiumLayout` : lignes de 776 × 50 px à x 12, la première à y 128, écart de 6 px ; remplissage 16 px, cercle 34 px, écart 16 px, colonne du score 112 px, **colonne du nom 566 px** ; nom tronqué par « … » (`EllipsizedText::Fit`, avances réelles) ; score « N pts » aligné à droite ; cercle or, argent ou orange **par place** d'arrivée (pas par rang), rang en encre ; ligne du buzzer au cercle neutre (`Palette::NeutralCircle`, blanc à 22 %) et rang en blanc ; fond de ligne `Palette::RankingRow` (blanc à 14 %), mélanges précalculés sur `#5228d4`. Trois lignes au plus plus celle du buzzer.
- **R6, cotes mesurées** (`test_ranking_layout`, avances d'Oswald 30 px) : les cotes de départ du CDC **tiennent, aucune n'est corrigée** : nom 566 px, hauteur de police 44 px dans les 50 px, quatre lignes 218 px (y 128 à 346), rang « 10 » 27 px dans le cercle de 34 px, scores jusqu'à « 1200 pts » (97 px) dans les 112 px ; « 10000 pts » (115 px) déborde de 3 px dans l'écart de 16 px, à 13 px du nom le plus large ; noms de 27 et 50 caractères entiers (310 et 551 px), de 55 caractères et de 40 « W » tronqués (565 et 545 px).
- **R7, dessin** : `GfxScreen::ShowRanking` (en-tête de 60 px sur `#4a27d6` centré en 30 px **sans trait**, comme le podium : #123 étendue) et `DrawRankingRows` : `fillSmoothRoundRect` pour la ligne (coins de 16 px) et pour le cercle (carré de 34 px aux coins de 17 px : `fillSmoothCircle` couvrirait 35 px), tout en 30 px (`UseFont(2)`). Aucune géométrie neuve hors celle du CDC.
- **R8, coupure** : `RetainingScreen` retient `RankingScreen` dans `DimmedScreen.ranking` (neuvième contenu) ; `GfxScreen::DrawDimmed` redessine les lignes (celle du buzzer comprise) estompées à leur place de l'écran vivant, sous le bandeau rouge (y 120), sans saut.
- **R9, faux hub** : sept touches, `t` (1 joueur, buzzer 1er), `u` (2, 2e), `v` (3, ex æquo 1, 1, 3, 3e), `w` (4, 4e), `x` (8 dont un sans siège, 6e), `y` (4, noms de 50 caractères, 4e), `z` (4 à « 0 pts », sans `buzzer_username` : sans siège) ; le buzzer est reconnu par l'`username` de l'`auth_success` du faux hub (`buzzer-test`) ; `participant_order` envoyé comme le hub.

**Fichiers** : `lib/serialization/HubMessage.h`, `MessageDeserializer.cpp`, `lib/rendering/DisplayState.h`, `Palette.h`, `RankingLayout.h`, `ScreenModel.h`, `ScreenPresenter.h`, `LcdRenderer.h`, `RetainingScreen.h`, `src/GfxScreen.h`, `scripts/fake-hub.ps1`, tests de `test_deserialization`, `test_screen_presenter`, `test_lcd_renderer`, `test_dispatch`, `test_connection`, `test_retaining_screen`, `test_screen_model`, `test_tappable_zones`, `test_palette`, `test_ranking_layout` (nouvelle suite), US-FW-017, US-FW-015 (CA-2), `JALON-ambiance-de-partie.md`, `DEBTS.md`.

**Points à challenger** — (1) **en-tête** « Classement provisoire » centré en 30 px sans trait : étend #123 par défaut (US-FW-017 constat 9) ; (2) le rang du hub est un **nombre** dans le cercle, la ligne du buzzer est séparée des trois premières par le même écart de 6 px, sans « … » (constat 10) ; (3) un buzzer **Inerte après sa réponse, son buzz ou invalidé** voit son écran remplacé par le classement et le message suivant ne le restitue pas (constat 3) ; (4) le **rang en blanc** sur le cercle neutre : la maquette (`.row .pos`) n'a l'encre que pour `.g1` à `.g3`, le CDC ne le dit pas ; (5) « 10000 pts » déborde de 3 px la colonne du score (R6), un score à six chiffres recouvrirait le nom le plus large ; (6) une ligne dont `buzzer_username` serait le texte vide reconnaîtrait un buzzer sans `username` retenu (le hub n'en envoie pas, rien ne le garde) ; (7) `PodiumRow` réutilisé pour une ligne de classement et couleurs de place écrites deux fois (dette) ; (8) le dessin de `GfxScreen` n'est pas compilé pour l'`esp32` dans la session (registre PlatformIO refusé par le proxy : contrôle de syntaxe et trace des appels contre une doublure de LovyanGFX hors dépôt) et n'est pas constaté sur la dalle ; la CI `esp32-build` et le smoke font foi ; (9) les tests natifs ont été lancés par un banc g++ (googletest 1.17, ArduinoJson 7.4.3) et non par `pio test -e native`, la CI fait foi ; (10) `fake-hub.ps1` : analysé et ses messages générés avec PowerShell 7.4.6 (hors dépôt), jamais lancé contre un buzzer ; (11) le hub n'émet pas le message : seul le faux hub l'envoie ; (12) cinq `red:` portent un squelette de production qui compile (dette) ; (13) numéro de décision pris à la suite de #143 de `main` : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le smoke de `t` à `z` montre un écart (cercle, troncature, alignement du score, estompage), un score à six chiffres existe, Olivier préfère l'en-tête à gauche en 38 px (#123 rouverte), ou le hub émet un classement qu'un buzzer armé devrait afficher.

---

## #148 — chore(sound): queue the system sound messages

**Date** : 2026-12-07. **Contexte** : tranche F2 du jalon « images et sons » (décision #144, D4) : le buzzer lit `play_system_sound`, l'aiguille vers une file de sons et la tient en ordre, en **code dormant** (rien dans `src/main.cpp`, aucun vrai lecteur, aucune broche I²S, aucun LittleFS). CA : US-FW-021 CA-1 (`play_system_sound` seulement), CA-2, CA-3, CA-4, CA-5, CA-6, CA-8, CA-9. Hors périmètre : `play_sound_url`, `question_media`, le lecteur réel (F3, lot C, US-FW-020). Aucun comportement observable ne change.

**Décision** —
- **S1, lecture** : `HubMessage` porte `sound_id` (`WithSoundId`, `HasSoundId`, `SoundId`). `MessageDeserializer::Parse` le lit pour le seul type `play_system_sound` et **renvoie `nullopt`** (message ignoré en entier, ni rendu ni aiguillage) si `sound_id` est absent, non textuel, vide, hors catalogue ou d'une autre casse ; le texte reçu est comparé tel quel, sans retrait d'espace.
- **S2, catalogue** : `lib/sound/SystemSounds.h` (`IsInCatalogue`, `IsAmbience`) : les dix identifiants, casse exacte, en un seul endroit, lus par le désérialiseur et par la file.
- **S3, port** : `SoundPlayer` (`lib/sound/`) : `Play(soundId)` rend faux si la lecture ne démarre pas, `Stop()`, `IsPlaying()` ; aucun appel ne bloque. Dicté par l'unique consommateur, `SoundQueue`. Lecteur factice `FakeSoundPlayer` dans `test/mocks/SoundMocks.h`. Écarté : un rappel de fin de son (le lecteur réel de F3 le lit par `IsPlaying`, sans fil de contrôle ici), un `Play` à fichier ou à flux (F3 et lot C).
- **S4, file** : `SoundQueue` : au plus quatre sons en attente, le plus ancien en attente jeté au cinquième, jamais celui en cours ; ordre d'arrivée, deux messages identiques sont deux sons (CA-3). `Enqueue` lance le son aussitôt si le lecteur est libre ; `Advance()`, destiné à `loop()`, lance le suivant quand le son en cours est fini. Un son dont `Play` échoue est abandonné et la file passe au suivant dans le même tour, sans rien émettre ni relancer (CA-8). `OnEliminated` : son coupé, file vidée, plus rien joué ensuite (CA-5). `OnLinkLost` : file vidée, le son en cours se termine (CA-6) ; la reconnexion n'a rien à faire, les sons reçus ensuite se jouent.
- **S5, ambiance** : `WAITING` ou `SUSPENSE` en cours est coupé aussitôt par **tout son qui arrive**, sans reprise (CA-4). Une ambiance qui arrive pendant un autre son rejoint la file à son rang. Choix hors CDC : la coupure ne se fait qu'à l'**arrivée** d'un son ; une ambiance qui démarre depuis la file avec d'autres sons déjà en attente derrière elle va jusqu'au bout (voir US-FW-021 constat 9 et DEBTS). Un `WAITING` arrivant pendant un `WAITING` en cours coupe le premier.
- **S6, aiguillage** : `HubMessageDispatcher::Dispatch(const HubMessage&)` enfile le `sound_id` de `play_system_sound` dans tout mode, sans toucher au mode, à l'écran ni à l'envoi (CA-1) ; `Dispatch(type)` est inchangé. `OnEliminated` et `OnLinkLost` du dispatcher préviennent la file. `ConnectionEventHandler` passe le message entier. Appui armé : le lecteur n'est jamais appelé (CA-9, aucun son local, test de bout en bout).
- **S7, câblage dormant** : `HubMessageDispatcher` garde son constructeur à un argument (pointeur de file nul, sans effet) pour que `main.cpp` compile sans changement ; un second constructeur reçoit la file. Dette nommée. Écarté : câbler un lecteur nul dans `main.cpp` (« rien n'est câblé »).
- **S8, scope** : `sound` (« Son ») ajouté au glossaire des scopes de commit.

**Fichiers** : `lib/sound/SoundPlayer.h`, `SoundQueue.h`, `SystemSounds.h` (nouveaux), `lib/serialization/HubMessage.h`, `MessageDeserializer.cpp`, `lib/dispatch/HubMessageDispatcher.h`, `lib/connection/ConnectionEventHandler.h`, `test/mocks/SoundMocks.h`, `test/test_sound/test_sound.cpp` (nouvelle suite), tests de `test_deserialization`, `test_dispatch`, `test_connection`, `DEBTS.md`, US-FW-021, `JALON-images-et-sons.md`.

**Points à challenger** — (1) S5 : l'ambiance démarrée depuis la file n'est pas coupée par les sons déjà en attente ; (2) `sound_id` inexploitable ignoré **dans le désérialiseur** (le rendu ne voit pas le message : sans effet visible, aucun écran pour ce type) ; (3) `Advance` n'est appelé par personne : le câblage est celui de F3 ; (4) un échec **en cours** de lecture n'est pas distinct d'une fin de son (le port ne lit que le démarrage) ; (5) les tests natifs ont été lancés par un banc g++ (googletest 1.14, ArduinoJson 7.4.3), pas par `pio test -e native` (registre PlatformIO refusé par le proxy), le build `esp32` n'a pas été exécuté ; la CI fait foi ; (6) numéro #148 pris à la suite de #147 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : F3 câble un vrai lecteur (le port peut changer : arrêt, erreur en cours de lecture), le smoke de F3 montre un écart de coupure ou d'ordre, ou Olivier tranche S5 autrement.

---

## #149 — docs(specs): settle the ergonomic choices of the buzzer enclosure

**Date** : 2026-12-07. **Contexte** : Olivier a revu le boîtier de #146 sur une maquette 3D indicative (three.js, hors dépôt) et tranché pièce par pièce. Aucune pièce n'est encore mesurée ; l'interrupteur Ø 22 mm est la seule référence choisie (fiche Amazon fournie par Olivier).

**Décision** (détail : `hardware/enclosure/CDC-boitier.md`) —
- **B3 révisé** : forme **borne**, coupole de frappe au sommet, écran couché à **45° de l'horizontale** juste en dessous, bourrelet arrondi en haut de l'écran. Écartés : pupitre avec le bouton devant l'écran (la main part vers la dalle, 225 mm de profondeur), écran à ≈ 20° de la verticale (« trop fort »), visière vive (blessante), œillères anti-triche (dangereuses, laides).
- **B4 révisé** : **interrupteur champignon Ø 22 mm métal IP65** (1NO, 500 000 cycles) sous une **coupole imprimée Ø 60 mm** : jupe guide, ressort, butée amortie par joint torique, baïonnette à quart de tour (coupole démontable), dôme gravé « Buzz’ ». Écartés : arcade 60 mm (moins robuste), bouton industriel 60 mm (bloc de contact profond, cotes introuvables), interrupteur seul (cible de 30,5 mm trop petite).
- **B5 complété** : batterie candidate Li-Po protégée 5000 mAh ≈ 10 × 55 × 75 mm, polarité à vérifier.
- **B8 précisé** : logo **en relief**, gravé en creux, fond en couleur ; pas seulement peint.
- **B10** : interrupteur marche/arrêt à bascule sous le fond, coupe la batterie.
- **B11** : un seul haut-parleur mono sur la paroi gauche, face vers l'extérieur, jamais vers la table ; asymétrie assumée. Écartés : stéréo, second haut-parleur, grille miroir.
- **Hors périmètre** : tout anti-triche (« c'est un jeu »), coupole couleur par joueur, creux de préhension, bandeau TPU.

**À challenger** : (1) ergonomie de la borne non prouvée (poignet devant le haut de l'écran, basculement, accès aux zones A-D) : prototype PLA avant la commande d'essai (Q14) ; (2) course de l'interrupteur et force du ressort inconnues ; (3) tenue de la baïonnette aux coups (Q16) ; (4) l'Advance a peut-être déjà un interrupteur (Q15) ; (5) cotes de la maquette indicatives, encombrement ≈ 160 × 155 × 87 mm hors coupole à confirmer au modèle CadQuery.

**Fichiers** : `hardware/enclosure/CDC-boitier.md`, `docs/specs/README.md`.

**Condition de réouverture** : le prototype contredit l'ergonomie de la borne, ou une mesure (carte, haut-parleur, interrupteur) rend la forme impossible.

---

## #150 — docs(specs): settle the enclosure layout and reinforcements

**Date** : 2026-12-08. **Contexte** : Olivier a revu la maquette 3D de la borne (three.js, hors dépôt) le 2026-12-08 et tranché la disposition des accès, le logo et les renforts. Aucune pièce n'est encore mesurée : toutes les positions restent indicatives et marquées « à mesurer ».

**Décision** (détail : `hardware/enclosure/CDC-boitier.md`) —
- **B3** : la **borne est la seule version** ; le pupitre est abandonné (plus de maquette ni de variante).
- **B6 révisé** : **USB-C sur la paroi latérale gauche** (vue du joueur), en bas vers l'arrière. Écarté : face arrière en coin bas (#146).
- **B10 révisé** : **interrupteur marche/arrêt sur la paroi latérale droite**, en bas vers l'arrière. Écarté : sous le fond (#149), qui oblige à retourner le buzzer.
- **B8 et §4.1** : logo arrière **centré sur sa plaque** (centrage vertical sur l'encre), **le logo du projet tel quel** en Barlow Semi Condensed 800 avec « Buzz’ » **vibrant** comme `mockup.css` ; la simplification prévue en #146 est abandonnée. Repli si le trait de l'écho ne tient pas : l'épaissir, pas le supprimer (Q17).
- **B9 et §5.1** : grille d'aération basse de la face arrière **sur toute la largeur**, comme la haute ; la face arrière ne porte plus de connecteur.
- **B12 (nouveau), §5.3** : parois **3 mm**, **4 périmètres**, **remplissage ≥ 40 %**, angles arrondis ; ergots de baïonnette **Ø 5 mm** ; écran **en retrait de 2 mm** derrière un cadre de la lunette, **verre trempé 0,3 mm**, **joint mousse**, carte **tenue par le circuit et non par la vitre**. Écartés : parois de 2,4 mm, ergots Ø 3 mm, dalle à fleur sans protection.

**À challenger** : (1) le retrait de 2 mm ajoute une marche au bord de l'écran : accès aux zones A-D à juger sur le prototype (Q14) ; (2) l'écho de « Buzz’ » peut descendre sous deux largeurs de buse (Q17) ; (3) positions de l'USB-C et de l'interrupteur reprises de la maquette (≈ 25 mm et 20 mm de l'arrière, 14 mm et 30 mm du sol), non mesurées ; (4) la maquette indique un verre de 0,3 à 0,4 mm, le CDC retient 0,3 mm comme demandé : épaisseur réelle à la réception (§7) ; (5) numéro #150 pris à la suite de #149 : à renuméroter si une autre PR l'a pris.

**Fichiers** : `hardware/enclosure/CDC-boitier.md`, `docs/specs/README.md`, `docs/decisions/DECISIONS.md`.

**Condition de réouverture** : le prototype contredit l'accès aux zones A-D ou la tenue de la coque, ou une mesure (carte, rallonge, interrupteur) impose une autre position.

---

## #151 — chore(sound): queue the sound of a question

**Date** : 2026-12-09. **Contexte** : le contrat du hub pour `question_media` est fusionné (hub PR #337, US-016 CA-41 et CA-42) : `{ "type": "question_media", "question_index": <int>, "media": "image"|"sound", "url": "<URL absolue>" }`. Sur le modèle de F2 (décision #148), le buzzer lit ce message et met le son d'une question dans la file existante, en **code dormant** (rien dans `src/main.cpp`, aucun lecteur réel, aucun flux HTTP). CA : US-FW-020 CA-1 (lecture seule) ; US-FW-021 CA-7, et CA-3, CA-4, CA-5, CA-6, CA-8 pour ce nouvel élément de la file. Hors périmètre : les écrans de US-FW-020 (CA-2, CA-3, CA-5 à CA-10 : l'écran reste inchangé pour `question_media`), `play_sound_url`, tout adaptateur de `src/`, le câblage, le lecteur réel (CA-12). Aucun comportement observable ne change.

**Décision** —
- **S1, lecture** : `HubMessage` porte `media` et `url` (`WithMedia`, `Media`, `WithUrl`, `Url`, sans `Has…` : un `question_media` qui passe le désérialiseur les a toujours). `MessageDeserializer::Parse` les lit pour le seul type `question_media` et **renvoie `nullopt`** (message ignoré en entier) si `question_index` n'est pas un entier d'au moins 0, si `media` n'est pas le texte `image` ou `sound` (casse exacte), ou si `url` n'est pas un texte non vide. L'`url` est gardée telle quelle ; les autres champs sont ignorés. `question_index` est lu par le chemin commun existant.
- **S2, élément de la file** (choix d'implémentation, non observable) : `SoundQueue` garde un `QueuedSound` privé, `{source, value}` avec `source` = `System` (un `sound_id`) ou `Url` (le son d'une question). `Enqueue(soundId)` et `EnqueueUrl(url)` partagent la même poussée (quatre en attente au plus, ambiance coupée, garde Éliminé), donc la même file (CA-3). `Start` aiguille par un `switch` exhaustif (`-Werror=switch` vérifié en retirant un cas). Écartés : un préfixe dans le texte (`url:` ; fragile), un `std::variant` (plus lourd pour deux cas de même forme), deux files (l'ordre d'arrivée se perdrait).
- **S3, port** : `SoundPlayer::PlayUrl(url)`, même contrat que `Play` (faux si la lecture ne démarre pas, ne bloque pas). Écarté : un seul `Play(QueuedSound)` (le port connaîtrait le type privé de la file). `FakeSoundPlayer` garde les `url` jouées à part (`urlAttempts`) en plus de tous les essais (`attempts`). **Aucun adaptateur** : `PlayUrl` reste hypothétique jusqu'au lot C (CA-12).
- **S4, ambiance** : seule l'ambiance **système** (`WAITING`, `SUSPENSE`) est coupée ; une `url` dont le texte serait `WAITING` n'est jamais prise pour elle. Le son d'une question coupe l'ambiance en cours comme tout son (CA-4).
- **S5, perte de liaison** : `OnLinkLost` vide la file et, si le son en cours est une `url`, appelle `Stop` (« un flux HTTP en cours est coupé », CA-6) ; un son système en cours se termine (inchangé). `Stop` est appelé même si le son d'une question est déjà fini (sans effet par contrat).
- **S6, aiguillage** : `HubMessageDispatcher::Dispatch(const HubMessage&)` enfile l'`url` d'un `question_media` de `media` `sound` si le buzzer **n'est pas armé** (lu par `IsArmed`, US-FW-020 CA-4 : MCQ non répondu, SPEED non buzzé) ; type `image` : rien ; armé : rien, mode inchangé. Éliminé : le handler ignore déjà tout message et la file est muette (CA-5). Sans file (constructeur à un argument), aucun effet.

**Fichiers** : `lib/serialization/HubMessage.h`, `MessageDeserializer.cpp`, `lib/sound/SoundPlayer.h`, `SoundQueue.h`, `lib/dispatch/HubMessageDispatcher.h`, `test/mocks/SoundMocks.h`, tests de `test_deserialization`, `test_sound`, `test_dispatch`, `test_connection`, `DEBTS.md`, US-FW-020, US-FW-021, `JALON-images-et-sons.md`.

**Points à challenger** — (1) S5 : l'arrêt de la `url` à la perte de liaison est fait par la file (le port n'a qu'un `Stop`), le vrai flux du lot C peut exiger autre chose ; (2) S1 : `media` gardé en texte plutôt qu'en `enum` (un seul lecteur, le dispatcher) ; (3) `question_media` inexploitable ignoré **dans le désérialiseur** : les écrans de US-FW-020 n'auront pas à le refiltrer ; (4) constat non corrigé : US-FW-021 CA-12 cite encore mp3 et ogg alors que D7 ne garde que jpeg et wav (constat 10, dette) ; (5) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (6) numéro #151 pris à la suite de #150 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le lot C câble un vrai lecteur de flux (le port peut changer : arrêt du flux, erreur en cours de lecture), les écrans de US-FW-020 arrivent (CA-2, CA-3), ou Olivier tranche S4 ou S5 autrement.

---

## #152 — docs(specs): align the sounds story on wav only

**Date** : 2026-12-10. **Contexte** : la décision D7 de `JALON-images-et-sons.md` (#144) ne garde que jpeg et wav et abandonne ESP32-audioI2S, mais US-FW-021 (CA-12, « Dépend du hub », constats 4, 7 et 8), US-FW-020 (hors périmètre, constat 8), le jalon (lot C, budget, points ouverts) et `DEBTS.md` parlaient encore de mp3, ogg et de cette bibliothèque (US-FW-021 constat 10, dette relevée par #151). Le hub a fusionné les jingles (PR #340) : relu à `345778c`, il émet `play_system_sound` et `play_sound_url` `{type, sound_id, url}`, et sert les WAV par `GET /uploads/sounds/<uuid>.wav` et `/uploads/questions/<uuid>-audio.wav` avec le jeton `Bearer` (US-017 CA-29, CA-38 ; US-016 CA-32), `Content-Length`, ni `Range` ni cache. Interview d'Olivier du même jour, six questions. Documentation seule : aucun code de production ni test ne change.

**Décision** —
- **S1, mode de lecture** : le jingle et le son d'une question se lisent **en flux** au fil du téléchargement (CA-12 et #64 gardés), **sans plafond propre au buzzer** : celui du hub, 10 Mio (10 485 760 o, `src/common/multipart-upload.ts`), suffit. Écarté : un plafond plus bas propre au buzzer.
- **S2, perte de liaison (CA-6)** : un son d'`url` en cours est coupé et la file vidée, comme le fait déjà `SoundQueue::OnLinkLost` ; confirmé, rien à coder. **Lève le point à challenger (1) de #151** (« l'arrêt de la `url` à la perte de liaison est fait par la file ») : la règle est voulue ; seul le moyen d'arrêter le vrai flux reste au lot C.
- **S3, ambiance sautée (CA-4)** : une ambiance (`WAITING`, `SUSPENSE`) arrivée à son tour en tête de file alors qu'un autre son attend derrière elle est **sautée**, jamais jouée. Solde US-FW-021 constat 9. Le code ne le fait pas (`SoundQueue::Advance` ; `SoundQueueTest.AnAmbienceArrivingDuringAnotherSoundKeepsItsPlaceInTheQueue` fige l'inverse) : CA-4 est « non tenu » pour ce cas, à corriger par `fix(sound): skip an ambience that other sounds wait behind` (titre indicatif) ; la dette « File de sons : ambiance déjà en cours… » devient « File de sons : une ambiance avec un son derrière elle est jouée au lieu d'être sautée ».
- **S4, formats WAV** (jingle et son de question, CA-12) : **PCM 16 bits, mono ou stéréo** (la stéréo est mixée en mono), à la fréquence de l'en-tête **de 8 à 48 kHz**. Tout autre WAV (8 ou 24 bits, ADPCM ou autre format compressé, fréquence hors bornes) : silence selon CA-8. Les sons système restent en 16 bits mono 16 kHz (CA-11). Le hub ne valide que le type `audio/wav` et la signature `RIFF`/`WAVE` (`src/common/media-formats.ts`) : à reporter au hub (US-FW-021 constat 14).
- **S5, jeton** : le `GET` porte `Authorization: Bearer <jeton courant du buzzer>` ; un `401` donne le silence (CA-8), aucune relance. Constat ajouté : au-delà de `JWT_EXPIRATION` (3600 s par défaut), un jeton périmé n'a plus de son d'`url` jusqu'à la reconnexion ; rouvert avec US-021 du hub (US-FW-021 constat 11, dette « Son d'une `url` : jeton du `GET` à l'échéance »).
- **S6, jingle non interruptible (CA-3)** : règle gardée ; seuls les chiffres de durée changent : en WAV PCM 16 bits, 10 Mio durent ≈ 59 s à 44,1 kHz stéréo et ≈ 328 s à 16 kHz mono (au lieu de 625 s à 128 kbit/s en mp3).
- **Constats reportés d'office** (hors partie jouée, US-FW-021 constats 11 à 17) : `sound_id` de `play_sound_url` = UUID du jingle, non validé par le buzzer (12) ; `play_sound_url` émis depuis la PR #340 du hub mais ignoré par le buzzer jusqu'au lot C (13) ; `Content-Type` non vérifié, seuls `RIFF`/`WAVE` et le bloc `fmt` comptent (14) ; `url` absolue composée par le hub : base injoignable ou `//uploads` → silence (15) ; jingle supprimé ou fichier absent → `404` → silence (16) ; délai de 10 s sans premier son gardé provisoire (17).
- **D2 de #144** n'est pas réécrite : le jalon la marque « remplacée par D7 » pour le lot C.

**Fichiers** : `docs/specs/US-FW-021-sons.md`, `docs/specs/US-FW-020-photo-ou-son-avant-une-question.md` (partie son seulement), `docs/specs/JALON-images-et-sons.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) S5 : le cadrage supposait le renouvellement US-021 non implémenté côté hub ; relu à `345778c`, il l'est (`token-expiry-warning.ts`, `auth_refresh` dans `ws-route.ts`, `token-expiry.ts`, fermeture `4002`) : le « jeton courant » est donc le dernier accepté (`auth` ou `auth_refresh`), et le constat d'expiration ne vaut que si le lot C garde l'ancien jeton ; la règle « `401` → silence, aucune relance » est inchangée ; (2) S4 : mixer la stéréo en mono et accepter 8 à 48 kHz exigent un rééchantillonnage ou un I²S reconfiguré par fichier, coût non mesuré ; (3) S3 : une suite de deux ambiances saute la première (l'autre attend derrière elle), lecture littérale de la règle ; (4) US-FW-020 photo (« JPEG ou PNG ») contredit encore D7 : non touché, surplus ; (5) numéro #152 pris à la suite de #151 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le cadrage ou le `feat` du lot C (tampon de flux, rééchantillonnage, jeton du client HTTP), le hub valide ou documente un sous-format WAV différent, ou Olivier tranche autrement l'ambiance sautée.

---

## #153 — fix(sound): skip an ambience that other sounds wait behind

**Date** : 2026-12-10. **Contexte** : la décision #152 (S3) tranche US-FW-021 CA-4 : une ambiance (`WAITING`, `SUSPENSE`) arrivée à son tour en tête de file alors qu'un autre son attend derrière elle est **sautée**, jamais jouée, sans relance. `SoundQueue::Advance` lançait la tête de file sans regarder ce qui attend, et `SoundQueueTest.AnAmbienceArrivingDuringAnotherSoundKeepsItsPlaceInTheQueue` figeait l'inverse (dette « File de sons : une ambiance avec un son derrière elle est jouée au lieu d'être sautée »). Code dormant : rien n'est câblé dans `src/main.cpp`.

**Décision** —
- **S1, saut** : dans `SoundQueue::Advance`, un son tiré de la file qui est l'ambiance alors que la file n'est pas vide derrière lui est passé sans être lancé, et la boucle continue au suivant. Le test « un son derrière » est fait à chaque tour de la boucle, après le retrait de la tête : l'échec d'un son au démarrage (CA-8) peut laisser une ambiance seule en tête dans le même tour, elle se joue alors.
- **S2, ce qui est l'ambiance** : `SoundQueue::IsAmbience(QueuedSound)` (privé) dit « son système `WAITING` ou `SUSPENSE` », lu par `IsAmbiencePlaying` (coupure à l'arrivée d'un son, #148) et par le saut ; une `url` n'est jamais l'ambiance, quel que soit son texte (#151).
- **S3, deux ambiances de suite** : la seconde est un autre son qui attend derrière la première : la première est sautée, la seconde, seule en tête, se joue (lecture littérale, point à challenger (3) de #152).
- **S4, ambiance devant un son qui ne démarre pas** : l'ambiance est sautée dès qu'un son attend derrière elle à son tour, même si ce son échoue ensuite (CA-8) : rien n'est joué. Lecture littérale de CA-4 (« alors qu'un autre son attend déjà derrière elle ») ; la file ne peut pas savoir qu'un son échouera sans le lancer. Épinglée par `SoundQueueTest.AnAmbienceSkippedForASoundThatFailsToStartIsNotPlayedEither`, seul test à tuer le mutant de l'autre lecture (l'ambiance sautée est jouée si rien derrière elle ne démarre).
- **Tests** (`test_sound`) : `SoundQueueTest.AnAmbienceArrivingDuringAnotherSoundKeepsItsPlaceInTheQueue` réécrit en `AmbienceTest.AtTheHeadOfTheQueueWithASoundBehindItIsSkippedForThatSound` (rouge vu ; garde les assertions « l'ambiance qui arrive pendant un son ne le coupe pas », revue) ; nés verts et mutés : `AmbienceTest.AtTheHeadOfTheQueueWithNothingBehindItIsPlayed`, `SoundQueueTest.OfTwoAmbiencesInARowTheFirstIsSkippedAndTheSecondPlayed`, `QuestionSoundQueueTest.AnUrlWithASoundBehindItIsNeverSkippedAsAnAmbience`, `SoundQueueTest.AnAmbienceSkippedForASoundThatFailsToStartIsNotPlayedEither`, `SoundQueueTest.AnAmbienceLeftAloneByASoundThatFailsToStartIsPlayed`.

**Fichiers** : `lib/sound/SoundQueue.h`, `test/test_sound/test_sound.cpp`, `DEBTS.md` (dette soldée, supprimée ; dette « la source comparée hors du `switch` exhaustif » renvoyée vers `IsAmbience`), `docs/specs/US-FW-021-sons.md` (en-tête « Statut », CA-4 Preuve et Statut, constat 9), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) type `fix` alors que `CLAUDE.md` classe le code dormant en `chore` : titre gardé, validé par Olivier ; (2) S4 : l'ambiance sautée pour un son qui échoue donne le silence ; l'autre lecture (ne sauter que si un son derrière démarre) exigerait de lancer le suivant avant de juger l'ambiance ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (4) numéro #153 pris à la suite de #152 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : F3 câble un vrai lecteur et le smoke montre un écart de saut, ou Olivier tranche S3 ou S4 autrement.

## #154 — fix(serialization): keep the buzzer running once the hub accepts it

**Date** : 2026-12-10. **Contexte** : sur le buzzer réel (`main` à `14cb376`), juste après `auth_success`, « Guru Meditation Error … Stack canary watchpoint triggered (loopTask) » puis redémarrage en boucle ; le comportement attendu (D4, US-FW-019 ; US-FW-005) n'est jamais atteint. La pile de loopTask fait 8 192 octets ; le backtrace montre une trame de 6 416 octets. Mesuré avec le compilateur de la CI (xtensa-esp32s3-elf-g++ 8.4.0, esp-2021r2-patch5, `-std=gnu++17 -Os -mlongcalls -fexceptions -fstack-usage`, ArduinoJson 7.4.3) : `MessageDeserializer::Parse` a une trame de 6 320 octets. Chaque `message = message.WithX(...)` crée une copie temporaire de `HubMessage` (~350 octets sur 32 bits) ; GCC ne superpose pas la vingtaine de temporaires.

**Décision** —
- **D1, correction** : `Parse` remplit le message sur place. `HubMessage` gagne un `Set…` **privé** par `With…`, accessible au seul désérialiseur (`friend class MessageDeserializer`) ; chaque `With…` garde sa sémantique (copie, `const`) et délègue à son `Set…`, la règle « champ + drapeau » ne vit qu'à un endroit. `choices` et `ranking` sont déplacés. Trame de `Parse` : 6 320 → 1 008 octets. Comportement de `Parse` inchangé (`test_deserialization` vert, 155 tests).
- **D2, garde-fou** : `scripts/compiler-warnings.py` ajoute `-Werror=frame-larger-than=2048` à nos fichiers (`src/`, `lib/`, `test/`) pour l'env `esp32` seulement (`STACK_FRAME_FLAGS`, clé `PIOENV`). Pas en natif : `-O0` et 64 bits y grossissent les trames, et ce n'est pas la pile du buzzer. `frame-larger-than` plutôt que `-Wstack-usage` : notre code n'a ni `alloca` ni tableau de taille variable, la trame statique suffit.
- **D3, seuil de 2 048 octets** : le quart de la pile de loopTask, qui porte une chaîne d'au moins cinq de nos trames (gestionnaire de connexion, répartiteur, rendu, présentation, dessin) sous celles du framework et de `WebSockets`. Mesuré localement sur `lib/` (toutes les unités des tests compilées par xtensa) : `Parse` corrigé 1 008, puis `RetainingScreen::Display` (lambda de coupure) 752, `ConnectionEventHandler::OnMessageReceived` 736, `ScreenPresenter::ScreenFor` 528 ; tout le reste sous 500. Le seuil laisse le double de la plus grosse trame légitime et refuse l'ancienne (6 288 octets selon `-Wframe-larger-than`). `src/` n'est pas compilable ici (framework Arduino absent) : la CI fait foi.
- **Rouge** : constaté hors PlatformIO avec le même compilateur et les flags du script : `MessageDeserializer.cpp:135:1: error: the frame size of 6288 bytes is larger than 2048 bytes [-Werror=frame-larger-than=]`.

**Écarté** — surcharges `With…() &&` qui modifient `*this` : `message = std::move(message).WithX(...)` rendrait encore un `HubMessage` par valeur (un temporaire par appel, trame non mesurée), ou un `HubMessage&&` qui pend dans `const HubMessage &m = HubMessage{"t"}.WithX(...)` ; `Set…` publics : ouvrent la mutation à tout le code, alors qu'un seul consommateur en a besoin ; agrandir la pile de loopTask (`SET_LOOP_TASK_STACK_SIZE`) : masque la cause et coûte de la RAM interne à chaque tâche future qui copierait le motif.

**Fichiers** : `scripts/compiler-warnings.py`, `lib/serialization/HubMessage.h`, `lib/serialization/MessageDeserializer.cpp`, `DEBTS.md` (deux dettes : total de la pile de loopTask non mesuré ; seuil appliqué à `test/` et aux en-têtes tiers), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `friend` plutôt qu'une API publique de mutation ; (2) seuil de 2 048 octets plutôt que 1 024 (refuserait `Parse` corrigé à 1 008 de justesse, sans marge) ou 4 096 (la moitié de la pile) ; (3) le garde-fou s'applique aussi à `test/` sous `esp32` (aucun test n'y est construit aujourd'hui) ; (4) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (5) numéro #154 pris à la suite de #153 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : un nouveau « Stack canary » sur loopTask, ou un build `esp32` rouge sur une trame de `src/`.

---

## #155 — fix(rendering): write the question count in the singular

**Date** : 2026-12-10. **Contexte** : la décision #143 (G6) écrivait « N questions » pour tout N, « 1 questions » compris, la spec ne disant rien du singulier (US-FW-019 constat 10, point à challenger (1) de #143, dette « Attente du maître du jeu et présentation de la partie… »). Olivier rouvre le constat 10 le 2026-12-10. CA : US-FW-019 CA-3 (D5, l'écran de `game_started`).

**Décision** —
- **P1, singulier** : le libellé du nombre de questions de D5 est « 1 question » pour 1, « N questions » au pluriel à partir de 2 (« 2 questions », « 12 questions »). Remplace G6 de #143.
- **P2, zéro ou négatif** : jamais envoyé par le hub (un quiz a au moins dix questions, hub US-008 CA-1) : constat reporté d'office, comportement actuel gardé tel quel, « 0 questions » (un négatif reste au pluriel, tel que reçu).
- **Code** : `DisplayState::QuestionCountLabel` choisit « question » si le nombre vaut 1, « questions » sinon ; la règle ne vit qu'à cet endroit (`ScreenPresenter` le lit pour `GameIntroScreen`).
- **Tests** : `DisplayStateTest.TheGameIntroWritesASingleQuestionInTheSingular` (`test_rendering`, rouge vu : « 1 questions ») ; nés verts et mutés : `DisplayStateTest.TheGameIntroWritesTheQuestionsInThePluralOnEitherSideOfOne` (« 2 questions », « 0 questions » : mutants `<= 1`, `< 3`, `>= 1`, `!= 0` tués) ; `GameIntroLayoutTest.TheQuizNameWrapsOnOneOrTwoLinesAt48PixelsAndTheQuestionCountFitsOnOneLineAt38Pixels` (`test_text_layout`) mesure « 1 question » à 141 px en 38 px, une ligne (mutant « toujours pluriel » tué).

**Fichiers** : `lib/rendering/DisplayState.h`, `test/test_rendering/test_rendering.cpp`, `test/test_text_layout/test_text_layout.cpp`, `docs/specs/US-FW-019-attente-du-maitre-et-presentation-de-la-partie.md` (en-tête « Statut », CA-3, constat 10), `DEBTS.md` (« 1 questions » retiré de la dette « Attente du maître du jeu et présentation de la partie… »), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) un négatif donne « -1 questions » : lecture littérale de « comportement actuel gardé », jamais envoyé ; (2) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici, la CI fait foi ; « 1 question » jamais constaté sur la dalle (le faux hub envoie 12) ; (3) numéro #154 renuméroté en #155 après la fusion de la PR #209, qui avait pris #154.

**Condition de réouverture** : le hub accepte un quiz de 0 question ou envoie un nombre négatif, ou Olivier veut un autre libellé.

---

## #156 — chore(ci): leave the generated font tables out of the duplication check

**Date** : 2026-12-10. **Contexte** : la porte SonarQube Cloud de `main` est rouge : « 19.4% Duplication on New Code (required ≤ 3%) » (check-run « SonarCloud Code Analysis » de `b5b3b4e`). Chronologie lue dans les check-runs des commits de fusion : 0,0 % jusqu'à la PR #192, 8,6 % à la PR #193 (premières polices VLW), 21,3 % à la PR #195 (polices VLW sur tous les écrans, `src/fonts/OswaldRegular{30,38,48}Vlw.h`, environ 2 Mo), puis 19,4 % ; les PR #205 à #209 affichent 0 % (aucune n'ajoute de table). Cause : les tables d'octets générées de `src/fonts/` (`OswaldRegularNNVlw.h` par `scripts/generate-vlw-font.py`, `OswaldRegularNN.h` par `scripts/generate-gfx-font.py`), dont les lignes se répètent. L'analyse est celle du scanner de la CI (job `native-tests`, run 48546994892 : `sonar-project.properties` lu, « CPD Executor Calculating CPD for 94 files », « ANALYSIS SUCCESSFUL ») ; elle reste informative (décision #95). Aucun CA de CDC (outillage).

**Décision** —
- **C1, exclusion de la seule détection de duplication** : `sonar.cpd.exclusions=src/fonts/**` dans `sonar-project.properties`, avec un commentaire qui en donne la raison. Les tables restent dans `sonar.sources` : règles, problèmes et mesures autres que la duplication s'y appliquent toujours.
- **C2, commentaire d'en-tête** : « Aucune exclusion des sources ni des tests » devient « Aucune exclusion des sources ni des tests de l'analyse : seules la couverture (`src/`) et la détection de duplication (`src/fonts/`) en ont », pour rester vrai.
- **C3, garde** : aucune ajoutée ; la dette « Garde Sonar : exclusions non gardées » est réécrite (sa condition de réouverture, une première exclusion, est atteinte).

**Écartés** — `sonar.exclusions=src/fonts/**` : sortirait les tables de toute l'analyse, plus large que le besoin ; refactorer seul le code de mise en page dupliqué (anneau, marge de 10 px, couleurs de place) : utile mais ne remet pas la porte au vert, les tables portent l'essentiel des lignes dupliquées (session suivante du lot) ; marquer les tables comme générées autrement (renommage, en-tête « generated », réglage côté interface de SonarQube Cloud) : SonarQube Cloud n'a pas de marqueur de code généré pour C++ connu ici, et un réglage hors dépôt ne se relit pas dans la PR.

**Conséquences** — Aucun comportement ni binaire modifié (ni `src/`, ni `lib/`, ni `test/`, ni `ci.yml`) : pas de smoke test, pas de test natif possible pour un fichier de configuration Sonar. La PR montrera 0 % de duplication comme toutes les PR sans table ajoutée : la baisse sur `main` ne se constate qu'après fusion, dans le check-run Sonar du commit de fusion (attendu : nettement sous 19,4 %, sans garantie de passer sous 3 % tant que le code de mise en page dupliqué reste) et dans le log du scanner (le nombre de fichiers du « CPD Executor », 94 avant, doit baisser, jusqu'à six de moins). `DEBTS.md` : dette « Garde Sonar : exclusions non gardées » réécrite.

**Fichiers** : `sonar-project.properties`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `src/fonts/**` exclut aussi les GFXfont 1 bit (`OswaldRegularNN.h`), générés eux aussi, pas seulement les VLW ; (2) le taux résiduel sur `main` après fusion n'est pas connu d'avance (sonarcloud.io injoignable depuis la session) ; (3) numéro #156 pris à la suite de #155 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : la duplication sur `main` reste au-dessus de 3 % après la fusion et la session de refactor du lot, ou un fichier écrit à la main est ajouté dans `src/fonts/`, ou SonarQube Cloud offre un marqueur de code généré pour C++.

---

## #157 — refactor(rendering): share the duplicated layout code

**Date** : 2026-12-10. **Contexte** : trois dettes de duplication fortuite dans le rendu (session 2 du lot ouvert par #156) : les mesures de l'anneau (128, 9, 55) écrites dans `GfxScreen` et dans le garde de `test_waiting_symbol` ; la marge de 10 px écrite dans `GfxScreen::margin`, `PodiumLayout::TextMargin`, `StatusBannerText::Margin`, `TopBarName::Margin` et en dur dans `test_text_layout` ; l'or, l'argent et l'orange par place écrits dans `PodiumLayout` et `RankingLayout`, `PodiumRow` portant aussi la ligne du classement intermédiaire. Aucun CA de CDC (refactor, pixels inchangés).

**Décision** —
- **A1, anneau** : `lib/rendering/Ring.h` (`Ring::Diameter`, `Stroke`, `InnerRadius = Diameter / 2 - Stroke`), lu directement par `GfxScreen` (sans alias, correction après revue) et par le garde « le symbole tient dans l'anneau ». Un en-tête à lui plutôt que `WaitingSymbol.h` : l'anneau est dessiné par cinq écrans (« Hors jeu », « Connexion refusée », « Trop tard », D3, D4), le symbole d'attente seulement par deux.
- **M1, une seule marge** : `TextArea::Margin` est la marge de 10 px de chaque bord de la dalle ou d'une zone, celle que `DrawTextIn` retire comme celle des dessins posés contre un bord (nom et icône de liaison du bandeau du haut, coche et texte d'un bandeau, points des tentatives). Tranché comme **une** règle : le commentaire de `GfxScreen::margin` la définissait ainsi (« sur chaque bord de la dalle ou de la zone »), les tests mesuraient l'en-tête aligné à gauche dans « 800 − 2 × 10 » comme les zones de `DrawTextIn`, et aucune maquette ne distingue les deux (elle met 2,5 u, soit 20 px, aux bandeaux). `GfxScreen::margin`, `PodiumLayout::TextMargin`, `StatusBannerText::Margin` et `TopBarName::Margin` sont retirés ; les mesures de `test_text_layout` lisent `TextArea::Margin` et `PanelWidth`, et les trois aides qui reprenaient `DrawTextIn` dans une bande de toute la largeur n'en font plus qu'une (`PlaceInAFullWidthBand`).
- **P1, couleurs de place** : `Palette::PlaceColors` (`std::array` de trois : or, argent, orange), lu par `PodiumLayout` et `RankingLayout`. Le plafond de trois places reste écrit quatre fois (`ScreenPresenter::PodiumStepCount`, `PodiumLayout::ColumnCount`, `RankingLayout::PlaceCount`, taille de `PlaceColors`) : un `static_assert` dans les trois premiers les relie à `PlaceColors.size()` (correction après revue) ; la constante unique reste en dette.
- **P2, ligne du classement** : `PodiumRow` devient `RankingRow` (renommage seul).

**Écartés** — deux règles de marge (`TextArea::Margin` pour `DrawTextIn`, une marge « bord de la dalle » pour les dessins posés contre un bord) : aurait laissé 10 px écrit deux fois (`GfxScreen` et `TopBarName`) pour une distinction qu'aucune source ne fait ; les constantes de l'anneau dans `WaitingSymbol.h` (piste de la dette) : `GfxScreen` aurait lu la mesure de « Hors jeu » dans le modèle du symbole de D3 et D4 ; un test qui fige `Ring::InnerRadius` à 55 : le garde existant lit la constante et rougit si le vide intérieur rétrécit sous le symbole (mutant `InnerRadius = 35` tué).

**Conséquences** — Aucun pixel, aucune couleur, aucun texte modifié : toutes les valeurs sont celles d'avant. `DEBTS.md` : « Constantes de l'anneau écrites trois fois » et « Classement intermédiaire : place et ligne dupliquées » soldées (supprimées) ; « Marge de 10 px écrite plusieurs fois » réduite à sa part hors périmètre, l'indice de la police de 30 px et les réglages de police de `GfxScreen` (renommée « Indice de la police de 30 px écrit plusieurs fois ») ; « Plafond de trois marches écrit deux fois » mise à jour (quatre sites, liés par des gardes).

**Fichiers** : `lib/rendering/Ring.h` (nouveau), `lib/rendering/WaitingSymbol.h`, `lib/rendering/TextArea.h`, `lib/rendering/TopBarName.h`, `lib/rendering/StatusBannerText.h`, `lib/rendering/PodiumLayout.h`, `lib/rendering/RankingLayout.h`, `lib/rendering/Palette.h`, `lib/rendering/ScreenModel.h`, `lib/rendering/ScreenPresenter.h`, `src/GfxScreen.h`, tests (`test_waiting_symbol`, `test_text_layout`, `test_screen_model` et les suites qui construisent une ligne de classement), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) M1 : le nom `TextArea` couvre désormais aussi l'icône de liaison et les points des tentatives ; (2) `RankingRow` (la ligne) et `Palette::RankingRow` (son fond) portent le même nom dans deux portées ; (3) `AreaWidth = 780` en tête de `test_text_layout` (tests de `TextLayout` en police 6 × 8) n'est pas relié à la marge : il caractérise `TextLayout`, pas `GfxScreen` ; (4) numéro #157 pris à la suite de #156 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : une maquette ou une spec qui donne au bord de la dalle une autre marge que celle d'une zone de texte (M1 se scinde alors en deux constantes).

---

## #158 — chore(sound): queue the jingle of the hub

**Date** : 2026-12-11. **Contexte** : le hub émet `play_sound_url` `{type, sound_id, url}` depuis sa PR #340 (relu à `345778c`, décision #152) ; le buzzer l'ignorait (US-FW-021 constat 13). Sur le modèle de #151, le buzzer lit ce message et met l'`url` du jingle dans la file existante, en **code dormant** (rien dans `src/main.cpp`, aucun lecteur réel, aucun flux HTTP). CA : US-FW-021 CA-1 et CA-2 pour `play_sound_url`, et CA-3, CA-4, CA-5 pour ce message. Hors périmètre : le lecteur réel et le `GET` (CA-12, lot C), le câblage, le faux hub. Aucun comportement observable ne change.

**Décision** —
- **J1, lecture** : `MessageDeserializer::Parse` lit l'`url` de `play_sound_url` dans le champ `url` existant de `HubMessage` (celui de `question_media`, aucun accesseur nouveau) et **renvoie `nullopt`** (message ignoré en entier) si elle n'est pas un texte non vide : absente, `null`, nombre, tableau ou vide (CA-2). L'`url` est gardée telle quelle.
- **J2, `sound_id` non validé** (choix figé par Olivier, constat 12) : le `sound_id` d'un jingle (UUID en base) n'est ni lu ni vérifié ; seule l'`url` décide. `AnySoundIdOfAJingleTest` l'épingle (absent, `null`, nombre, vide, pas un UUID).
- **J3, une règle d'`url`** : `IsUsableUrl` (espace de noms anonyme de `MessageDeserializer.cpp`) dit « texte non vide », lu par `question_media` et par `play_sound_url`.
- **J4, aiguillage** : `HubMessageDispatcher::IsUrlToPlay` remplace `IsSoundOfAQuestionToPlay` : le jingle **dans tout mode** (CA-1) et le son d'une question sauf sur un buzzer armé (CA-7, inchangé) partagent le même appel `SoundQueue::EnqueueUrl` et la même garde « sans file, aucun effet ». Le jingle est donc un élément `Url` de la file : ordre d'arrivée, jamais pris pour l'ambiance ni sauté, coupe l'ambiance en cours, non interruptible (CA-3, CA-4, constat 7), coupé à la perte de liaison (CA-6, `SoundQueue::OnLinkLost`) et muet une fois Éliminé (CA-5). La file n'est pas modifiée.
- **Tests** : rouges vus : `MessageDeserializerJingleTest.ReadsTheUrlAsIs`, `UnusableJingleUrlTest` (`test_deserialization`), `PlaySoundUrlTest` (trois modes), `HubMessageDispatcherSoundTest.WithoutAQueueTheJingleHasNoEffect` (plantage par pointeur nul) (`test_dispatch`) ; nés verts et mutés : `AnySoundIdOfAJingleTest`, `JingleQueueTest` (cinq tests, `test_dispatch`), `SoundWiringTest.TheJingleOfTheHubIsPlayedFromItsUrl` et `UnusableJingleMessageTest` (`test_connection`).

**Écartés** — un champ `HubMessage` propre au jingle (`jingleUrl`) : deux noms pour la même donnée, lue par le même appel ; valider le `sound_id` comme un UUIDv7 : écarté par le constat 12 ; un nouvel `EnqueueJingle` dans la file : le jingle et le son d'une question ont les mêmes règles (CA-3, CA-4, CA-7), une seule source `Url` suffit.

**Fichiers** : `lib/serialization/MessageDeserializer.cpp`, `lib/dispatch/HubMessageDispatcher.h`, tests de `test_deserialization`, `test_dispatch`, `test_connection`, `DEBTS.md`, `docs/specs/US-FW-021-sons.md` (en-tête « Statut », CA-1 à CA-5 Preuve et Statut, constat 13 soldé, sources), `docs/specs/JALON-images-et-sons.md` (renvoi au constat 13), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) CA-6 et CA-8 pour le jingle ne sont pas reprouvés au niveau du dispatch : ils le sont dans `test_sound` pour tout élément `Url` (`QuestionSoundQueueTest.ALostLinkCutsTheSoundOfAQuestionInProgress`, `AnUrlThatFailsToStartIsSkippedForTheNextSound`) ; (2) un jingle reçu par un buzzer armé est joué (CA-1, « tout mode »), alors que le son d'une question y est muet (US-FW-020 CA-4) : les deux règles vivent dans `IsUrlToPlay` ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` (dont `-Werror=frame-larger-than=2048` sur `Parse`, décision #154) non exécuté ici ; la CI fait foi ; (4) numéro #158 pris à la suite de #157 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le lot C câble un vrai lecteur de flux (le port peut changer), un besoin de journal ou de cache par jingle (constat 12), ou Olivier veut un jingle interruptible (constat 7).

---

## #159 — chore(sound): read the header of a wav stream

**Date** : 2026-12-11. **Contexte** : US-FW-021 CA-12 fixe les sous-formats WAV acceptés pour le jingle et le son d'une question (décision #152, S4) et la lecture en flux, sans copie du fichier entier en mémoire ; le décodeur est le lecteur WAV maison (D7, décision #144 ; constat 4). Le lot C n'a encore aucun lecteur. Cette session écrit la **partie format seulement** : un lecteur incrémental de l'en-tête, en **code dormant** (rien dans `src/main.cpp`). Hors périmètre : le `Content-Type` (constat 14), le mixage stéréo, le `GET` HTTP, le jeton, le délai de 10 s, l'I²S. Aucun comportement observable du buzzer ne change.

**Décision** —
- **W1, format étendu refusé** (choix d'Olivier du 2026-12-11) : un bloc `fmt ` au code `WAVE_FORMAT_EXTENSIBLE` (0xFFFE) est **refusé**, même s'il porte du PCM 16 bits ; seul le code 1 (PCM) est accepté. Écarté : lire le sous-format de l'extension. CA-12 l'écrit.
- **W2, règle** : accepté seulement `RIFF` … `WAVE`, un bloc `fmt ` au code 1, 16 bits, 1 ou 2 canaux, de 8 000 à 48 000 Hz inclus, puis un bloc `data`. Les blocs inconnus avant `fmt ` ou entre `fmt ` et `data` (`LIST`, `fact`…) sont sautés sans être mis en mémoire, octet de bourrage d'un bloc de taille impaire compris (format RIFF) ; le reste d'un bloc `fmt ` de plus de 16 octets aussi. Refusé : tout le reste, dont un fichier qui n'est pas `RIFF`/`WAVE`, 8 ou 24 bits, ADPCM, flottant, 0 ou 3 canaux, 7 999 ou 48 001 Hz, `data` avant `fmt `, un bloc `fmt ` de moins de 16 octets (avant bourrage). Le débit et l'alignement de `fmt ` ne sont pas vérifiés (constat 14 : codage, bits, canaux, fréquence).
- **W3, interface** (choix non observable) : `WavHeaderReader` (`lib/sound/WavHeaderReader.h`, en-tête seul). `size_t Feed(bytes, length)` lit un morceau et rend le nombre de ses octets qui appartiennent à l'en-tête : une fois `Accepted`, l'audio commence à `bytes[rendu]`, dans le même morceau ; après un verdict, `Feed` ne lit plus rien. `GetVerdict()` rend `NeedsMoreBytes`, `Accepted` ou `Refused` ; `SampleRate()` et `Channels()` valent une fois `Accepted`. Machine à états (`RiffHeader`, `ChunkHeader`, `FormatBody`, `switch` exhaustif sous `-Werror=switch`) ; un champ de 16 octets et des compteurs de saut sur 64 bits : 72 octets en natif 64 bits.
- **W4, validation au bloc `data`** (choix non observable) : le format est jugé quand `data` arrive, pas à la fin de `fmt ` ; `data` avant `fmt ` trouve donc un format vide et est refusé sans branche propre.
- **Tests** (`test/test_wav_header_reader`, 28 tests) : rouges vus pour l'acceptation à la fréquence et aux canaux de l'en-tête, l'attente de l'en-tête entier octet par octet, la position de l'audio, `RIFF`/`WAVE`, les neuf formats refusés, le bloc inconnu avant `fmt `, le bourrage d'un bloc inconnu et d'un `fmt ` impair, le `fmt ` de 14 octets ; nés verts et mutés : `fmt ` de 15 octets (bourrage non compté), `data` avant `fmt `, bloc inconnu entre `fmt ` et `data`, gros bloc inconnu sauté par morceaux.

**Cas non tranchés, remontés sans code dédié** — (1) deux blocs `fmt ` avant `data` : le dernier lu l'emporte, non testé ; (2) la taille du bloc `data` n'est ni lue ni rendue : un bloc placé après `data` (`LIST` en fin de fichier) serait pris pour de l'audio par le futur lecteur ; (3) un bloc `data` vide est accepté ; (4) un flux qui s'arrête avant le verdict laisse `NeedsMoreBytes` : c'est à l'appelant de conclure (CA-8, délai de 10 s).

**Fichiers** : `lib/sound/WavHeaderReader.h`, `test/test_wav_header_reader/test_wav_header_reader.cpp`, `DEBTS.md`, `docs/specs/US-FW-021-sons.md` (en-tête « Statut », CA-12 Critère, Preuve et Statut, sources), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) les cas non tranchés ci-dessus ; (2) la validation au bloc `data` (W4) laisse télécharger les blocs inconnus qui suivent un `fmt ` refusé avant de conclure ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (4) numéro #159 pris à la suite de #158 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (le lecteur consomme l'audio et peut avoir besoin de la taille de `data`), Olivier tranche un des cas non tranchés, ou le hub valide un sous-format WAV différent.

## #160 — chore(sound): read the size of the wav data

**Date** : 2026-12-11. **Contexte** : la décision #159 a laissé au lecteur d'en-tête WAV (`WavHeaderReader`, US-FW-021 CA-12, partie format, code dormant) trois cas non tranchés : deux blocs `fmt ` avant `data` (le dernier lu l'emportait), la taille du bloc `data` ni lue ni rendue (un `LIST` placé après `data` aurait été pris pour de l'audio par le futur lecteur), un bloc `data` vide accepté. Olivier les tranche le 2026-12-11. Cette session reste en **code dormant** : rien dans `src/main.cpp`, ni lecteur audio, ni `GET`, ni mixage. Aucun comportement observable du buzzer ne change.

**Décision** —
- **T1, taille de `data`** (choix d'Olivier du 2026-12-11, règle RIFF) : la taille annoncée par le bloc `data` est lue dans l'en-tête de ce bloc et rendue une fois le fichier accepté ; le futur lecteur ne joue que ces octets : un bloc placé après `data` (`LIST` en fin de fichier) n'est jamais joué. La taille rendue est celle qu'annonce le bloc, **sans** son octet de bourrage. CA-12 l'écrit.
- **T2, deux blocs `fmt `** (choix d'Olivier du 2026-12-11) : un second bloc `fmt ` avant `data` fait **refuser** le fichier (silence, CA-8), dès l'en-tête de ce second bloc, que le premier soit accepté ou non. CA-12 l'écrit.
- **T3, `data` vide** (choix d'Olivier du 2026-12-11) : un bloc `data` de taille 0 fait **refuser** le fichier (silence, la file passe au son suivant, CA-8). Un seul échantillon mono (2 octets) est accepté, de l'autre côté de la borne. CA-12 l'écrit.
- **T4, interface** (choix non observable) : `uint32_t DataSize() const`, valable une fois `Accepted` comme `SampleRate()` et `Channels()` ; ni compteur d'octets restants ni décompte dans `Feed` : le futur lecteur compte lui-même ce qu'il joue (YAGNI, aucun consommateur dans ce diff). Le second `fmt ` est repéré par un drapeau `formatSeen` ; le verdict de `data` reste unique (W4 de #159) : format pris en charge **et** taille non nulle.
- **Constat reporté d'office, sans arbitrage** : une taille de `data` impaire (ou qui n'est pas un multiple de l'alignement, 2 octets en mono, 4 en stéréo) est **acceptée** et rendue telle quelle (3 octets rendent 3) ; ce que le futur lecteur fait de l'échantillon incomplet n'est pas tranché. Une taille de `data` plus grande que ce qui arrive vraiment n'est pas vérifiée : le flux s'arrête avant (CA-8, CA-6).
- **Tests** (`test/test_wav_header_reader`, 36 tests, +6) : rouges vus pour la taille rendue malgré un `LIST` final (ne compile pas, puis vert par valeur en dur), la taille lue sur ses quatre octets (`0x01020304`), deux blocs `fmt ` (`RefusedFileTest`, cas `TwoFormatChunks`), `data` vide (cas `EmptyData`) ; nés verts et mutés : un seul échantillon mono accepté, taille impaire rendue sans bourrage. **Après revue** : le test du premier rouge (`TellsTheSizeOfTheDataSoThatAChunkAfterItIsNotAudio`) est supprimé : le lecteur s'arrête à l'en-tête de `data` et ne voit jamais le `LIST` final, le test ne prouvait que la taille rendue, déjà prouvée par les tests de taille, qui tuent sans lui ses mutants ; né vert et muté, un `fmt ` hors format suivi d'un `fmt ` pris en charge est refusé (cas `UnsupportedFormatThenSupportedFormat`, seul à tuer le mutant « second `fmt ` refusé seulement si le premier est pris en charge ») ; toujours 36 tests.

**Fichiers** : `lib/sound/WavHeaderReader.h`, `test/test_wav_header_reader/test_wav_header_reader.cpp`, `DEBTS.md`, `docs/specs/US-FW-021-sons.md` (en-tête « Statut », CA-12 Critère, Preuve et Statut, sources), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le constat de la taille impaire (ci-dessus) ; (2) `DataSize()` sans décompte : si le lecteur du lot C préfère que le lecteur d'en-tête découpe lui-même les morceaux suivants (audio, puis le reste), l'interface changera alors ; (3) un `fmt ` refusé est jugé dès son en-tête s'il est le second, mais un premier `fmt ` hors format n'est toujours jugé qu'à `data` (W4 de #159) ; (4) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (5) numéro #160 pris à la suite de #159 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (le lecteur consomme `DataSize()` et peut demander une autre forme), Olivier tranche la taille impaire, ou le hub valide un sous-format WAV différent.

---

## #161 — refactor(sound): clean up the leftovers of the jingle queue

**Date** : 2026-12-11. **Contexte** : nettoyage des restes laissés par les sessions du jingle (#158 à #160), périmètre figé par Olivier en quatre points. Aucun comportement observable ne change ; aucun CA, aucune règle, aucun statut de CA n'est modifié.

**Décision** —
- **N1, tests du son système** : `PlaySystemSoundTest` (`test_dispatch`) appuyait après ses assertions. Il est scindé sur le modèle de `PlaySoundUrlTest` (#158) en `PlaysTheSound` et `KeepsTheBuzzerInItsModeAndSendsNothing`, chacun en préparer / agir / vérifier. Ce premier pas (`555b238`) retirait l'assertion `IsArmed()` en la croyant couverte par l'appui qui suit le son : faux, un dispatcher qui appuie lui-même sur `play_system_sound` envoie et verrouille au moment du son, et l'appui de sonde ne le voit pas (le corps de ce commit, qui annonce « même pouvoir de détection », ne peut être réécrit sans force push). Itération de revue : un troisième test, `SendsNothingAndKeepsTheArmingAtTheSound`, vérifie juste après le dispatch, sans appui, que rien n'est envoyé (`Times(0)`) et que l'armement est celui d'avant (`IsArmed()`). Dix sons dans trois modes, 90 cas au lieu de 30. Pouvoir de détection au moins égal, mesuré par six mutants du dispatcher (cas tués de `PlaySystemSoundTest`, `main` `e4a69f4` → tête) : désarmer 20 → 40, ne pas mettre en file 30 → 30, armer en SPEED 20 → 30, armer en MCQ 10 → 20, appuyer `OnBuzzPressed()` 10 → 10, appuyer `OnMcqPressed('A')` 10 → 10 (0 avant l'itération de revue).
- **N2, `url` lue à un seul endroit** : `MessageDeserializer::Parse` valide `question_media` et `play_sound_url` chacun dans sa branche et garde l'`url` une seule fois (`keepsTheUrl`). Trame de `Parse` inchangée en natif (`-fstack-usage`, x86-64 : 1 808 octets en `-O0`, 1 168 en `-Os`, avant comme après) ; la garde `-Werror=frame-larger-than=2048` (#154, #155) est jugée par le build `esp32` de la CI.
- **N3, preuves de US-FW-021** : la colonne Preuve de CA-6 à CA-9 nomme les tests qui existent (vérifiés par `grep` dans `test/`) ; restent « à écrire » la partie smoke ou matériel de CA-6 à CA-8 et tout CA-10 (aucun lecteur). « Aucun écran » de CA-8 n'a pas de test propre : la file et le lecteur n'ont pas accès à l'écran.
- **N4, messages sans écran** : la condition de réouverture de la dette « Table de rendu §8.2 : messages sans écran » est atteinte (hub relu à `55a597d` : `play_system_sound`, `play_sound_url`, `question_media`, `token_expiring_soon` et `token_expired` émis ; `timer_tick` absent de `src/`). `play_system_sound` et `play_sound_url` en sortent : « écran inchangé » est leur règle (US-FW-021 CA-1, `MessageWithoutDisplayTest`). Les autres restent, chacun renvoyé à son entrée de détail, avec l'état du hub et une condition de réouverture à jour. Aucun comportement n'est tranché. Non annoncé au premier pas et signalé à la revue : l'entrée ne renvoie plus à « Classement intermédiaire : preuves manquantes », « Attente du maître du jeu et présentation de la partie : contrat hub, habillage et configuration reportés » ni « Fin de partie : `game_end` et « Merci d’avoir joué ! » repoussés » (ni à « Sons : preuves manquantes et tests à écrire », qui suit `play_system_sound` et `play_sound_url` hors de l'entrée). Ces trois entrées restent dans DEBTS.md, inchangées ; seul le renvoi depuis « messages sans écran » est retiré, l'entrée ne citant plus que les messages encore sans écran et leur entrée de détail.

**Écartés** — remettre l'assertion `IsArmed()` dans `KeepsTheBuzzerInItsModeAndSendsNothing`, après l'appui : elle y vérifierait l'état d'après l'appui, pas celui du son ; vérifier « rien envoyé » puis appuyer dans un même test (`VerifyAndClearExpectations`) : agir après vérifier ; lire l'`url` de tout message qui en porte une (`doc["url"]` hors des deux types) : change ce que `HubMessage` porte pour d'autres types, même si aucun lecteur ne le lit aujourd'hui (mutant équivalent, voir points à challenger) ; une liste des types « à `url` » écrite à part : déplace la duplication sur les noms de types.

**Fichiers** : `test/test_dispatch/test_dispatch.cpp`, `lib/serialization/MessageDeserializer.cpp`, `docs/specs/US-FW-021-sons.md` (Preuve de CA-6 à CA-9), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le mutant « l'`url` est gardée pour tout type » survit à `test_deserialization` (avant comme après) : il est équivalent, `HubMessageDispatcher::IsUrlToPlay` ne lit l'`url` que de `question_media` et `play_sound_url` ; (2) `PlaySoundUrlTest` a la même faiblesse, constatée par mutation (un dispatcher qui appuie lui-même sur `play_sound_url`, `OnBuzzPressed()` ou `OnMcqPressed('A')`, ne rougit aucun test de `test_dispatch`), et d'autres tests du son mêlent encore agir et vérifier (`HubMessageDispatcherSoundTest.ASoundThatFailsToPlayChangesNeitherTheModeNorTheSend`, `LinkLostEmptiesTheQueueAndLetsTheCurrentSoundFinish`) : hors périmètre, nommés en dette (« Tests du son au dispatcher : agir et vérifier mêlés, jingle qui appuierait lui-même non vu ») ; (3) l'entrée « Messages du hub vers les buzzers » range encore `question_media` parmi les messages non émis, et la phrase « Aucun test ni smoke test n'a été écrit ou lancé pour cette US » de US-FW-021 est périmée : hors périmètre, non modifiées ; (4) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (5) numéro #161 pris à la suite de #160 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : un des messages restés sans écran reçoit un écran, ou le hub émet `timer_tick`.

## #162 — refactor(sound): prove that a jingle sends nothing on its own

**Date** : 2026-12-11. **Contexte** : dette « Tests du son au dispatcher : agir et vérifier mêlés, jingle qui appuierait lui-même non vu » (décision #161, point à challenger (2)), périmètre figé par Olivier en quatre points. Tests seuls : aucun code de production modifié ; aucun CA, aucune règle, aucun statut de CA n'est modifié.

**Décision** —
- **Jingle qui appuierait lui-même** : `PlaySoundUrlTest.SendsNothingAndKeepsTheArmingAtTheJingle` (`test_dispatch`, trois modes, né vert, modèle `PlaySystemSoundTest.SendsNothingAndKeepsTheArmingAtTheSound`) vérifie juste après le dispatch, sans appui, que rien n'est envoyé et que l'armement est celui d'avant. Les mutants « le jingle appuie lui-même `OnBuzzPressed()` » et « `OnMcqPressed('A')` », tués par 0 cas à `3efa98e`, le sont par 1 cas chacun.
- **Mise en mode partagée** : `PutTheBuzzerInTheMode`, écrit deux fois (`PlaySystemSoundTest`, `PlaySoundUrlTest`), devient une fonction libre du fichier de test (dispatcher et mode en paramètres). Le reste de la duplication entre les deux fixtures (mêmes deux règles de CA-1, au message près) est assumé et nommé en dette (« Tests du son au dispatcher : deux fixtures pour une même règle »).
- **CA-8** : `ASoundThatFailsToPlayChangesNeitherTheModeNorTheSend`, qui appuyait après son assertion, devient `ASoundThatFailsToPlaySendsNothingAndKeepsTheArming` (au moment du son) et `APressAfterASoundThatFailedToPlaySendsAsInTheModeBefore` (le son raté en préparation, l'appui comme action).
- **CA-6** : `LinkLostEmptiesTheQueueAndLetsTheCurrentSoundFinish` (agir, vérifier, agir, vérifier) devient `LinkLostLetsTheCurrentSoundFinish`, `LinkLostEmptiesTheQueue` et `AfterTheReconnectionNothingIsReplayedAndTheNextSoundPlays`, chacun en préparer / agir / vérifier.
- **Pouvoir de détection** mesuré par 16 mutants (code de production restauré après chacun), cas tués dans `test_dispatch`, `3efa98e` → tête. Ligne du jingle (mutant gardé par le type `play_sound_url`) : désarme 2 → 4, jamais mis en file 8 → 8, arme SPEED 2 → 3, arme MCQ 1 → 2, appuie `OnBuzzPressed()` 0 → 1, appuie `OnMcqPressed('A')` 0 → 1. Ligne du son système : désarme 41 → 42, jamais mis en file 36 → 38, arme SPEED 30 → 30, arme MCQ 20 → 20, appuie `OnBuzzPressed()` 11 → 12, appuie `OnMcqPressed('A')` 10 → 10. Liaison : la perte coupe le son préchargé en cours (`SoundQueue::OnLinkLost`) 1 → 1, la file n'est pas vidée (dispatcher) 1 → 2, la reconnexion rejoue un son 1 → 1, la reconnexion rend la file muette 1 → 1. Aucun mutant ne tue moins de cas qu'avant.

**Écartés** — une fixture unique paramétrée par le message et le mode pour `PlaySystemSoundTest` et `PlaySoundUrlTest` : renomme les fixtures citées par la Preuve de CA-1 et mêle deux grilles différentes, au-delà du point 1 du périmètre (nommé en dette) ; garder l'appui après l'assertion dans le test de CA-8 avec `VerifyAndClearExpectations` : agir après vérifier (déjà écarté par #161).

**Fichiers** : `test/test_dispatch/test_dispatch.cpp`, `docs/specs/US-FW-021-sons.md` (Preuve de CA-6 et CA-8), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) les mutants du jingle sont gardés par le type `play_sound_url` : la ligne `EnqueueUrl` porte aussi le son d'une question, dont l'appui sur un buzzer Inerte serait sans effet ; (2) un son qui échoue ne peut pas, au dispatcher, désarmer seulement quand il échoue (le dispatcher ne voit pas l'échec) : le mutant « désarme » de la ligne du son système en tient lieu ; « arme MCQ » et « arme SPEED » sont équivalents pour les tests de CA-8 (buzzer déjà armé en SPEED) ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi ; (4) numéro #162 pris à la suite de #161 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : un troisième message de lecture ou une règle de CA-1 qui change (dette « deux fixtures pour une même règle »).

## #163 — refactor(sound): check each reconnection sound in its own test

**Date** : 2026-12-11. **Contexte** : itération de la revue de la PR #216 (décision #162), poussée après la fusion de celle-ci et reprise dans une session dédiée sur choix d'Olivier, périmètre figé en trois points. Tests et docs seuls : aucun code de production modifié ; aucun CA, aucune règle, aucun statut de CA n'est modifié. La décision #162 reste telle que fusionnée.

**Décision** —
- **Un comportement par test (CA-6)** : `AfterTheReconnectionNothingIsReplayedAndTheNextSoundPlays` (décision #162) portait deux affirmations et mettait « rien n'est rejoué » dans sa préparation. Il devient `TheReconnectionReplaysNothing` (action : la reconnexion et le tour de `loop()` suivant) et `AfterTheReconnectionTheNextSoundPlays` (action : le message de lecture suivant), chacun en préparer / agir / vérifier. La Preuve de CA-6 de US-FW-021 cite les deux nouveaux noms.
- **Pouvoir de détection** mesuré par 5 mutants de la liaison (code de production restauré après chacun, appliqué sur des copies hors dépôt), cas tués dans `test_dispatch`, `7902c1b` → tête : la file n'est pas vidée (dispatcher) 2 → 3, la reconnexion rejoue les sons vidés 1 → 2, la reconnexion rejoue le son en cours 1 → 2, la reconnexion rend la file muette 1 → 1, la perte coupe le son préchargé en cours (`SoundQueue::OnLinkLost`) 1 → 1. Aucun mutant ne tue moins de cas qu'avant. `test_dispatch` : 211 tests verts.
- **DRY** : la préparation de six lignes recopiée dans chaque test de `HubMessageDispatcherSoundTest` avec une file est nommée en dette (« Tests du son au dispatcher : préparation recopiée dans chaque test »), pas factorisée.

**Écartés** — une fixture `TEST_F` pour `HubMessageDispatcherSoundTest` : gtest refuse de mêler `TEST` et `TEST_F` sous un même nom de suite, donc la fixture réécrirait les onze tests avec file, hors périmètre, ou renommerait ceux que cite la Preuve de US-FW-021 ; modifier la décision #162 déjà fusionnée : une décision fusionnée ne se réécrit pas, l'itération prend son propre numéro.

**Fichiers** : `test/test_dispatch/test_dispatch.cpp`, `docs/specs/US-FW-021-sons.md` (Preuve de CA-6), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) les mutants de la reconnexion sont écrits pour la mesure (le dispatcher n'appelle aujourd'hui rien de la file à la reconnexion) : ils représentent les régressions plausibles, pas un code existant ; (2) « la reconnexion rend la file muette » n'est tué que par `AfterTheReconnectionTheNextSoundPlays`, comme avant ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi.

**Condition de réouverture** : un nouveau test de son au dispatcher, ou un changement du constructeur de `SoundQueue`, `BuzzerBehavior` ou `HubMessageDispatcher` (dette « préparation recopiée dans chaque test »).

## #164 — refactor(sound): share the setup of the sound tests

**Date** : 2026-12-11. **Contexte** : dette « Tests du son au dispatcher : préparation recopiée dans chaque test » (décision #163), périmètre figé par Olivier en cinq points et deux questions (A1 et B1, ses recommandations). Tests et docs seuls : aucun code de production modifié ; aucun CA, aucune règle, aucun statut de CA n'est modifié. Les décisions #162 et #163 restent telles que fusionnées.

**Décision** —
- **Fixture du son au dispatcher** : les onze `TEST(HubMessageDispatcherSoundTest, …)` avec une file (`test_dispatch`) passent en `TEST_F` sur une fixture du même nom, qui porte une fois les six membres (deux mocks en `NiceMock`, `FakeSoundPlayer`, `SoundQueue`, `BuzzerBehavior`, `HubMessageDispatcher`). Les noms des tests ne changent pas : la Preuve de US-FW-021, qui cite `HubMessageDispatcherSoundTest.<nom>`, reste juste sans modification. Les cinq tests qui avaient des mocks simples ne perdent que les avertissements d'appels non attendus ; leurs `EXPECT_CALL(...).Times(...)` restent. Les deux tests de CA-8 règlent `player.failing` dans leur corps, avant d'agir (`FakeSoundPlayer` le lit au moment de jouer).
- **Tests sans file** : `WithoutAQueueThePlayMessageHasNoEffect`, `WithoutAQueueTheSoundOfAQuestionHasNoEffect` et `WithoutAQueueTheJingleHasNoEffect` ne peuvent rester sous ce nom de suite (gtest refuse de mêler `TEST` et `TEST_F`) : ils passent sous `HubMessageDispatcherWithoutSoundQueueTest`, à leurs noms actuels.
- **Base commune** : `QuestionMediaDispatchTest` et `JingleQueueTest`, qui recopiaient les six membres, dérivent de `HubMessageDispatcherSoundTest` et gardent leurs noms et leurs aides (`QuestionMedia`, `SystemSound`, `FinishTheCurrentSound`) ; `QuestionMediaToAnArmedBuzzerTest` dérive toujours de `QuestionMediaDispatchTest`.
- **Un mutant propre par test de la reconnexion (CA-6)** : `AfterTheReconnectionTheNextSoundPlays` revérifiait tout l'historique et tuait aussi les mutants de « rien n'est rejoué ». Il perd et rétablit la liaison sans son avant la perte, puis joue `GAME_START` : seul `GAME_START` est joué. Pouvoir de détection mesuré par les 5 mutants de la liaison de #163 (copies hors dépôt, production restaurée après chacun), cas tués dans `test_dispatch`, `ba4c88d` → tête : la file n'est pas vidée (dispatcher) 3 → 2, la reconnexion rejoue les sons vidés 2 → 1, la reconnexion rejoue le son en cours 2 → 1, la reconnexion rend la file muette 1 → 1, la perte coupe le son préchargé en cours (`SoundQueue::OnLinkLost`) 1 → 1. Les trois baisses sont voulues : les deux mutants du rejeu ne sont plus tués que par `TheReconnectionReplaysNothing`, la file non vidée l'est encore par `LinkLostEmptiesTheQueue` et `TheReconnectionReplaysNothing`. `test_dispatch` : 211 tests verts avant et après.
- **DRY** : la dette « préparation recopiée dans chaque test » est réduite à ce qui reste : `PlaySystemSoundTest` et `PlaySoundUrlTest`, paramétrées, à mocks simples, recopient encore les six membres (dette « préparation recopiée dans les deux fixtures paramétrées »).

**Écartés** — renommer les onze tests ou la suite pour les loger sous un autre nom de fixture : la Preuve de US-FW-021 devrait être réécrite ; garder des mocks simples dans la fixture et des `NiceMock` dans les tests qui en avaient : deux fixtures pour un seul jeu de membres ; garder un son avant la perte dans `AfterTheReconnectionTheNextSoundPlays` en vidant la file jusqu'au bout avant de vérifier : plus long pour le même pouvoir de détection ; faire dériver `PlaySystemSoundTest` et `PlaySoundUrlTest` de la fixture : hors périmètre, leurs mocks passeraient en `NiceMock` (nommé en dette).

**Fichiers** : `test/test_dispatch/test_dispatch.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) les mutants de la reconnexion sont écrits pour la mesure, comme pour #163 ; « la reconnexion rejoue le son en cours » est écrit pour un son qui a démarré (valeur non vide) : un mutant qui rejouerait aussi la valeur initiale vide de la file serait tué par les deux tests ; (2) la décision #158 cite `HubMessageDispatcherSoundTest.WithoutAQueueTheJingleHasNoEffect`, désormais `HubMessageDispatcherWithoutSoundQueueTest.WithoutAQueueTheJingleHasNoEffect` : une décision fusionnée ne se réécrit pas ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi.

**Condition de réouverture** : un changement du constructeur de `SoundQueue`, `BuzzerBehavior` ou `HubMessageDispatcher` (dette « préparation recopiée dans les deux fixtures paramétrées »).

## #165 — refactor(sound): prove that a sound that fails to play sends nothing

**Date** : 2026-12-11. **Contexte** : dette « Tests du son au dispatcher : l'échec du lecteur n'est pas prouvé (CA-8) », relevée à la revue de la PR de la décision #164 : les deux tests de US-FW-021 CA-8 de `HubMessageDispatcherSoundTest` restaient verts si l'on retirait `player.failing`, puisqu'un son joué n'envoie rien non plus. Périmètre figé par Olivier (choix A : la vérification reste visible dans chaque test). Tests et docs seuls : aucun code de production modifié ; aucun CA, aucune règle, aucun statut de CA n'est modifié. La décision #164 reste telle que fusionnée.

**Décision** —
- **Échec du lecteur vérifié au moment du son** : `ASoundThatFailsToPlaySendsNothingAndKeepsTheArming` vérifie aussi, après le `play_system_sound` `BUZZ_LOCKED`, que le lecteur a tenté `BUZZ_LOCKED` une seule fois (`player.attempts`) et ne joue rien (`EXPECT_FALSE(player.IsPlaying())`), en plus de « rien n'est envoyé » et « le buzzer reste armé ».
- **Échec du lecteur vérifié avant l'appui** : `APressAfterASoundThatFailedToPlaySendsAsInTheModeBefore` porte les mêmes vérifications en garde-fou (`ASSERT_EQ`, `ASSERT_FALSE`) dans sa préparation, juste après le son et avant l'appui : la suite n'a plus de sens si le son s'est joué.
- **Noms inchangés** : la Preuve de CA-8 de US-FW-021, qui cite ces deux tests, reste juste sans modification.
- **Pouvoir de détection** mesuré sur des copies hors dépôt (production restaurée) : retirer `player.failing = {"BUZZ_LOCKED"};` rend chacun des deux tests rouge (ils restaient verts à `4689e33`) ; le mutant « la file relance une fois un son qui n'a pas démarré » (`SoundQueue::Advance`) est tué par 0 test de `test_dispatch` à `4689e33`, par les 2 à la tête (6 dans `test_sound` dans les deux cas) ; le mutant « la file tient un échec pour un succès » (retour de `Start` ignoré) n'est tué par aucun test de `test_dispatch`, avant comme après (3 dans `test_sound`) : avec un seul son, il ne change rien de visible au dispatcher. `test_dispatch` : 211 tests verts avant et après.

**Écartés** — une aide partagée dans la fixture (par exemple une méthode qui vérifie l'échec du lecteur) : choix d'Olivier, la vérification reste visible dans chaque test ; un son suivant dans ces tests pour tuer aussi le mutant « échec tenu pour un succès » : c'est la règle « la file passe au son suivant », déjà prouvée par `test_sound`, hors de la dette ; recopier la vérification dans `PlaySystemSoundTest` et `PlaySoundUrlTest` : hors périmètre (dette « préparation recopiée dans les deux fixtures paramétrées »).

**Fichiers** : `test/test_dispatch/test_dispatch.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `EXPECT_*` après l'action dans le premier test, `ASSERT_*` dans la préparation du second : le premier garde toutes ses affirmations visibles en cas d'échec, le second s'arrête avant un appui qui n'aurait plus de sens ; (2) les mutants de `SoundQueue` sont écrits pour la mesure, ils représentent les régressions plausibles, pas un code existant ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.14.0 d'Ubuntu, l'archive 1.17.0 de GitHub étant refusée par le proxy ; `test_dispatch` ne lit pas ArduinoJson), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi.

**Condition de réouverture** : un comportement propre à l'échec au dispatcher (message, écran, relance), ou le `feat` du lot C (échecs réels de CA-8 : flux, délai de 10 s, fichier absent).

## #166 — refactor(sound): share the setup of the parameterized sound tests

**Date** : 2026-12-11. **Contexte** : dette « Tests du son au dispatcher : préparation recopiée dans les deux fixtures paramétrées » (décision #164), périmètre figé par Olivier en quatre points. Tests et docs seuls : aucun code de production modifié ; aucun CA, aucune règle, aucun statut de CA n'est modifié. Les décisions #162, #164 et #165 restent telles que fusionnées.

**Décision** —
- **Base commune** : `PlaySystemSoundTest` (paramètre `std::tuple<std::string, SoundMode>`) et `PlaySoundUrlTest` (paramètre `SoundMode`), qui recopiaient les six membres (deux mocks, `FakeSoundPlayer`, `SoundQueue`, `BuzzerBehavior`, `HubMessageDispatcher`), dérivent de `HubMessageDispatcherSoundTest` avec `::testing::WithParamInterface<...>`, comme `QuestionMediaToAnArmedBuzzerTest`. Pour cela, la déclaration de la fixture `HubMessageDispatcherSoundTest` (et son commentaire) remonte avant `PlaySystemSoundTest` ; ses `TEST_F` restent à leur place. Son commentaire nomme désormais les quatre fixtures dont elle est la base.
- **Noms inchangés** : aucune suite ni aucun test n'est renommé ; la Preuve de US-FW-021 CA-1, qui cite `PlaySystemSoundTest` et `PlaySoundUrlTest`, reste juste sans modification. `test_dispatch` : 211 tests verts avant et après, liste des noms identique (`--gtest_list_tests`).
- **Mocks en `NiceMock`** : les deux fixtures perdent les avertissements d'appels non attendus (69 avertissements « Uninteresting mock function call » sur `test_dispatch` à `3ff0e6f`, 47 à la tête) ; leurs `EXPECT_CALL(...).Times(...)` restent et gardent leur pouvoir. Pouvoir de détection mesuré par les six mutants du dispatcher de #162 (copies hors dépôt, production restaurée, jamais commités), sur la ligne du son système pour `PlaySystemSoundTest` et sur la ligne du jingle (gardée par le type `play_sound_url`) pour `PlaySoundUrlTest`, cas tués `3ff0e6f` → tête : `PlaySystemSoundTest` — désarme 40 → 40, jamais mis en file 30 → 30, arme SPEED 30 → 30, arme MCQ 20 → 20, appuie `OnBuzzPressed()` 10 → 10, appuie `OnMcqPressed('A')` 10 → 10 ; `PlaySoundUrlTest` — désarme 4 → 4, jamais mis en file 3 → 3, arme SPEED 3 → 3, arme MCQ 2 → 2, appuie `OnBuzzPressed()` 1 → 1, appuie `OnMcqPressed('A')` 1 → 1. Aucun mutant ne tue moins de cas qu'avant (`test_dispatch` entier, inchangé aussi : 42, 41, 30, 20, 12, 10 pour le son système ; 4, 8, 3, 2, 1, 1 pour le jingle).
- **DRY** : la dette « préparation recopiée dans les deux fixtures paramétrées » est soldée (supprimée de DEBTS.md). La dette « deux fixtures pour une même règle » reste (condition de réouverture non atteinte) ; seule sa phrase sur ce qui est partagé est corrigée.

**Écartés** — une fixture unique paramétrée par le message et le mode pour `PlaySystemSoundTest` et `PlaySoundUrlTest` : renommerait les tests cités par la Preuve de US-FW-021 CA-1 (et relève de la dette « deux fixtures pour une même règle ») ; garder une base à mocks simples pour les deux fixtures paramétrées : deux fixtures pour les mêmes membres.

**Fichiers** : `test/test_dispatch/test_dispatch.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) les mutants sont écrits pour la mesure, comme pour #162 : ils représentent les régressions plausibles, pas un code existant ; (2) les nombres de #162 (42, 38, 30, 20, 12, 10 sur `test_dispatch`) diffèrent de ceux de `3ff0e6f` pour « jamais mis en file » (41) : les tests du son au dispatcher ont changé depuis (#163 à #165) et la forme exacte des mutants de #162 n'est pas consignée ; seule la comparaison `3ff0e6f` → tête, mêmes mutants des deux côtés, vaut ici ; (3) tests natifs lancés par un banc g++ hors dépôt (googletest 1.14.0 d'Ubuntu ; `test_dispatch` ne lit pas ArduinoJson), pas par `pio test -e native` (proxy) ; build `esp32` non exécuté ici ; la CI fait foi.

**Condition de réouverture** : un troisième message de lecture, ou une règle de CA-1 qui change (dette « deux fixtures pour une même règle »).

## #167 — docs(specs): cite the current names of the tests in the stories

**Date** : 2026-12-11. **Contexte** : la décision #158 cite `HubMessageDispatcherSoundTest.WithoutAQueueTheJingleHasNoEffect`, renommé par #164 ; #164 (point à challenger 2) l'a déjà tracé, une décision fusionnée ne se réécrit pas. En le vérifiant, les preuves vivantes des US et DEBTS.md gardaient une quinzaine de noms de tests périmés, renommés, scindés ou supprimés par des sessions qui n'avaient pas repris toutes leurs citations. Docs seules : aucun code de production ni test modifié ; aucun CA, aucune règle, aucun statut de CA (le libellé « Implémenté », « Non implémenté »…) n'est modifié.

**Décision** —
- **Périmètre** : un symbole (test, type, méthode) cité **comme preuve** est mis à jour, test ou non : dans une cellule « Preuve », dans une dette de DEBTS.md qui le cite comme preuve, et dans la phrase d'un « Statut » qui cite un test comme preuve (US-FW-015 CA-2, US-FW-016 CA-5 ; le libellé en gras ne change pas). Un symbole cité ailleurs (statut qui décrit l'implémentation, sources, jalon) reste hors périmètre, même périmé : liste au point à challenger (3).
- **Règle** : une preuve vivante cite le nom actuel du test, retrouvé dans `test/` et par `git log -S` jusqu'au commit qui l'a renommé ; une mention explicitement historique (« ex-… », « les anciens … sont remplacés », « réécrits ou supprimés », « supprimée depuis ») reste telle quelle.
- **Noms remplacés** (ancien → actuel, décision qui l'a changé) :
  - US-FW-006 CA-6 : `ConnectionEventHandlerTest.ArmedBuzzerStillAnswersAfterThreeDisconnections` → `…OnceTheAuthSuccessIsReceived` (#67).
  - US-FW-009 CA-7 (#107, zones sous l'en-tête de question) : `TheZonesStartRightUnderAVisibleTopBar` → `TheZonesStartRightUnderTheHeaderOfAVisibleTopBar` ; `TheZonesShareTheHeightUnderAVisibleTopBarInTwoRowsOf210Pixels` → `TheZonesShareTheHeightUnderTheHeaderInTwoRowsOf180Pixels` ; `TheZonesShareTheWidthUnderAVisibleTopBarInTwoColumnsOf400Pixels` → `TheZonesShareTheWidthUnderTheHeaderInTwoColumnsOf400Pixels` ; `ShowingZonesWithoutATopBarAfterOneWithATopBarTakesBackTheFullPanel` → `TheZonesWithoutATopBarStartRightUnderTheHeader` ; la cellule dit que les rangées font désormais 180 px.
  - US-FW-010 CA-4 : `RetainingScreenTest.TheConnectionLostScreenDimsTheWaitingScreenAsItsTwoLinesOfText` → `TheConnectionLostScreenDimsTheRingTheClockTheTitleAndTheSubtitleOfTheAuthSuccessWaitingScreen` et `…ThePlayTriangle…OfTheResumedGameWaitingScreen` (#135).
  - US-FW-012 CA-13 : `ArmingOpeningMessageTest.PresentsItsTextWhenNoQuestionIsArmed` → `PresentsTheRetainedOpeningScreenWhenNoQuestionIsArmed` et `PresentsAnOpeningScreenWithAnEmptyTitleWhenNothingIsRetained` (#114).
  - US-FW-013 : `DisplayStateTest.SpeedQuestionResultWhoseAnswerStartsWithAChoiceLetterShouldStillBeASpeedResult` → `SpeedResultWhoseAnswerStartsWithAChoiceLetterIsStillASpeedResult` (#122) ; CA-4 : `…HighlightedWithoutTheDoubleFrame` → `…HighlightedWithoutTheRedFrame`, `ZoneGridTest.ThePlayerFrameIs4PixelsInsideTheFrameOfTheZone` → `TheRedFrameOfTheWrongAnswerIs6PixelsThickJustInsideTheFrameOfTheZone`, dessin `ZoneGrid::PlayerFrameAt` → `GfxScreen::DrawWrongFrame` sur `ZoneGrid::WrongFrameAt` (#130) ; CA-5 : `RetainedZonesWiringTest.…WithTheDoubleFrameOnTheWrongAnswer` → `…WithTheRedFrameOnTheWrongAnswer` (#130) ; CA-6 : `ATextScreenBetweenTheZonesAndTheResultDoesNotForgetTheZones` → `TheTimeUpScreenBetweenTheZonesAndTheResultDoesNotForgetTheZones` (#132).
  - US-FW-014 CA-2 : `DisplayStateTest.SpeedQuestionResultThatIsCorrectShouldDisplayValideOnScreen` → `SpeedResultThatIsCorrectShowsValideAndItsPointsInTheBanner` (#122) ; `…ThatIsNotCorrectShouldDisplayRateOnScreen` → `…WhenTheBuzzerBuzzed` (#106) → `SpeedResultThatIsNotCorrectShowsRateInTheBannerWhenTheBuzzerBuzzed` (#122). Ce qu'ils figent est dit au réel : le bandeau du résultat (US-FW-013), pas la réaction.
  - US-FW-015 CA-7 : `LcdRendererTest.AuthSuccessMessageShowsConnecteOnScreen` → `AuthSuccessMessageShowsTheWaitForTheGameMasterOnScreen` (#81).
  - US-FW-016 CA-5 (phrase explicative du statut, libellé inchangé) : `MessageWithFixedTextTest.ShowsItsFixedTextOnScreen` cas `buzz_accepted` (retiré par #116) et `DisplayStateTest.SpeedQuestionResultThatIsCorrectShouldDisplayValideOnScreen` (#122) disaient « À toi ! » et « Validé » en texte plein écran ; « À toi ! » est un bandeau d'état fixe (`StatusBannerPresenterTest.YourTurnPresentsTheBannerWithTheRetainedTitleAndTheAnswerAloudFooter`) ; pour « Validé », `DisplayStateTest.SpeedResultThatIsCorrectShowsValideAndItsPointsInTheBanner` ne fige que le texte « Validé · +10 pts », pas son dessin : la phrase ne dit que cela.
  - US-FW-022 CA-1 (écran D6) : les six variantes de `ScreenModel` citées (`HighlightedZoneScreen`, `BannerScreen`, `ChosenZoneScreen` n'existent plus) → les dix-sept actuelles, et les sept méthodes publiques actuelles de `ScreenPresenter`.
  - DEBTS.md « Texte : preuves manquantes » : `TextLayoutPinnedFindingTest` (préfixe « A : », 40 `¼` débordant de 10 et 40 px) → `ChoiceCardLayoutPinnedFindingTest.FortyEmDashesOverflowEvenWithTheSmallestBadge` (#131) ; le constat est réécrit selon ce que ce test fige (40 `—` débordent de 40 px même avec la pastille de 40 px ; 40 `¼` tiennent avec une pastille de 48 px). « Règle « buzzer armé : `question_media` ignoré » » : `HubMessageDispatcher::IsSoundOfAQuestionToPlay` → `IsUrlToPlay` (#158).
- **Preuve perdue** : `DimmedScreenGeometryTest`, cité par US-FW-012 CA-5 et US-FW-015 CA-2 depuis #116, n'a jamais existé dans `test/` (`git log -S` ne le trouve que dans les docs) ; `DimmedScreenEqualityTest` prouve l'égalité des modèles, pas la géométrie. Les deux cellules le disent ; dette nommée « Coupure d'un écran de rapidité : zone du titre atténuée sans test ». Aucun test écrit.
- **Contrôle** : un script hors dépôt relève chaque identifiant CamelCase en backticks de `docs/specs/*.md` et DEBTS.md absent de `test/`, `lib/`, `src/` et `scripts/`, et chaque `Suite.Test` absent des `TEST`/`TEST_F`/`TEST_P` ; les mentions historiques et noms non-tests légitimes sont déclarés un par un avec leur raison. `main` à `3c04bd5` : 28 absents non déclarés ; tête : 0.

**Écartés** — rectifier #158 par une nouvelle entrée : redondant avec #164 point 2 ; ajouter « ex-… » à chaque nom remplacé : cette entrée porte la table, les cellules restent courtes ; corriger les symboles périmés cités hors preuve (point à challenger 3) : hors du périmètre ci-dessus, et un statut ne change pas dans cette session.

**Fichiers** : `docs/specs/US-FW-006-se-reconnecter-ou-etre-elimine.md`, `US-FW-009-bandeau-du-haut.md`, `US-FW-010-ecrans-dinit-et-dattente.md`, `US-FW-012-question-de-rapidite-a-lecran.md`, `US-FW-013-resultat-dune-question.md`, `US-FW-014-reactions-du-personnage.md`, `US-FW-015-coupure-elimination-et-refus-a-lecran.md`, `US-FW-016-animer-lecran.md`, `US-FW-022-parametrage-par-nfc-ou-qr-code.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) US-FW-016 CA-5 : la phrase qui explique « Implémenté en partie » est réécrite selon ce que prouvent les tests (« À toi ! » bandeau fixe ; « Validé » : texte seul, dessin non testé), le libellé ne change pas ; (2) US-FW-009 CA-7 : le Statut dit encore 400 × 210 px par zone (380 × 190 utiles), la Preuve dit deux rangées de 180 px (#107) ; statut non touché, écart nommé en dette « US-FW-009 CA-7 : statut à 210 px, preuve à 180 px » ; (3) restent hors périmètre, non modifiés, parce qu'ils ne sont pas cités comme preuve : `GfxScreen::HighlightZone` dans le statut de US-FW-016 CA-8 et dans `JALON-rendu-cible-de-la-partie.md` ; `src/ObservableWebSocketsClient.h` dans les sources de US-FW-006 ; `GfxScreen::lastZoneTexts`, qui n'existe plus, dans DEBTS.md « Deux instances de `DisplayState` », US-FW-011 et US-FW-013 (constats reportés) ; DEBTS.md « Écran de rapidité : preuves manquantes », qui dit le titre de 121 caractères non testé alors que `TitleZoneTest.ATitleOf121CharactersStaysAt48Pixels` existe ; le statut de US-FW-014 CA-2, « Non implémenté : l'état « a buzzé » n'existe pas », alors que cet état existe depuis #106 et que `DisplayStateTest.TheVerdictOf…` l'utilise ; (4) le script ne vérifie pas les cas d'un test paramétré cités en texte (« cas `buzz_accepted` » n'a été trouvé qu'à la lecture) ; (5) numéro #167 pris à la suite de #166 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : une session renomme, scinde ou supprime un test cité par une US ou par DEBTS.md sans reprendre la citation, ou le script de contrôle relève un nouvel absent.

## #168 — refactor(rendering): keep the dimmed speed title where the live title was

**Date** : 2026-12-11. **Contexte** : dette « Coupure d'un écran de rapidité : zone du titre atténuée sans test » (décision #167, « Preuve perdue » : `DimmedScreenGeometryTest`, cité depuis #116, n'avait jamais existé). `GfxScreen::DrawDimmed` calculait le haut du contenu atténué (`topBarHeight + lostBannerHeight`, ce dernier alias de l'adaptateur sur `HeaderBand::Height`) : aucun test natif ne voyait cette ordonnée (`src/` n'est pas compilé en natif, décision #92). Périmètre accordé par Olivier. Comportement observable inchangé (mêmes valeurs : bandeau rouge de 60 px, contenu atténué à y 120) ; aucun CA, aucune règle n'est modifié.

**Décision** —
- **Le modèle porte la géométrie de la coupure** : `ConnectionLostScreen::BannerHeight` (`HeaderBand::Height`, le bandeau rouge qui prend la place de l'en-tête) et `ConnectionLostScreen::DimmedTop` (`TopBar::Height + BannerHeight`, y 120 : le haut du contenu atténué) dans `lib/rendering/ScreenModel.h`, qui inclut désormais `TopBar.h`. Les deux constantes sont sur `ConnectionLostScreen` et non sur `DimmedScreen` : le bandeau rouge appartient à l'écran de coupure, et `DimmedScreen`, déclaré avant `ConnectionLostScreen` (qu'il compose), ne pourrait pas lire sa hauteur.
- **L'adaptateur lit le modèle** : `GfxScreen::DrawDimmed` part de `ConnectionLostScreen::DimmedTop` pour **tous** les contenus atténués qui partaient de `top` (zones, « Trop tard », texte plein écran, titre de rapidité, réponse SPEED), pas seulement le titre : une seule règle, « le contenu atténué commence sous le bandeau rouge ». `DrawLostBanner` lit `ConnectionLostScreen::BannerHeight` ; l'alias `GfxScreen::lostBannerHeight` est supprimé. Les contenus qui ne partaient pas de `top` (podium, classement, D3 et D4, D5) sont inchangés.
- **Test** : `test_screen_presenter` : `DimmedScreenGeometryTest.TheDimmedTitleZoneRunsFromY120ToY400LikeTheLiveTitleZone` : le haut de la zone atténuée vaut 120 et son bas 400 (littéraux de US-FW-015 CA-2), égaux au haut et au bas de la zone du titre de l'écran d'ouverture (`TopBar::Height + SpeedOpeningScreen::HeaderHeight`, la formule de `ShowSpeedOpening`). Rouge par une erreur de compilation (`DimmedTop` absent), puis vert. Mutants tués à la main (production restaurée) : `BannerHeight` + 1, `DimmedTop` sans `TopBar::Height`, `DimmedScreen::TitleZoneHeight` + 1.
- **Preuves** : US-FW-012 CA-5 et US-FW-015 CA-2 citent le test ; la dette est soldée (supprimée de DEBTS.md).
- **US-FW-014 CA-2 (reste de #167, point à challenger 3)** : le statut de CA-2 et la ligne Statut disaient que l'état « a buzzé » n'existait pas ; il existe depuis #106 (`lib/rendering/BuzzedState.h`, posé par `ScreenLocalFeedback`, passé par `LcdRenderer` à `ScreenPresenter` pour un `question_result` SPEED). Les deux mentions disent le réel ; la réaction reste **non implémentée** (libellés inchangés). Les autres restes de #167 ne sont pas touchés.

**Écartés** — `DimmedScreen::TitleZoneTop` (la constante proposée en exemple) : `DimmedScreen` ne voit pas la hauteur du bandeau rouge, il faudrait la répéter (`HeaderBand::Height`) et un mutant sur le bandeau ne déplacerait plus le titre ; ne faire lire la source qu'au titre : deux règles pour un même haut dans `DrawDimmed` ; garder l'alias `lostBannerHeight` : un nom de plus pour la même valeur, lu en deux lignes ; affirmer `DimmedScreen::TitleZoneHeight == SpeedOpeningScreen::TitleZoneHeight` : alias tautologique (#116 en a retiré deux), la hauteur est tenue par le bas à y 400 ; comparer aussi au haut de `StatusBannerScreen` : même formule par alias (`BannerHeight` = `HeaderBand::Height`), déjà couverte par `StatusBannerGeometryTest` pour la bande.

**Fichiers** : `lib/rendering/ScreenModel.h`, `src/GfxScreen.h`, `test/test_screen_presenter/test_screen_presenter.cpp`, `docs/specs/US-FW-012-question-de-rapidite-a-lecran.md`, `US-FW-014-reactions-du-personnage.md`, `US-FW-015-coupure-elimination-et-refus-a-lecran.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le test lit `ConnectionLostScreen::DimmedTop`, que `GfxScreen` lit aussi, mais `GfxScreen` lui-même reste hors des tests natifs : un adaptateur qui cesserait de lire la constante ne ferait rougir aucun test (frontière de #92) ; (2) le dessin n'est pas constaté sur la dalle ; (3) tests natifs lancés par un banc g++ 13 hors dépôt (googletest 1.17, ArduinoJson 7.4.3), pas par `pio test -e native` (registre injoignable) ; build `esp32` non exécuté ici : la CI fait foi ; (4) numéro #168 pris à la suite de #167 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : la zone du titre d'un écran de rapidité ou la hauteur du bandeau rouge change, ou `GfxScreen` devient compilable en natif.

## #169 — refactor(rendering): keep the dimmed speed answer where the live answer was

**Date** : 2026-12-11. **Contexte** : dette « Réponse SPEED atténuée : position liée à la hauteur du bandeau rouge, réponse vide ». `GfxScreen::ShowSpeedResult` plaçait la réponse vivante à `bannerTop + BannerHeight + LabelHeight` et `GfxScreen::DrawDimmed` la réponse atténuée à `ConnectionLostScreen::DimmedTop + LabelHeight` : deux calculs qui ne tombaient tous deux sur y 180 que parce que le bandeau rouge et le bandeau d'état font 60 px, dans un adaptateur hors des tests natifs (décision #92). Périmètre accordé par Olivier : la partie « position » seulement. Comportement observable inchangé (réponse à y 180, dans 800 × 300 px, avant et après) ; aucun CA, aucune règle n'est modifié.

**Décision** —
- **Le modèle porte le haut de la zone de la réponse** : `SpeedResultScreen::AnswerTop` (`TopBar::Height + BannerHeight + LabelHeight`, y 180) dans `lib/rendering/ScreenModel.h`. Sur `SpeedResultScreen` et non sur `ConnectionLostScreen` : la zone est celle de l'écran vivant (US-FW-013 CA-11), que la coupure garde (US-FW-015 CA-2, décision #118 Q2) ; c'est le bandeau d'état, pas le bandeau rouge, qui la place.
- **L'adaptateur lit le modèle aux deux endroits** : `ShowSpeedResult` et la branche `answer` de `DrawDimmed` dessinent la réponse à `SpeedResultScreen::AnswerTop`, sur le reste de la dalle (`lcd.height() - AnswerTop`). La variable locale `answerTop` de `ShowSpeedResult` est supprimée ; le libellé reste placé depuis `bannerTop`.
- **Test** : `test_screen_presenter` : `DimmedScreenGeometryTest.TheDimmedAnswerZoneStartsAtY180LikeTheLiveAnswerZoneUnderTheRedBanner` : `AnswerTop` vaut 180 (littéral de US-FW-013 CA-11 : bandeau du haut, bandeau d'état et libellé de 60 px chacun), égal à la somme des trois bandes de l'écran vivant, et n'est pas au-dessus du bas du bandeau rouge (`>= ConnectionLostScreen::DimmedTop`). Rouge par une erreur de compilation (`AnswerTop` absent, comme #168), puis vert. Mutants tués à la main (production restaurée) : `AnswerTop` sans `TopBar::Height`, `AnswerTop` + 1, `LabelHeight` + 1, `DimmedTop` + 61 (le bandeau rouge sous le haut de la réponse : l'inégalité mord).
- **Preuves** : US-FW-013 CA-11 et US-FW-015 CA-2 citent le test. La dette est réécrite : seule reste « Réponse SPEED vide : rien n'est atténué à la coupure » (hors périmètre).

**Écartés** — garder le calcul relatif à `bannerTop` dans `ShowSpeedResult` : le vivant et l'atténué resteraient deux calculs ; dériver la position atténuée de la hauteur du bandeau d'état (le « pas séparé » de la dette) : un troisième calcul de la même ordonnée, alors qu'une constante du modèle suffit ; nommer la constante sur `DimmedScreen` : `DimmedScreen` n'est pas le propriétaire de la zone, il la reprend ; affirmer aussi la hauteur (300 px) : la hauteur de la dalle n'est pas dans le modèle, elle vient de `lcd.height()`.

**Fichiers** : `lib/rendering/ScreenModel.h`, `src/GfxScreen.h`, `test/test_screen_presenter/test_screen_presenter.cpp`, `docs/specs/US-FW-013-resultat-dune-question.md`, `US-FW-015-coupure-elimination-et-refus-a-lecran.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `ShowSpeedResult` lit désormais une ordonnée absolue (`AnswerTop` compte le bandeau du haut) alors que le bandeau d'état et le libellé partent de `bannerTop`, qui vaut 0 sans bandeau du haut : sans bandeau, la réponse resterait à y 180 avec un vide de 60 px sous le libellé. Ce cas n'est plus produit (`TopBar::Hidden()` n'a plus de producteur, US-FW-009 CA-3) ; nommé en dette dans `DEBTS.md` (« `ShowSpeedResult` : deux façons de placer ses bandes ») ; (2) comme pour #168, `GfxScreen` reste hors des tests natifs : un adaptateur qui cesserait de lire `AnswerTop` ne ferait rougir aucun test ; (3) dessin non constaté sur la dalle ; tests natifs lancés par un banc g++ hors dépôt (googletest 1.17, ArduinoJson 7.4.3), pas par `pio test -e native` (registre injoignable) ; build `esp32` non exécuté ici : la CI fait foi ; (4) numéro #169 pris à la suite de #168 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : la hauteur du bandeau d'état, du libellé ou du bandeau du haut change, un écran sans bandeau du haut réapparaît, ou `GfxScreen` devient compilable en natif.

## #170 — refactor(rendering): derive the top of the podium band

**Date** : 2026-12-11. **Contexte** : dette « `PodiumLayout::BandTop = 124` : 60 + 60 + 4 écrit en dur » (nommée par la décision #117, dont la condition de réouverture dit : « `BandTop` à dériver de `TopBar::Height` et `HeaderBand::Height` »). `PodiumLayout::BandTop` valait 124 écrit à la main : la somme du bandeau du haut (60 px), de l'en-tête (60 px) et d'un écart de 4 px qu'aucun nom ne portait ; si l'une des deux bandes changeait de hauteur, la bande du podium ne suivait pas. Le texte de la dette disait « 2 × `HeaderBand::Height` » : faux, il n'y a qu'un en-tête (`TopBar::Height` + `HeaderBand::Height`). Périmètre accordé par Olivier : le podium seul. Comportement observable inchangé (bande de y 124 à y 380, US-FW-018 géométrie et CA-9) ; aucun CA, aucune règle n'est modifié.

**Décision** —
- **L'écart est nommé** : `PodiumLayout::HeaderGap = 4`, l'écart entre le bas de l'en-tête (y 120) et le haut de la bande (y 124), tel que la géométrie de US-FW-018 le donne (la spec ne dit pas pourquoi : le commentaire ne l'invente pas). Sur `PodiumLayout` et non sur `HeaderBand` : c'est la bande du podium qui s'écarte de l'en-tête, le classement intermédiaire s'en écarte de 8 px.
- **`BandTop` est dérivé** : `TopBar::Height + HeaderBand::Height + HeaderGap` (y 124) ; `PodiumLayout.h` inclut `TopBar.h`. `GfxScreen` ne lit pas `BandTop` (l'en-tête est dessiné depuis `HeaderBand::Height`, alias `podiumHeaderHeight`, les colonnes depuis `BandBottom`) : inchangé.
- **Test** : `test_podium_layout` : `PodiumBandGeometryTest.TheBandStartsAtY124FourPixelsBelowTheHeaderThatEndsAtY120` : le bas de l'en-tête vaut 120, `BandTop` 124, `HeaderGap` 4 : trois littéraux de la spec. Le bas de l'en-tête est calculé dans le test (`TopBar::Height + HeaderBand::Height`) ; l'assertion qui en retranchait `BandTop` pour retrouver 4 a été supprimée en revue : elle recopiait une partie de la formule de production et découlait de 120 et 124. Rouge par une erreur de compilation (`HeaderGap` absent, comme #168 et #169), vert par la seule constante nommée (`BandTop` encore à 124), puis le `refactor:` dérive `BandTop`. Mutants tués à la main (production restaurée) : `BandTop` sans `TopBar::Height`, sans `HeaderBand::Height`, sans `HeaderGap`, `HeaderGap` = 5, `BandTop` + 1. Trois mutants survivent, inhérents à un refactor puisque le bandeau du haut et l'en-tête font tous deux 60 px : `BandTop = 124` écrit en dur, `BandTop = 2 * HeaderBand::Height + HeaderGap`, `BandTop = TopBar::Height + HeaderBand::Height + 4` ; la dérivation n'est tenue que par la lecture de `PodiumLayout.h`.
- **Preuves** : US-FW-018 CA-9 cite le test. La dette est soldée (supprimée de `DEBTS.md`). Le même défaut sur `RankingLayout::BandTop = 128` (60 + 60 + 8) est nommé en dette, hors périmètre (choix d'Olivier).

**Écartés** — `HeaderBand::Gap` ou une constante partagée avec le classement : deux écarts différents (4 et 8 px), la fusion serait fausse ; dériver aussi `RankingLayout::BandTop` : hors périmètre, nommé en dette ; asserter `BandTop == TopBar::Height + HeaderBand::Height + HeaderGap` : recopie de la formule de production (remarque de revue de #223) ; nommer l'écart `BandMargin` ou `TopGap` : « Header » dit de quoi la bande s'écarte.

**Fichiers** : `lib/rendering/PodiumLayout.h`, `test/test_podium_layout/test_podium_layout.cpp`, `docs/specs/US-FW-018-classement-final-et-fin-de-partie.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le nom `HeaderGap` (choix de session, non dicté par la spec) ; (2) l'assertion `HeaderGap == 4` est proche de la constante qu'elle lit : elle nomme le 4 sans prouver que `BandTop` l'utilise ; aucun test ne tient la dérivation (les trois mutants survivants ci-dessus), seule la lecture de `PodiumLayout.h` la garantit ; (3) `GfxScreen` reste hors des tests natifs et ne lit pas `BandTop` : la bande dessinée n'est tenue que par `BandBottom` et les hauteurs de colonnes (`TheTallestColumnStaysInsideTheBandOfThePodium` lit `BandTop`) ; (4) tests natifs lancés par un banc g++ hors dépôt (googletest 1.17, ArduinoJson 7.4.3), pas par `pio test -e native` (registre injoignable) ; build `esp32` non exécuté ici : la CI fait foi ; (5) numéro #170 pris à la suite de #169 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : la bande du podium, l'en-tête ou le bandeau du haut change de hauteur, ou l'écart sous l'en-tête change dans la spec.


## #171 — refactor(rendering): derive the top of the ranking band

**Date** : 2026-12-11. **Contexte** : dette « `RankingLayout::BandTop = 128` : 60 + 60 + 8 écrit en dur » (nommée par #170). La première ligne du classement intermédiaire commence à y 128 (US-FW-017, géométrie : « sous le bandeau du haut (60 px) et l'en-tête (60 px), à partir de y 128 ») : la somme du bandeau du haut, de l'en-tête et d'un écart de 8 px qu'aucun nom ne portait. Le podium (#170) refaisait déjà la somme `TopBar::Height + HeaderBand::Height` de son côté. Périmètre retenu par Olivier (option A) : nommer une seule fois le bas de l'en-tête, le faire lire au podium et au classement, sans toucher les autres sites. Comportement observable inchangé (podium y 124, classement y 128) ; aucun CA, aucune règle n'est modifié.

**Décision** —
- **Le bas de l'en-tête est nommé une fois** : `HeaderBand::Bottom = TopBar::Height + Height` (y 120), dans `ScreenModel.h`, à côté de la hauteur de la bande qu'il termine. `ScreenModel.h` inclut déjà `TopBar.h` (qui n'inclut rien du rendu) : aucune inclusion nouvelle, aucun cycle.
- **L'écart du classement est nommé** : `RankingLayout::HeaderGap = 8`, **déduit** (128 − 120) : US-FW-017 ne donne que la bande « à partir de y 128 », pas l'écart (de même, les 4 px du podium se déduisent des ordonnées y 120 et y 124 écrites par US-FW-018) ; propre au classement comme `PodiumLayout::HeaderGap = 4` l'est au podium (deux écarts différents : pas de constante commune, #170).
- **Les deux bandes en dérivent** : `RankingLayout::BandTop = HeaderBand::Bottom + HeaderGap` (y 128) et `PodiumLayout::BandTop = HeaderBand::Bottom + HeaderGap` (y 124). L'inclusion de `TopBar.h` ajoutée par #170 à `PodiumLayout.h` et à son test est retirée (`ScreenModel.h` l'apporte).
- **Tests** : `test_ranking_layout` : `RankingBandGeometryTest.TheBandStartsAtY128EightPixelsBelowTheHeaderThatEndsAtY120` : `HeaderBand::Bottom` vaut 120, `BandTop` 128, `HeaderGap` 8 : trois littéraux de la spec. `PodiumBandGeometryTest.TheBandStartsAtY124FourPixelsBelowTheHeaderThatEndsAtY120` (nom inchangé) asserte désormais 120 sur `HeaderBand::Bottom` au lieu de recalculer `TopBar::Height + HeaderBand::Height` dans le test (recopie de la formule de production). Rouge par une erreur de compilation (`HeaderBand::Bottom` et `RankingLayout::HeaderGap` absents), vert par les deux constantes écrites en dur (120 et 8), puis trois `refactor:` : dériver `Bottom`, dériver la bande du classement, faire lire `Bottom` au podium.
- **Mutants** (rejoués à la main, production restaurée) — tués : `Bottom` sans `TopBar::Height`, sans `Height`, `Bottom` ± 1 (par les deux tests de bande et les lignes du classement) ; pour chaque bande : `BandTop` sans `HeaderGap`, avec `HeaderBand::Height` ou `TopBar::Height` à la place de `Bottom`, `BandTop` ± 1, l'écart de l'autre bande (classement à `Bottom + 4`, podium à `Bottom + 8`), `HeaderGap` 9, 7 et 4 (classement), 5 et 3 (podium). Survivants, qu'aucun test sur valeurs ne peut tuer : (a) **au bas de l'en-tête, les mutants équivalents dus aux deux bandes de 60 px** : `Bottom = 2 * Height`, `Bottom = 2 * TopBar::Height` (nommés dans le commentaire de `HeaderBand`) ; (b) **le littéral réécrit** : `Bottom = 120`, `BandTop = 128`, `BandTop = 124`, `BandTop = HeaderBand::Bottom + 8` (classement), `BandTop = HeaderBand::Bottom + 4` (podium) : la dérivation n'est tenue que par la lecture des en-têtes.
- **Preuves** : US-FW-017 CA-9 cite le nouveau test, et son statut dit que la bande est tenue en natif, le dessin restant non testé (US-FW-018 CA-9 de même pour la bande du podium) ; la citation de US-FW-018 CA-9 dit que `BandTop` dérive de `HeaderBand::Bottom`. La dette du classement est soldée (supprimée de `DEBTS.md`). Les autres sommes « bandeau du haut + bande de 60 px » (`ConnectionLostScreen::DimmedTop`, `SpeedResultScreen::AnswerTop`, `TappableZonesScreen`, `GfxScreen`, `test_screen_presenter`) sont hors périmètre : nommées en dette « Bas de l'en-tête (y 120) recalculé hors de `HeaderBand::Bottom` ».

**Écartés** — une constante libre (`ScreenGeometry::HeaderBottom`, ou sur `TopBar`) : `TopBar` ignore l'en-tête et `HeaderBand` est déjà le point unique de la bande de 60 px ; une constante commune aux deux écarts : 4 et 8 px, la fusion serait fausse ; asserter `BandTop == HeaderBand::Bottom + HeaderGap` : recopie de la formule de production (revue de #223 et #224) ; faire lire `Bottom` à `ConnectionLostScreen::DimmedTop` dans la même PR : hors du périmètre retenu, nommé en dette.

**Fichiers** : `lib/rendering/ScreenModel.h`, `lib/rendering/RankingLayout.h`, `lib/rendering/PodiumLayout.h`, `test/test_ranking_layout/test_ranking_layout.cpp`, `test/test_podium_layout/test_podium_layout.cpp`, `docs/specs/US-FW-017-classement-intermediaire.md`, `docs/specs/US-FW-018-classement-final-et-fin-de-partie.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le nom `HeaderBand::Bottom` et sa place dans `HeaderBand` (une ordonnée absolue dans une struct qui ne portait qu'une hauteur) ; (2) `RankingLayout::HeaderGap`, même nom que celui du podium, sur une autre classe ; (3) les survivants (a) et (b) : la dérivation n'est garantie que par la lecture ; (4) tests natifs lancés par un banc g++ 13 hors dépôt (googletest 1.17.0, ArduinoJson 7.4.3), pas par `pio test -e native` (registre injoignable) ; build `esp32` non exécuté : la CI fait foi ; (5) numéro #171 pris à la suite de #170 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : l'en-tête ou le bandeau du haut change de hauteur, ou un écart sous l'en-tête change dans la spec.

## #172 — refactor(rendering): read the bottom of the header in the dimmed zones

**Contexte** — Suite de #171. `ConnectionLostScreen::DimmedTop` (y 120) et `SpeedResultScreen::AnswerTop` (y 180) refaisaient la somme bandeau du haut + bande de 60 px. Rendu inchangé : pas de smoke.

**Décision** (choix d'Olivier, option A, périmètre « bandeau toujours visible ») — `DimmedTop = HeaderBand::Bottom` ; `AnswerTop = HeaderBand::Bottom + LabelHeight`. Aucun test ajouté : un test `HeaderBand::Bottom == DimmedTop` recopierait la formule de production (revue de la PR : redondant, il ne tue aucun mutant que les tests à littéraux 120, 180, 400 laissent vivre). Il avait été commité `spec:` puis retiré dans la même PR.

**Écartés** — `TappableZonesScreen` et `GfxScreen` : bandeau du haut facultatif (0 ou 60 px), `HeaderBand::Bottom` ne vaut que bandeau visible (option B, session propre) ; réécrire `liveTitleTop` et `liveAnswerTop` de `test_screen_presenter` : ils servent de formule indépendante de l'écran vivant, `HeaderBand::Bottom` les rendrait tautologiques. Écart au périmètre A tel que présenté (« + leurs 2 tests »), signalé en revue.

**Fichiers** : `lib/rendering/ScreenModel.h`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) les deux tests laissés tels quels ; (2) la mutation `Bottom + 1` est tuée par les assertions littérales (120, 180, 400) ; la dérivation elle-même n'est garantie que par la lecture, comme #171 ; (3) tests natifs lancés par un banc g++ hors dépôt, pas par `pio test` ; build `esp32` non exécuté : la CI fait foi.

**Condition de réouverture** : l'en-tête ou le bandeau du haut change de hauteur.

## #173 — refactor(rendering): remove the hidden top bar

**Contexte** — Suite de #172 et de la décision #73 (bandeau du haut visible sur chaque écran : US-FW-009 CA-3 et CA-7). `TopBar::Hidden()` n'avait aucun producteur dans le code de production ; le champ `visible` et ses branches dans `TappableZonesScreen` et `GfxScreen` ne servaient que lui. Rendu inchangé : pas de smoke.

**Décision** (choix d'Olivier) — `TopBar` n'a plus de `visible` ni de `Hidden()` ; `TappableZonesScreen::areaTop = HeaderBand::Bottom` ; `GfxScreen` dessine toujours le bandeau (`ClearAndDrawTopBar` rend toujours 60), lit `HeaderBand::Bottom` sous l'en-tête (`ShowTimeUp`, `ShowBuzzSent`) et place le libellé de `ShowSpeedResult` à `AnswerTop - LabelHeight` : les trois bandes du résultat viennent du modèle. Les tests qui construisaient `Hidden()` prennent `TopBar::ForPlayer("")` ; deux tests qui ne prouvaient que `Hidden()` sont supprimés. Les littéraux 119/120 de `test_tappable_zones` prouvent que les zones commencent à y 120.

**Écartés** — réécrire `liveTitleTop` et `liveAnswerTop` de `test_screen_presenter` (formule indépendante, voir #172) ; un test `areaTop == HeaderBand::Bottom` (recopie de la formule).

**Dette restante** — le y 120 reste calculé par une autre formule dans `GfxScreen::ShowZonesUnderHeader` et `ShowSpeedOpening`, et dans `test_screen_presenter` (laissé exprès) : entrée « Bas de l'en-tête (y 120) calculé par une autre formule » de `DEBTS.md`. Les dettes du bandeau caché et du libellé de `ShowSpeedResult` sont soldées, pas celle-ci.

**Fichiers** : `lib/rendering/TopBar.h`, `lib/rendering/TappableZonesScreen.h`, `src/GfxScreen.h`, tests, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `src/GfxScreen.h` ne compile pas en natif : relu ligne à ligne, build `esp32` non exécuté, la CI fait foi ; (2) tests natifs lancés par un banc g++ hors dépôt, pas par `pio test`.

**Condition de réouverture** : un bandeau du haut facultatif redevient un besoin du CDC.

## #174 — refactor(rendering): read the bottom of the header in the zones drawing

**Contexte** — Suite de #172 et #173. `GfxScreen::ShowZonesUnderHeader` (`areaTop`) et `ShowSpeedOpening` (`titleTop`) calculaient encore le y 120 par `headerTop + …HeaderHeight`. Rendu inchangé (`ClearAndDrawTopBar` rend toujours 60) : pas de smoke.

**Décision** (choix d'Olivier, option A : deux sites, tests gardés) — les deux sites lisent `HeaderBand::Bottom`. `headerTop` reste utilisé pour dessiner l'en-tête. Dette « Bas de l'en-tête (y 120) calculé par une autre formule » retirée de `DEBTS.md`.

**Écartés** — un `static_assert` dans `lib/` (tautologique) ; réécrire `liveTitleTop` et `liveAnswerTop` de `test_screen_presenter` (formule indépendante, voir #172), laissés tels quels.

**Fichiers** : `src/GfxScreen.h`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `src/GfxScreen.h` ne compile pas en natif et n'a pas de test : aucun rouge possible, preuve par relecture et par la CI `esp32` ; (2) les deux tests de `test_screen_presenter` restent la seule garde du y 120 vivant, indépendante de `HeaderBand::Bottom`.

**Condition de réouverture** : l'en-tête ou le bandeau du haut change de hauteur.


## #175 — chore(ci): guard the Sonar exclusions

**Date** : 2026-12-12. **Contexte** : `sonar-project.properties` porte deux exclusions (`sonar.coverage.exclusions=src/**`, décision #105 ; `sonar.cpd.exclusions=src/fonts/**`, décision #156) et la dette « Garde Sonar : exclusions non gardées » constatait que rien n'empêchait une exclusion de plus ni un `NOSONAR` (le hub a `src/sonar-guard.test.ts`). Constat : aucun `NOSONAR`, quelle que soit la casse, dans `lib/`, `src/` (tables `src/fonts/` comprises) ni `test/` ; la condition de réouverture (« un script de garde en CI jugé assez simple ») est atteinte.

**Décision** (choix d'Olivier : script Python, pas de test gTest) —
- **C1, script** : `scripts/check-sonar-guard.py` lit le dépôt (chemins en paramètres `--properties` et `--scan`, par défaut ceux du dépôt), sort 1 en listant sur stderr un `fichier:ligne: message` par faute, 0 sinon.
- **C2, exclusions** : seules `sonar.coverage.exclusions=src/**` et `sonar.cpd.exclusions=src/fonts/**` passent ; une autre valeur pour ces clés est refusée, ainsi que toute clé dont le nom contient `exclusion`, `sonar.issue.ignore` ou `sonar.issue.enforce`. Les commentaires (`#`, `!`) sont ignorés.
- **C3, NOSONAR** : refusé dans tout fichier de `lib/`, `src/` et `test/`, casse indifférente.
- **C4, tests** : `scripts/test_check_sonar_guard.py` (`unittest`, fichiers temporaires, aucune dépendance), dans la convention de `test_generate_*.py`.
- **C5, CI** : étape « Guard the Sonar exclusions » du job `native-tests`, avant l'analyse Sonar, qui lance le script sur le dépôt. Les tests du script ne sont pas lancés : la CI ne lance aucun test Python (comme `test_generate_*.py`, décision #145), y ajouter ce lot est une autre session.

**Écartés** — un test gTest ou un `grep` en CI (le premier ne lit pas les fichiers du dépôt ; le second ne fige pas les valeurs ni ne cite proprement la ligne) ; un analyseur complet du format `.properties` Java (continuations de ligne, séparateurs `:` et espace : toute clé ou valeur écartée du motif exact est de toute façon refusée) ; scanner aussi `scripts/`, `docs/` et `ci.yml` (hors cible, voir la dette) ; ajouter les tests Python à la CI.

**Conséquences** — Aucun comportement du buzzer ne change : pas de smoke test. Mutants tués à la main (16 mutants, 15 tués) ; le seizième (ne plus sauter les lignes vides) était équivalent et son code a été retiré. `DEBTS.md` : la dette « Garde Sonar : exclusions non gardées » est réécrite en « exclusions hors de `sonar-project.properties` non vues » (arguments `-D` du scanner, réglages de l'interface, tests du script hors CI) ; elle nomme aussi les contournements que le script laisse passer (`sonar.inclusions`, `sonar.test.inclusions`, `sonar.sources` / `sonar.tests`, `sonar.skip`).

**Fichiers** : `scripts/check-sonar-guard.py`, `scripts/test_check_sonar_guard.py`, `.github/workflows/ci.yml`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le motif « nom de clé contenant `exclusion` » est large exprès : un futur réglage légitime dont le nom contient ce mot sera refusé tant qu'on ne l'ajoute pas à la liste admise ; (2) les tests du script ne tournent pas en CI ; (3) l'étape CI a tourné sur GitHub, CI verte sur c6fbee6 (l'analyse Sonar elle-même reste informative, décision #95) ; (4) le numéro #175 est à renuméroter si une autre PR l'a pris ; (5) le refus par fragment « exclusion » et non par liste blanche laisse passer `sonar.inclusions`, `sonar.test.inclusions`, une modification de `sonar.sources` / `sonar.tests` et `sonar.skip` ; une clé coupée par `\` est citée tronquée, et aucun test ne prouve les séparateurs `:`/espace ni la continuation `\`.

**Condition de réouverture** : une exclusion admise de plus, un `-Dsonar.*` ou un réglage d'interface qui exclut du code, un des contournements ci-dessus (`sonar.inclusions`, `sonar.test.inclusions`, `sonar.sources` / `sonar.tests`, `sonar.skip`) qui sert en pratique ou le passage à une liste blanche de clés, ou la CI qui lance les tests Python des scripts.

## #176 — chore(ci): run the font generator tests

**Date** : 2026-12-12. **Contexte** : depuis la décision #145 et `chore(ci): run the Python script tests`, la CI lance `unittest discover` sur `scripts/`, mais les 6 tests de `scripts/test_generate_vlw_font.py` restaient ignorés (`skipUnless(OSWALD_TTF)`) : la police n'est pas versionnée. Un `unittest` qui ignore reste vert.

**Décision** (périmètre validé par Olivier) —
- **C1, police** : l'étape « Download the Oswald font » télécharge `Oswald-Regular.ttf` depuis `raw.githubusercontent.com/googlefonts/OswaldFont` au commit `89795261ac9eeb9aa8cd99f43982c4e4b0e53261` (celui de `src/fonts/README.md`), vérifie le SHA-256 `0d9980da...b826` (`sha256sum --check`, l'étape échoue s'il diverge), dans `$RUNNER_TEMP` (hors du dépôt), et exporte `OSWALD_TTF` par `$GITHUB_ENV`.
- **C2, freetype-py** : `pip install --only-binary :all: freetype-py==2.5.1` (version courante de PyPI, roue binaire, Python 3.12). Pas de fichier de requirements pour une seule dépendance (YAGNI) ; le cache pip garde sa clé `platformio.ini` : il ne sert que de cache de téléchargement, un changement de version épinglée ne le casse pas.
- **C3, garde « 0 ignoré »** : l'étape « Test the Python scripts » garde la sortie d'`unittest` (`tee`, `pipefail`) et échoue si elle contient `skipped=` (le résumé d'unittest, `OK (skipped=N)`). Une ligne de shell, aucun script. Elle vaut pour tout test ignoré futur, pas seulement ceux de la police. Si `OSWALD_TTF` est défini mais le fichier absent, les tests échouent d'eux-mêmes (pas d'ignoré) : aucune garde de plus.
- **C4, licence** : Oswald est sous SIL OFL 1.1 ; rien n'est redistribué, le TTF reste dans le runner.

**Écartés** — versionner le TTF (hors périmètre) ; un script Python pour la garde (une ligne suffit) ; un fichier `requirements` ; `unittest -v` et recherche de `skipped '...'` (le résumé suffit).

**Conséquences** — La CI exécute 24 tests, 0 ignoré. Elle dépend de `raw.githubusercontent.com` ; un hash divergent ou un hôte indisponible rend le job rouge (dette « CI : la police Oswald vient de raw.githubusercontent.com »). Dette « Tests de generate-vlw-font ignorés en CI » soldée (supprimée). Aucun code de production : pas de smoke test.

**Fichiers** : `.github/workflows/ci.yml`, `DEBTS.md`, `docs/decisions/DECISIONS.md`, `src/fonts/README.md`, `scripts/test_generate_vlw_font.py`.

**Condition de réouverture** : une police versionnée ou mise en cache, ou un test ignoré légitime à admettre.

## #177 — chore(sound): mix a wav stream to mono

**Date** : 2026-12-12. **Contexte** : `WavHeaderReader` (#159, #160) lit l'en-tête d'un WAV reçu en flux ; il manquait la suite de US-FW-021 CA-12 : mixer la stéréo en mono et ne lire que les octets annoncés par `data`, sans garder le fichier. Code dormant : rien dans `src/`, ni `GET`, ni jeton, ni haut-parleur. Aucun comportement observable du buzzer ne change.

**Décision** (périmètre validé par Olivier) —
- **M1, décodeur** : `WavStreamDecoder` (`lib/sound/WavStreamDecoder.h`, en-tête seul) est nourri par morceaux de taille quelconque (`Feed`), s'appuie sur `WavHeaderReader`, puis rend des échantillons mono 16 bits. Mono : tel quel ; stéréo : moyenne des deux canaux, calculée sur 32 bits (aucun dépassement, -32 768 et 32 767 compris).
- **M2, sortie** (choix non observable) : un rappel `sink(int16_t)` reçu par `Feed`, modèle de fonction : pas de tampon fourni, rien d'alloué par morceau, aucun port ni interface (un seul consommateur, YAGNI). Le décodeur pèse moins de 128 octets : l'en-tête, une trame de 4 octets au plus et des compteurs.
- **M3, trames** : une trame (2 octets en mono, 4 en stéréo) coupée entre deux morceaux, ou un octet isolé, est recollée. Les `DataSize()` octets de `data` sont les seuls lus ; tout ce qui suit (octets en trop, bloc `LIST`) est ignoré (CA-12, #160).
- **M4, verdict** : `GetVerdict()` rend celui de l'en-tête ; un fichier refusé ne donne aucun échantillon (CA-8, silence). `IsFinished()` : vrai quand les octets annoncés sont lus ou après `Finish()`.
- **M5, fin de flux** : `Finish()` signale que le flux s'est arrêté ; ensuite plus rien n'est lu. **Constats reportés d'office, sans arbitrage** (US-FW-021 constat 18) : un flux arrêté avant la taille annoncée **garde ce qui est arrivé** ; une trame incomplète en fin de `data` ou de flux est **abandonnée** ; un flux arrêté avant la fin de l'en-tête est dit refusé.
- **M6, arrondi** (choix non observable, constat 19) : la moyenne est tronquée vers zéro ; les tests n'utilisent que des sommes paires.
- **Tests** (`test/test_wav_stream_decoder`, 30 tests dont les cas paramétrés ; `test/mocks/WavFiles.h` : les fabriques de fichiers du lecteur d'en-tête y sont déplacées, `refactor:`) : rouges vus pour le mono (ne compile pas), la stéréo, le refus (ne compile pas), la trame coupée entre morceaux, les octets après `data`, `IsFinished` (ne compile pas), `Finish` (ne compile pas), le flux coupé dans l'en-tête ; nés verts et mutés : extrêmes de la stéréo (somme sur 16 bits, échantillon non signé, division retirée), bloc `LIST` et trame incomplète (compteur remis à zéro par morceau, octet de bourrage lu, limite d'un octet trop courte ou retirée), `IsFinished` hors flux lu ou refusé, coupure en deux à chaque position, gros fichier et taille du décodeur (octets d'en-tête lus comme de l'audio, tampon de 1 000 octets, trame perdue à la jonction, flux arrêté toujours refusé).

**Écartés** — un tampon de sortie fourni par l'appelant (il faut dimensionner la sortie sur le morceau, deux codes de retour à lire) ; un port `SampleSink` virtuel (aucun second consommateur) ; un rééchantillonnage ou un gain à la stéréo (hors CA) ; arrondir au plus proche (aucun test ne le distinguerait, plus de code) ; garder un fichier entier en mémoire pour le décoder (interdit par CA-12).

**Fichiers** : `lib/sound/WavStreamDecoder.h`, `test/test_wav_stream_decoder/test_wav_stream_decoder.cpp`, `test/mocks/WavFiles.h`, `test/test_wav_header_reader/test_wav_header_reader.cpp`, `DEBTS.md` (la dette « taille de `data` impaire non arbitrée » devient « Décodeur de flux WAV : constats non arbitrés »), `docs/specs/US-FW-021-sons.md` (Statut, CA-12, constats 18 et 19, sources), `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) la trame incomplète abandonnée et le flux coupé gardé sont des constats par défaut, pas un choix d'Olivier ; (2) le rappel en modèle de fonction ne se range pas derrière une interface sans enveloppe (`std::function` ou adaptateur au lot C) ; (3) l'arrondi vers zéro n'est figé par aucun test ; (4) `Finish()` ne distingue pas fin normale et coupure : le lot C décide ce que `IsFinished()` signifie quand `data` n'est pas complète ; (5) `test_wav_header_reader` est touché (déplacement des fabriques) ; (6) `pio test -e native` et l'env `esp32` ne sont pas lancés dans l'espace de la session (g++ et googletest 1.14) ; (7) le numéro #177 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : Olivier tranche les constats 18 et 19, le `feat` du lot C câble le décodeur au flux HTTP et au haut-parleur, ou une écoute trouve un défaut du mixage.

## #178 — chore(sound): download a jingle as a stream

**Date** : 2026-12-12. **Contexte** : `WavHeaderReader` (#159, #160) et `WavStreamDecoder` (#177) lisent et décodent un WAV reçu par morceaux ; il manquait, pour US-FW-021 CA-12, le téléchargement lui-même : le `GET` avec le jeton, le délai de 10 s, la fin et l'arrêt du flux, sans bloquer `loop()`. CA-8 et le constat 17 ne disaient pas d'où à où se comptent les 10 s « sans premier son », ni ce que devient un flux qui se fige une fois le son commencé. Code dormant : rien dans `src/`, aucun comportement observable du buzzer ne change.

**Choix d'Olivier du 2026-12-12** —
- **a. délai sans premier son** : les 10 s (CA-8, CA-12) partent de l'**envoi du `GET`** et s'arrêtent au **premier échantillon décodé rendu à la sortie**, pas au premier octet ni à la réponse `200`.
- **b. flux figé** : une fois le son commencé, un flux qui ne reçoit **aucun octet pendant 10 s** est abandonné : flux fermé, échec, la file passe au son suivant. Extension de CA-8 : un jingle n'est pas interruptible (CA-3, constat 7), figé il rendrait le buzzer muet.
- **Périmètre** : des ports seulement, **aucun adaptateur ESP32** (ni `HTTPClient` dans `src/`, ni I²S, ni branchement dans `SoundPlayer::PlayUrl` ou `main.cpp`).

**Décision** —
- **J1, téléchargeur** : `JingleDownloader` (`lib/sound/JingleDownloader.h`, en-tête seul). `Start(url)` envoie le `GET` de l'`url` telle que reçue avec `Authorization: Bearer <jeton courant>`, **lu au moment du `GET`** (un jeton renouvelé sert au jingle suivant, constat 11) ; `Advance()`, à chaque tour de `loop()`, avance d'un pas ; `Stop()` ; `GetStatus()` rend `Playing`, `Ended` ou `Failed`, pour qu'un futur lecteur réponde à `IsPlaying` et à l'échec (CA-8). Rien avant le premier `Start` : `Ended`.
- **J2, ports** (nommage non observable) : `HttpStream` (`Get(url, authorization)`, `Status()` : rien tant que la réponse n'est pas arrivée, puis le statut ou un code négatif si injoignable, `Read(bytes, capacity)` non bloquant, capacité nulle permise (sortie pleine), `IsEnded()`, `Close()`), `CurrentTokenReader` (`CurrentToken()`), `SampleOutput` (`FreeSamples()`, `Write(int16_t)`), et l'horloge `Clock` existante. Chaque port a un seul consommateur et aucun adaptateur (choix d'Olivier) : dette « Son d'une `url` : ports sans adaptateur ». `TokenSessionMessageSender` n'est pas touché.
- **J3, issues** : réponse autre que `200` (`401`, `404`, `5xx`, `204`, injoignable) : `Failed`, flux fermé, rien n'est joué, aucune relance ; fichier refusé par le décodeur, y compris une réponse finie dans l'en-tête : `Failed`, flux fermé ; fin de `data` (sans attendre la fin de la réponse) ou fin de la réponse : `Ended`, flux fermé, ce qui est arrivé est gardé (constat 18) ; `Stop` pendant un jingle : flux fermé aussitôt, `Ended`, plus rien n'est rendu (CA-6) ; sans jingle en cours, `Stop` ne touche à rien.
- **J4, délais** : une **seule valeur injectée** au constructeur (10 000 ms à la racine de composition, comme le délai du login) sert aux deux délais (a et b) ; comparaison par **différence non signée** (`Clock.h`), juste au débordement du compteur ; borne : échec à 10 000 ms, encore en attente à 9 999 ms ; l'instant de départ est noté **avant** l'appel à `Get` (un client lent à envoyer ne rallonge pas l'attente). Au tour où le délai échoit, les octets qui attendent sont lus d'abord : un premier échantillon décodé à ce tour sauve le jingle (arbitrage du code, non choisi par Olivier : point à challenger 8). Le délai repart à chaque `Start`, l'état « son commencé » et le décodeur aussi.
- **J5, CA-10** (choix non observables) : un tampon fixe de **512 octets**, une seule lecture par tour, jamais le fichier (le téléchargeur pèse moins d'un Kio) ; une lecture ne prend jamais plus de `2 × FreeSamples()` octets (le décodeur rend au plus un échantillon par 2 octets), donc la sortie n'est jamais forcée à bloquer ni à perdre un échantillon : le reste attend dans la connexion. `WavStreamDecoder::bytesPerSample` devient public pour que ce 2 ne soit pas écrit une troisième fois.
- **Tests** (`test/test_jingle_download`, 34 tests dont les cas paramétrés ; doublures `test/mocks/JingleDownloadFakes.h`, `FakeClock` de `LoginFakes.h`) : rouges vus pour le `GET` et son jeton, les échantillons d'une réponse `200`, le refus d'un statut, l'attente de la réponse, le fichier refusé, la fin de `data`, la fin de la réponse, les deux délais, le son commencé au-delà de 10 s, l'arrêt, l'état initial, l'arrêt sans son, le jingle suivant (décodeur et délai remis à zéro), la place de la sortie ; nés verts et mutés : le jeton lu à chaque `GET` (jeton gardé), la réponse finie dans l'en-tête (fin testée avant le refus), les bornes des deux délais (instant du `GET` non noté, borne à 9 999, dernier octet figé), le débordement (comparaison par somme), la lecture bornée (tampon de 4 Kio, deux lectures par tour). Itération de revue (même session) : rouge vu pour le départ du délai à l'envoi du `GET` (une doublure de `Get` qui avance l'horloge) ; nés verts et mutés : rien lu ni rendu tant que le statut est inconnu (`if (response)` -> `if (true)`), la sortie remplie à hauteur de sa place en un tour (`freeSamples * bytesPerSample` -> `freeSamples`), le premier échantillon au tour où le délai échoit (contrôle du délai avant la lecture) ; tests retouchés sans changer la production : boucle du gros jingle bornée, débordement en cas paramétré, rien demandé ni rendu avant le premier `Start`.

**Écartés** — compter les 10 s depuis la réponse ou le premier octet (choix a) ; un délai sans fin une fois le son commencé (choix b) ; deux valeurs de délai (une seule a été donnée) ; faire implémenter `CurrentTokenReader` par `TokenSessionMessageSender` (aucun appelant dans le diff, et son jeton est celui du dernier login, pas encore « accepté par le hub » au sens du constat 11 : à trancher au câblage) ; un tampon de sortie ou une file d'échantillons dans le téléchargeur (la sortie dit sa place, la connexion garde le reste) ; relancer ou réessayer un `GET` (CA-8) ; couper le jingle en cours à un nouveau `Start` (le futur lecteur appelle `Stop` d'abord, comme la file le fait déjà).

**Conséquences** — US-FW-021 : statut, CA-6, CA-8, CA-10 et CA-12 (critère, preuve, statut), constat 17 précisé, sources. `DEBTS.md` : « Son d'une `url` : ports sans adaptateur » (adaptateur HTTP non bloquant de l'ESP32, fournisseur du jeton, sortie I²S, lecteur réel et câblage) et « Son d'une `url` : délai de 10 s non mesuré » ajoutées ; « Sons : preuves manquantes » et « tailles d'échantillon écrites deux fois » mises à jour. Aucun code de production atteignable : pas de smoke test.

**Fichiers** : `lib/sound/JingleDownloader.h`, `lib/sound/HttpStream.h`, `lib/sound/CurrentTokenReader.h`, `lib/sound/SampleOutput.h`, `lib/sound/WavStreamDecoder.h`, `test/test_jingle_download/test_jingle_download.cpp`, `test/mocks/JingleDownloadFakes.h`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) une sortie restée pleine ne fait lire aucun octet et compte dans le délai du flux figé (b) : invisible avec l'I²S, à revoir si la sortie gagne un grand tampon ; (2) une réponse `200` finie après l'en-tête mais avant tout échantillon finit en `Ended`, pas `Failed` : même silence et même son suivant pour le joueur ; (3) `Start` pendant un jingle ne ferme pas le précédent (précondition, au futur lecteur d'appeler `Stop`) ; (4) qui fournit le jeton courant n'est pas tranché (constat 11) ; (5) l'adaptateur HTTP de l'ESP32 doit rendre la main à `Get` comme à `Read` : `HTTPClient::GET` bloque jusqu'aux en-têtes, il faudra une tâche ou un client asynchrone ; (6) `pio test -e native` et l'env `esp32` ne sont pas lancés dans l'espace de la session (g++ et googletest 1.14) ; (7) le numéro #178 est à renuméroter si une autre PR l'a pris ; (8) au tour où les 10 s sans premier son échoient, les octets qui attendent sont lus avant le contrôle du délai : un premier échantillon décodé à ce tour sauve le jingle (arbitrage du code, non choisi par Olivier, figé par `KeepsPlayingWhenTheFirstSampleIsDecodedAtTheTurnTheTimeoutFallsDue`).

**Condition de réouverture** : le `feat` du lot C (adaptateurs, lecteur réel, câblage), une mesure du délai au smoke test, ou un jingle coupé à tort.

## #179 — chore(sound): give the jingle the token accepted by the hub

**Date** : 2026-12-12. **Contexte** : `JingleDownloader` (#178) lit le jeton de son `GET` par le port `CurrentTokenReader`, sans implémentation. US-FW-021 CA-12 et le constat 11 disent que le jeton courant est le **dernier accepté par le hub** : celui dont l'`auth` ou l'`auth_refresh` a reçu son `auth_success`. La décision #178 a écarté de faire implémenter le port par `TokenSessionMessageSender`, dont le champ `token` est le dernier login, pas le dernier accepté. Code dormant : rien dans `src/`, aucun comportement observable du buzzer ne change.

**Décision** (choix non observables, tranchés par le code) —
- **T1, suivi** : `AcceptedTokenTracker` (`lib/session/AcceptedTokenTracker.h`, en-tête seul) implémente `CurrentTokenReader`. `OnTokenSent(token)` : un `auth` ou un `auth_refresh` part avec ce jeton, il attend sa réponse ; `OnAuthSuccess()` : le plus ancien jeton en attente devient le jeton courant ; `OnConnectionEstablished()` : les attentes sont abandonnées (la réponse d'une connexion fermée ne vient jamais), le jeton accepté est gardé.
- **T2, ordre** : les réponses sont prises dans l'ordre d'envoi, comme le suppose déjà le compteur `pendingAuthRefreshReplies` de `ConnectionEventHandler` (US-FW-007 CA-6) ; une file (`std::deque`) et non un seul jeton : deux `auth_refresh` peuvent être en vol (CA-5, CA-8 de US-FW-007).
- **T3, bords** (constat 20, reporté d'office) : rien d'accepté avant le premier `auth_success` : chaîne vide ; un `auth_success` que rien n'attend ne change rien (sans cette garde, la file vide était lue : comportement indéfini constaté au rouge).
- **T4, alimentation reportée** : personne n'appelle encore `OnTokenSent`, `OnAuthSuccess` ni `OnConnectionEstablished`. Les y brancher change les constructeurs de `TokenSessionMessageSender` et de `ConnectionEventHandler`, donc `main.cpp` (hors périmètre : pas de câblage) et l'env `esp32`, non vérifiable dans l'espace de la session. Sans consommateur, aucun port d'alimentation n'est créé (YAGNI) : les méthodes du suivi portent le nom des événements, le `feat` du lot C dira le port étroit dont le sender et le gestionnaire ont besoin. Dettes « Jeton accepté : personne ne l'alimente » et « Jeton accepté : règle d'ordre écrite deux fois ».
- **Tests** (`test/test_session`, fixture `AcceptedTokenTrackerTest`, 8 tests ; contrat avec le vrai suivi dans `test/test_jingle_download` : `JingleDownloaderWithTheAcceptedTokenTrackerTest.RequestsWithTheTokenTheHubAcceptedNotTheOneWaitingForItsReply`, né vert, muté : jeton promu à l'envoi) : rouges vus pour rien avant le premier `auth_success` (ne compile pas), le jeton de l'`auth` accepté (ne compile pas, puis `""` avec une méthode vide), l'`auth_refresh` en attente qui garde l'ancien (rend le dernier envoyé), deux `auth_refresh` en vol dans l'ordre (rend le dernier envoyé), la réponse d'une connexion fermée perdue (ne compile pas, puis promeut le jeton de la connexion fermée), l'`auth_success` sans attente (file vide lue, double free) ; nés verts et mutés : promotion à la réponse d'un `auth_refresh` (seul le premier `auth_success` promeut), jeton gardé à une nouvelle connexion (`acceptedToken.clear()` à l'ouverture). Mutants tués sur le code final : acceptation à l'envoi (3 tests), `back()` au lieu de `front()`, `pop_front` retiré (2 tests), `clear()` retiré à l'ouverture.

**Écartés** — implémenter le port par `TokenSessionMessageSender` (#178 : son jeton est le dernier login) ; alourdir le sender ou `ConnectionEventHandler` d'un état de plus (deux raisons de changer) ; un seul jeton « en attente » au lieu d'une file (faux avec deux `auth_refresh` en vol) ; brancher le suivi dans le sender et le gestionnaire dès cette session (change `main.cpp`, voir T4) ; un `std::optional` pour « aucun jeton » (le port rend une chaîne, l'appelant n'a qu'à la mettre dans l'en-tête) ; borner la file (au plus un `auth` et quelques `auth_refresh` par connexion).

**Conséquences** — US-FW-021 : statut, CA-12 (preuve, statut : le jeton courant tenu en code dormant), constat 11 complété, constat 20 ajouté, sources. `DEBTS.md` : « Son d'une `url` : ports sans adaptateur » ne compte plus `CurrentTokenReader` ; « jeton du `GET` à l'échéance » nomme le suivi ; « Jeton accepté : personne ne l'alimente » et « Jeton accepté : règle d'ordre écrite deux fois » ajoutées. Aucun code de production atteignable : pas de smoke test.

**Fichiers** : `lib/session/AcceptedTokenTracker.h`, `test/test_session/test_session.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) chaîne vide avant le premier `auth_success` (constat 20), non arbitrée ; (2) aucun test ne prouve « login refusé ou échoué ne change rien » : le suivi ne voit que les jetons envoyés, la preuve viendra avec l'alimentation (le sender n'envoie rien sur un login refusé ou échoué : `SendsNoAuthAndReportsTheRefusalWhenTheLoginIsRefused`, `SendsNoAuthRefreshAndStopsNothingWhenTheRenewalLoginIsRefused`) ; (3) l'`auth` de repli (login échoué, dernier jeton connu renvoyé) sera un jeton envoyé comme un autre : il deviendra courant à sa réponse ; (4) la règle « réponses dans l'ordre, attentes abandonnées à l'ouverture » vit à deux endroits (dette) ; (5) le suivi vit dans `lib/session/` et inclut `CurrentTokenReader.h` de `lib/sound/` ; (6) `pio test -e native` et l'env `esp32` ne sont pas lancés dans l'espace de la session (g++ et googletest 1.14) ; (7) le numéro #179 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (alimentation et câblage), un arbitrage du constat 20, un hub qui répondrait hors de l'ordre d'envoi, ou un `auth_refresh` refusé par le hub (réponse autre que `auth_success`) : son jeton resterait dans la file et le prochain `auth_success` le rendrait courant à tort.

## #180 — chore(sound): follow the token accepted by the hub

**Date** : 2026-12-12. **Contexte** : `AcceptedTokenTracker` (#179) rend le jeton courant de CA-12 (constat 11) mais personne ne l'alimentait (dette « Jeton accepté : personne ne l'alimente »), avec un risque nommé : un `auth_refresh` refusé laisserait son jeton dans la file et le prochain `auth_success` le rendrait courant. Aucun comportement observable du buzzer ne change : aucun lecteur réel ne lit le jeton (pas de smoke test).

**Décision** —
- **T1, deux ports étroits** (I de SOLID, un port par consommateur) : `TokenSentListener::OnTokenSent(token)` pour `TokenSessionMessageSender` (`lib/session/`), `AcceptedTokenListener::OnConnectionEstablished()` et `OnAuthSuccess()` pour `ConnectionEventHandler`. Le suivi implémente les deux ; aucun constructeur ne connaît le suivi concret. Constructeurs étendus d'un paramètre ; `main.cpp` construit le suivi et le passe aux deux (rien d'autre).
- **T2, ce qui est signalé** : le sender signale le jeton qu'il vient d'écrire, dans l'`auth` (jeton frais, ou repli sur le dernier jeton connu si le login échoue : c'est ce qui part) et dans l'`auth_refresh` (jeton frais) ; rien quand rien n'est envoyé (login refusé, échoué, sans jeton ou dépassé en renouvellement, connexion fermée, `401`).
- **T3, ordre** : le gestionnaire signale l'ouverture **avant** `SendAuth` ; `SendAuth` ne fait que lancer le login, l'`auth` part plus tard à `PollLogin`, donc `OnConnectionEstablished` (qui vide la file) précède toujours `OnTokenSent` (qui l'alimente). Le gestionnaire signale `OnAuthSuccess` pour **tout** `auth_success` reçu, réponse à un `auth_refresh` comme `auth_success` d'ouverture, tant que le buzzer n'est pas éliminé (comme avant, un message reçu une fois éliminé est ignoré).
- **T4, risque « auth_refresh refusé » levé** : `docs/specs/error-codes.md` du hub (relu en lecture seule à `16d0bbd`) ferme la connexion en `4001` (`TOKEN_MISMATCH`, `TOKEN_INVALID`) ou `4002` (`TOKEN_EXPIRED`) sur un `auth_refresh` refusé ; seul un `auth_refresh` sans champ `token` laisse la connexion ouverte, et le firmware n'en envoie jamais. La reconnexion vide la file, le nouvel `auth` et son `auth_success` donnent le jeton courant : preuve par `AcceptedTokenFlowTest.TheTokenOfARefusedAuthRefreshNeverBecomesCurrent`.
- **Tests** (`test_session`, `test_connection`) : rouges vus (3 sender, 4 gestionnaire : l'appel n'est jamais fait) puis verts ; nés verts et mutés : rien signalé quand rien n'est envoyé (7 tests), rien signalé pour un autre message, éliminé, ou à la perte de connexion (3), bout en bout avec le vrai suivi (7). Mutants tués : appel supprimé dans chaque chemin (auth, auth_refresh, ouverture, `auth_success` d'ouverture, `auth_success` de renouvellement), ordre ouverture/`SendAuth` inversé, signal sur un jeton non envoyé (avant le test de connexion ouverte, sur un login refusé, sur un renouvellement sans jeton frais, mauvais jeton), signal sur tout message, avant le test d'élimination. Équivalent : inverser `Write` et `OnTokenSent` (même pas synchrone).

**Écartés** — le suivi concret dans les constructeurs (deux raisons de changer, doublures plus lourdes) ; un seul port à trois méthodes (le sender n'utilise pas `OnAuthSuccess`, le gestionnaire n'envoie aucun jeton) ; signaler le jeton avant l'écriture ou le jeton frais quand le repli part ; lire le compteur `pendingAuthRefreshReplies` sur la file du suivi (dette gardée, hors périmètre) ; un smoke test (rien d'atteignable change).

**Conséquences** — US-FW-021 : statut, CA-12 (preuve), constats 11 et 20, sources. `DEBTS.md` : « Jeton accepté : personne ne l'alimente » supprimée (soldée) ; « règle d'ordre écrite deux fois » gardée avec son risque résiduel (hub qui répondrait hors ordre) ; « jeton du `GET` à l'échéance » et « ports sans adaptateur » mises à jour. `src/main.cpp` : le suivi est construit (esp32 non compilé dans cet espace ; le job `esp32-build` de la CI, `pio run -e esp32`, le compile).

**Fichiers** : `lib/session/TokenSentListener.h`, `lib/session/AcceptedTokenListener.h`, `lib/session/AcceptedTokenTracker.h`, `lib/session/TokenSessionMessageSender.h`, `lib/connection/ConnectionEventHandler.h`, `src/main.cpp`, `test/mocks/SessionMocks.h`, `test/test_session/test_session.cpp`, `test/test_connection/test_connection.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) l'ordre ouverture puis `SendAuth` n'est pas observable de bout en bout (login asynchrone), seulement par le test d'ordre du gestionnaire ; (2) un hub qui répondrait hors ordre reste une dette ; (3) le compteur `pendingAuthRefreshReplies` et la file du suivi coexistent encore ; (4) `src/main.cpp` n'a pas été compilé pour l'esp32.

**Condition de réouverture** : le `feat` du lot C (lecteur réel), un hub qui répondrait hors de l'ordre d'envoi, ou un `auth_refresh` refusé sans fermeture de la connexion.

## #181 — chore(sound): stream a jingle over http without blocking

**Date** : 2026-12-12. **Contexte** : `JingleDownloader` (#178) lit le port `HttpStream`, sans adaptateur : `HTTPClient::GET` bloque jusqu'aux en-têtes, ce que CA-10 interdit (dette « ports sans adaptateur »). Le constat 20 (jeton vide avant le premier `auth_success`, #179) attendait un arbitrage. Aucun comportement observable du buzzer ne change : l'adaptateur n'est pas câblé (aucun lecteur réel), pas de smoke test.

**Décision** —
- **T1, le pur dans `lib/sound/`** (périmètre accordé par Olivier) : `HttpResponseReader` lit une réponse HTTP/1.1 reçue par morceaux de toute taille : ligne de statut `HTTP/1.x SSS [raison]`, en-têtes aux noms lus sans casse, corps rendu en place dans le tampon de l'appelant (`Receive` rend le nombre d'octets du corps), borné par `Content-Length` ou, sans lui, jusqu'à la fermeture (`OnConnectionClosed`) ; fin à la taille annoncée ou à la fermeture (ce qui est arrivé est gardé, constat 18). `HttpGetRequest::For` compose le `GET` (`Host` tel qu'écrit dans l'`url`, `Authorization`, `Connection: close`) d'une `url` `http://hôte[:port][/chemin]` (80 et `/` par défaut). `DecimalNumber::Of` lit le port, le code de statut et `Content-Length` (chiffres seulement, nombre de chiffres borné, sans exception).
- **T2, statut négatif** (`HttpResponseReader::failedStatus`, -1) : connexion fermée avant la fin de l'en-tête, ligne de statut illisible, en-tête sans `:`, `Content-Length` qui n'est pas un nombre de neuf chiffres au plus, réponse en `Transfer-Encoding`. Le contrat de `HttpStream::Status` est précisé dans ce sens (« ou si la réponse ne peut pas être lue ») ; `JingleDownloader` et ses tests ne changent pas (un statut autre que `200` est déjà un échec).
- **T3, l'adaptateur `WiFiHttpStream`** (`src/`, non câblé) : `Get` lance une tâche FreeRTOS (modèle de `TaskAsyncLogin` : état partagé par `shared_ptr`, drapeau atomique `finished`) qui fait la résolution du nom, `WiFiClient::connect` et l'écriture de la requête, tous bloquants ; `loop()` ne lit ensuite que les octets arrivés : l'en-tête octet par octet par `available()`/`read()` dans `Status`, le corps par `read()` borné par `available()` et la capacité dans `Read` (capacité nulle : rien). Fermeture vue quand `connected()` est faux et qu'aucun octet n'attend. `Close` pendant la connexion lâche l'état : la tâche finit seule et le destructeur de `WiFiClient` ferme la connexion. Prouvé par la seule compilation (job `esp32-build`).
- **T4, constats reportés d'office** (hors partie jouée, le hub sert ses fichiers en `http://` avec `Content-Length`, Fastify `reply.send(Buffer)` dans `src/routes/file-serving.ts` du hub, cité par le cadrage, non relu) : une `url` `https://`, d'un autre schéma ou illisible (constat 21) et une réponse en `Transfer-Encoding: chunked` (constat 22) donnent l'échec, donc le silence de CA-8.
- **T5, constat 20 tranché par Olivier le 2026-12-12** : **aucun `GET` sans jeton accepté** : `JingleDownloader` passe en échec immédiat, sans requête, si le jeton courant est vide. Écrit dans US-FW-021 (CA-12, constat 20) ; **pas appliqué au code dans cette session** (dette « Son d'une `url` : jeton vide encore demandé », session dédiée suivante).
- **Tests** (`test_http_stream`, nouvelle suite trouvée par `pio test -e native` comme les autres `test/test_*`) : 66 cas. Rouges vus puis verts : statut, pas de statut avant la ligne vide, corps de `Content-Length`, noms sans casse, octets au-delà de la taille, fin à la fermeture, corps sans `Content-Length`, fermeture dans l'en-tête, `chunked`, en-tête illisible, requête, port et chemin par défaut, `url` refusée. Nés verts et mutés : morceaux de toute taille (mutant tué : ligne en cours effacée à chaque `Receive`), corps incomplet non fini (fin dès l'en-tête), côté lisible de l'en-tête (raison exigée, HTTP/1.1 seul, `Content-Length` non rogné, huit chiffres), espace après la version, ports 1 et 65535 (bornes 2, 65534, quatre chiffres).

**Écartés** — `HTTPClient` (bloque jusqu'aux en-têtes) ; tout faire dans la tâche, lecture du corps comprise (un tampon partagé de plus entre deux fils, et la sortie se remplit dans `loop()`) ; écrire la requête depuis `loop()` (`WiFiClient::write` attend par `select` que la socket accepte, jusqu'à ses relances) ; lire l'en-tête par blocs (le corps lu avec lui devrait être gardé en attendant `Read`) ; un plafond de longueur de ligne d'en-tête (aucun rouge ne le réclame, le hub est la seule source ; voir points à challenger) ; https et `chunked` (hors périmètre, constats 21 et 22) ; câbler l'adaptateur dans `main.cpp` (aucun lecteur réel).

**Conséquences** — US-FW-021 : statut, CA-10 et CA-12 (preuves, statut, règle du jeton vide), constat 20 tranché, constats 21 et 22 ajoutés, sources. `DEBTS.md` : « ports sans adaptateur » devient « ports sans adaptateur, client HTTP jamais exécuté » (reste `SampleOutput`), « jeton vide encore demandé » ajoutée. `lib/` reste mesuré par gcovr (les trois en-têtes neufs sont couverts à 100 % en local) ; `src/WiFiHttpStream.*` est hors couverture (`sonar.coverage.exclusions=src/**`), aucune exclusion Sonar ajoutée.

**Fichiers** : `lib/sound/HttpResponseReader.h`, `lib/sound/HttpGetRequest.h`, `lib/sound/DecimalNumber.h`, `lib/sound/HttpStream.h`, `src/WiFiHttpStream.h`, `src/WiFiHttpStream.cpp`, `test/test_http_stream/test_http_stream.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) l'adaptateur n'a ni rouge ni mutant : sa seule preuve est la compilation ; (2) aucun plafond de longueur de ligne d'en-tête : un serveur qui enverrait une ligne sans fin ferait grossir le tas ; (3) une ligne d'en-tête sans `:` et un `Content-Length` de plus de neuf chiffres sont refusés, HTTP/1.0 est accepté, le schéma n'est lu qu'en minuscules : choix techniques, pas du CDC ; (4) la fin d'une réponse sans `Content-Length` dépend de `WiFiClient::connected()`, non constatée ; (5) SonarCloud signalait le littéral `http://` (règle S5332, « Using HTTP is insecure », note de sécurité B sur le code neuf) : le schéma est lu comme le texte avant `://` et comparé à `http`, même comportement, mêmes tests ; le choix du clair reste celui du hub (constat 21, dette « Adresse du hub en dur, en HTTP clair »), pas une sécurité ajoutée ; (6) chaque `Get` abandonné pendant sa connexion laisse une tâche vivre jusqu'au délai de `connect` (3 s, plus la résolution du nom) ; (7) le numéro #181 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (câblage, smoke test), un hub en https ou qui servirait ses fichiers sans `Content-Length`, ou la session dédiée au jeton vide.

## #182 — chore(sound): request no jingle without an accepted token

**Date** : 2026-12-12. **Contexte** : le constat 20 de US-FW-021 a été tranché par Olivier le 2026-12-12 (décision #181, T5) : aucun `GET` sans jeton accepté. `JingleDownloader::Start` envoyait encore `Authorization: Bearer ` avec un jeton vide (dette « Son d'une `url` : jeton vide encore demandé »). Aucun comportement observable du buzzer ne change : `JingleDownloader` n'est pas câblé (aucun lecteur réel), pas de smoke test.

**Décision** —
- **`Start` lit le jeton courant une seule fois**, avant tout le reste ; vide, il passe en `Failed` et rend la main : ni horloge lue, ni `GET`, ni décodeur remis à zéro, ni flux ouvert. Le silence de CA-8 suit, la file passe au son suivant.
- **Aucun `Close` sur ce flux jamais ouvert** : `Advance` et `Stop` ne font rien hors de `Playing` (gardes existantes, inchangées) ; le port `HttpStream` ne dit rien d'un `Close` sans `Get`, l'éviter est le plus simple et ne suppose rien de l'adaptateur.
- **Tests** (`test_jingle_download`) : la fixture tient désormais un jeton accepté par défaut (commit `refactor:` préalable, aucune assertion changée ; seuls les tests de la fixture partaient d'un jeton vide, aucune autre suite ni doublure ne suppose un jeton vide accepté). Rouges vus puis verts : `SendsNoRequestWithoutAnAcceptedToken`, `FailsAtOnceWithoutAnAcceptedToken`. Nés verts et mutés : `TurnsAfterAFailureWithoutAnAcceptedTokenTouchNoStream` (garde d'`Advance` mutée en `status == Ended` : tué), `StopAfterAFailureWithoutAnAcceptedTokenLeavesTheStreamAlone` (garde de `Stop` mutée en `status != Ended` : tué), `JingleDownloaderWithTheAcceptedTokenTrackerTest.RequestsNothingBeforeTheHubAcceptsAToken` avec le vrai suivi (test du jeton vide neutralisé, ou branche vide en `Playing` : tués).

**Écartés** — un test de « lecture unique » du jeton (deux lectures dans un même `Start` rendraient la même valeur, rien d'observable) ; un `Close` défensif sur l'échec (aucun flux ouvert) ; un état ou une raison d'échec distincte (`Failed` suffit à CA-8 et à la file).

**Conséquences** — US-FW-021 : statut, CA-12 (preuves, « à écrire » retiré, règle « appliquée »), constat 20, sources. `DEBTS.md` : « Son d'une `url` : jeton vide encore demandé » supprimée.

**Fichiers** : `lib/sound/JingleDownloader.h`, `test/test_jingle_download/test_jingle_download.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) un jeton fait seulement d'espaces n'est pas vide et part tel quel (le suivi ne rend que des jetons reçus du hub) ; (2) l'échec sans jeton est immédiat, sans attendre un `auth_success` proche : choix d'Olivier (#181) ; (3) le numéro #182 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (lecteur réel et câblage), ou un CDC qui ferait attendre le jeton au lieu d'échouer.

## #183 — chore(sound): play a jingle from its url

**Date** : 2026-12-12. **Contexte** : le port `SoundPlayer`, lu par `SoundQueue` (#148, #151, #158), n'avait qu'un lecteur factice ; `JingleDownloader` (#178, #182) télécharge le son d'une `url` en flux, sans personne pour le lancer, et ne ferme pas le jingle en cours à un nouveau `Start` (dette « `Start` pendant un jingle ne ferme pas le précédent : `Stop` d'abord au câblage »). Code dormant : rien dans `main.cpp`, rien n'est appelé depuis `loop()`, aucun comportement observable du buzzer ne change.

**Décision** —
- **L1, lecteur** : `StreamingSoundPlayer` (`lib/sound/StreamingSoundPlayer.h`, en-tête seul) implémente `SoundPlayer` sur un `JingleDownloader` **reçu par référence** (la racine de composition construit le téléchargeur avec ses ports ; le lecteur ne recopie pas son constructeur à cinq paramètres).
- **L2, `PlayUrl`** : coupe le son en cours (`Stop`, donc flux fermé d'abord), puis `JingleDownloader::Start(url)` ; rend faux si le téléchargement est `Failed` aussitôt (jeton vide, constat 20), vrai sinon, même avant la réponse du hub. Solde la dette du `Start` pendant un jingle.
- **L3, `IsPlaying`** : vrai tant que le téléchargement est `Playing` ; fini (`Ended`) ou en échec (`Failed`), faux : la file passe au son suivant, sans relance (CA-8).
- **L4, `Stop`** : `JingleDownloader::Stop`, qui ferme le flux d'un jingle en cours (CA-6) et ne touche à rien sinon.
- **L5, `Advance`** : méthode du lecteur concret, pas du port (la file ne l'appelle pas) : un appel à `JingleDownloader::Advance` par tour de `loop()`, sans bloquer (CA-10). Ordre attendu au câblage : le lecteur, puis `SoundQueue::Advance`.
- **L6, `Play` (son système)** : coupe le son en cours (le port dit « un son déjà en cours est remplacé ») et rend faux, comme un fichier absent (CA-8) ; les vrais sons système viennent avec F3 (dette « Lecteur de son : aucun son système »). Avec la file, `Play` n'est appelé que lecteur libre : la coupure n'est observable que hors de la file.
- **Tests** (`test/test_sound_player`, nouvelle suite, 21 tests ; doublures `JingleDownloadFakes.h` et `FakeClock`, vrai `JingleDownloader`) : rouges vus pour la demande de l'`url` (ne compile pas : la classe n'existe pas), le faux sans jeton accepté, `IsPlaying` pendant le flux, les échantillons rendus à chaque tour (`red:` avec un `Advance` vide pour un rouge sur valeur), la fermeture du flux à `Stop`, la fermeture du son en cours avant le suivant, la coupure par un son système. Nés verts et mutés : `PlayUrl` vrai avec jeton (`!= Failed` en `== Failed`, en `== Ended`), rien en cours avant tout son et après un échec au démarrage (`== Playing` en `!= Failed`, en `!= Ended`), fin et échec en route, un morceau par tour (`IsPlaying` vrai aussi sur `Ended`, sur `Failed`, toujours ; `Advance` appelé deux fois), rien en cours après `Stop` (appel retiré), `Play` faux (`return true`). De bout en bout avec la vraie `SoundQueue` (`SoundQueueWithTheStreamingPlayerTest`, 6 tests nés verts) : son suivant après un jingle fini, attente pendant un jingle, `404` sans relance, jingle sans jeton abandonné puis suivant demandé, son système sauté pour le jingle derrière lui, perte de liaison qui ferme le flux ; mutants tués : `IsPlaying` vrai sur `Ended` (6 tests), sur `Failed` (2), toujours faux (3), `Stop` vide, `Advance` vide ; `PlayUrl` toujours vrai n'est tué que par les tests unitaires (la file ne perd qu'un tour). `refactor:` : `LittleEndianSamples` et `MonoFileOf` déplacés dans `test/mocks/WavFiles.h` (écrits deux fois, il en fallait une troisième).

**Écartés** — construire le `JingleDownloader` dans le lecteur (le lecteur répéterait ses cinq paramètres, et les tests n'y gagnent rien) ; une interface du téléchargeur (un seul adaptateur, YAGNI) ; mettre `Advance` dans le port `SoundPlayer` (la file n'en a pas besoin, I de SOLID) ; un état « fini » qui attend que la sortie se vide (aucun port ne dit ce qui y reste : dette « fin du son avant la fin de la sortie ») ; laisser `Play` sans effet sur le son en cours (contraire au port) ; câbler le lecteur dans `main.cpp` (hors périmètre).

**Conséquences** — US-FW-021 : statut, CA-1, CA-6, CA-7 (statut), CA-8, CA-10 et CA-12 (preuves, statut), sources. `DEBTS.md` : la phrase « `Start` pendant un jingle ne ferme pas le précédent » supprimée de « ports sans adaptateur » ; « Sons : preuves manquantes » mise à jour ; « Lecteur de son : non câblé », « Lecteur de son : aucun son système » et « Lecteur de son : fin du son avant la fin de la sortie » ajoutées. Aucun code de production atteignable : pas de smoke test.

**Fichiers** : `lib/sound/StreamingSoundPlayer.h`, `test/test_sound_player/test_sound_player.cpp`, `test/mocks/WavFiles.h`, `test/test_jingle_download/test_jingle_download.cpp`, `test/test_wav_stream_decoder/test_wav_stream_decoder.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) `IsPlaying` est faux dès la fin du téléchargement, avant la fin du son au haut-parleur (dette) ; (2) `Play` coupe un jingle en cours alors que la file ne l'appelle jamais pendant un son : choix tiré du contrat du port ; (3) le lecteur reçoit le téléchargeur au lieu de le construire ; (4) `pio test -e native` et l'env `esp32` ne sont pas lancés dans l'espace de la session (g++ et googletest 1.14 ; le job `esp32-build` de la CI fait foi, `main.cpp` n'est pas touché) ; (5) le numéro #183 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (adaptateur I²S, câblage, smoke test), F3 (sons système), ou un son coupé ou enchaîné à tort à l'écoute.

## #184 — chore(sound): write the samples to the speaker

**Date** : 2026-12-12. **Contexte** : `JingleDownloader` (#178) écrit ses échantillons dans le port `SampleOutput`, sans adaptateur ni fréquence (CA-12 : « à la fréquence lue dans l'en-tête ») ; `StreamingSoundPlayer` (#183) disait le son fini dès la fin du téléchargement et ne vidait pas la sortie à `Stop` (dette « Lecteur de son : fin du son avant la fin de la sortie », soldée ici au choix d'Olivier). CA-13 et le constat 2 donnaient les broches 17, 18 et 42 (décision #1) ; Olivier a choisi le brochage de la **CrowPanel Advance 5.0 seule**. Code dormant : rien dans `main.cpp`, rien n'est appelé depuis `loop()`.

**Décision** —
- **S1, fréquence** : `SampleOutput::SetSampleRate(uint32_t)` ; `JingleDownloader` la donne juste avant le premier échantillon de chaque jingle, lue par `WavStreamDecoder::SampleRate()` (nouvel accesseur). Un en-tête refusé ou un flux sans échantillon ne donne rien.
- **S2, ce qui attend dans la sortie** : nouveau port `SampleBacklog` (`PendingSamples`, `Discard`, `Advance`), séparé de `SampleOutput` (le téléchargeur écrit, le lecteur lit ce qui attend : I de SOLID). `StreamingSoundPlayer` le reçoit : `IsPlaying` est vrai tant que le téléchargement est en cours **ou** qu'un échantillon attend ; `Stop` ferme le flux puis jette ce qui attend ; `Advance` avance le téléchargement puis pousse la sortie vers le haut-parleur. `Play` et `PlayUrl` ne coupent que le son **en cours** : un son fini n'est pas coupé, ce que le haut-parleur en garde se joue (sans cela, chaque son suivant ferait taire la fin du précédent).
- **S3, sortie tamponnée** (`lib/sound/BufferedSampleOutput.h`) : implémente `SampleOutput` et `SampleBacklog` sur un tampon circulaire de 2 048 échantillons ; `FreeSamples` est la place libre du tampon (jamais plus que `Write` prend sans bloquer, CA-10) ; chaque tour donne au port `Speaker` ce qu'il prend sans bloquer, en deux morceaux au plus ; une écriture sans place est perdue sans rien écraser ; `Discard` vide le tampon et fait taire le haut-parleur ; la fréquence passe au haut-parleur. Chaque échantillon écrit est ramené au **volume**, en pourcentage de la pleine échelle : la constante de configuration nommée `SpeakerVolumePercent` (`lib/sound/SpeakerVolume.h`), valeur de départ **100 %**, aucune atténuation, réglée à l'oreille au smoke test (D5 du jalon, **choix d'Olivier du 2026-12-12**, constat 5 ; d'abord reporté d'office en pleine échelle sans constante, repris à la revue) ; le volume se donne au constructeur, la constante par défaut.
- **S4, adaptateur I²S** (`src/I2sSpeaker.{h,cpp}`) : implémente `Speaker` sur le pilote I²S « legacy » du framework Arduino 2.0.17 (`driver/i2s.h`, ESP-IDF 4.4) : maître, émission seule, mono 16 bits (`I2S_CHANNEL_FMT_ONLY_LEFT`), format I²S standard, 16 kHz jusqu'au premier jingle, 8 tampons DMA de 256 échantillons, `tx_desc_auto_clear` (silence en cas de manque) ; `i2s_write` avec un délai de 0 tick, `i2s_set_sample_rates`, `i2s_zero_dma_buffer`. Broches en constantes nommées : **BCLK GPIO 5, LRCLK (WS) GPIO 6, DOUT GPIO 4** (choix d'Olivier, CrowPanel Advance 5.0, source tierce non officielle). `Begin` installe le pilote ; rien ne l'appelle.
- **Tests** : `test_jingle_download` (+5 cas : `SampleRateTest` à 8 000, 22 050 et 48 000 Hz, rate avant le premier échantillon, jingle suivant à sa fréquence) ; `test_sound_player` (+8 cas, 2 renommés : la fin d'un son attend que le haut-parleur l'ait jouée) ; nouvelle suite `test_buffered_sample_output` (10 cas, dont le volume : 50 % injecté, la constante par défaut) ; à la revue, `test_sound_player` +2 cas (un son demandé pendant un son dont des échantillons attendent vide la sortie, pour `PlayUrl` et `Play`) et `test_jingle_download` +1 cas (un en-tête refusé ne donne aucune fréquence) ; `FakeSampleOutput` gagne fréquences, attente, `Discard` et tours ; `FakeSpeaker` partagé (`test/mocks/SpeakerFakes.h`). Rouges vus : de compilation pour un port ou une classe absents (fréquence, `SampleBacklog`, sortie tamponnée), sinon sur valeur ; nés verts et mutés : fréquence avant le premier échantillon (donnée après le `Write`), fréquence du jingle suivant (donnée une fois par téléchargeur), le son suivant attend la fin du haut-parleur (`IsPlaying` sans la sortie ; `> 1` au lieu de `> 0`), de bout en bout jusqu'au haut-parleur (sans `Advance` de la sortie, arrêt du son fini, `IsPlaying` sans la sortie) ; à la revue, le remplacement d'un son en cours (vidage réduit à `downloader.Stop()`, `IsPlaying` réduit au téléchargement, `Play` qui ne fait que `downloader.Stop()`), le volume par défaut (50 au lieu de la constante ; `Write` sans volume, constante à 70) et la fréquence d'un en-tête refusé (donnée dans la branche du refus) ; non tués : l'ordre téléchargement puis sortie dans un tour (un tour de latence, non observable), un défaut écrit en dur à 100 (équivalent tant que la constante vaut 100). L'adaptateur n'a ni rouge ni mutant (aucun test natif possible) : compilé par le job `esp32-build`.

**Écartés** — un seul port `SampleOutput` portant aussi l'attente et le vidage (le téléchargeur aurait des méthodes qu'il n'appelle pas) ; l'adaptateur I²S implémentant `SampleOutput` directement (le tampon, la reprise après une prise partielle et les comptes auraient été dans `src/`, sans test) ; une tâche FreeRTOS qui écrit en bloquant (`StreamBuffer`) : état partagé entre deux fils et vidage impossible pendant que la tâche attend, alors qu'un délai de 0 tick depuis `loop()` suffit ; compter le DMA dans `PendingSamples` (le pilote legacy ne le dit pas ; une estimation par l'horloge ajoutait une dépendance) : dette ; la fréquence passée à `Start` ou rendue par le téléchargeur (elle n'est connue qu'à l'en-tête) ; vider la sortie à chaque nouveau son (coupe la fin du précédent) ; le pilote I²S « standard » d'ESP-IDF 5 (absent du framework 2.0.17).

**Conséquences** — US-FW-021 : statut, CA-3, CA-6, CA-10, CA-12 (preuves, statut), CA-13 (critère : broches et volume ; preuve ; statut), constats 2 et 5, sources. `DEBTS.md` : « Lecteur de son : fin du son avant la fin de la sortie » supprimée (soldée) ; « Sortie I²S : brochage de l'Advance 5.0, amplificateur et microSD » et « Sortie I²S : adaptateur jamais exécuté, tampons non mesurés » ajoutées ; « Son d'une `url` : ports sans adaptateur… » devient « client HTTP jamais exécuté » ; « Lecteur de son : non câblé » et « Bus RGB sur des broches à double rôle » mises à jour ; à la revue, « Sortie I²S : … » ×2 et « Bus RGB sur des broches à double rôle » raccourcies (l'historique reste ici : le brochage de l'Advance 5.0, d'après <https://lcdultrapro.com/boards/elecrow-crowpanel-advance-5-0>, ne vaut pas pour la dalle de la décision #1, dont le haut-parleur restait à lire sur le schéma depuis la décision #64), débit stéréo corrigé, phrase périmée de « Son d'une `url` : délai de 10 s non mesuré » réécrite. Aucun code atteignable : pas de smoke test.

**Fichiers** : `lib/sound/SampleOutput.h`, `lib/sound/SampleBacklog.h`, `lib/sound/Speaker.h`, `lib/sound/BufferedSampleOutput.h`, `lib/sound/SpeakerVolume.h`, `lib/sound/WavStreamDecoder.h`, `lib/sound/JingleDownloader.h`, `lib/sound/StreamingSoundPlayer.h`, `src/I2sSpeaker.h`, `src/I2sSpeaker.cpp`, `test/test_jingle_download/test_jingle_download.cpp`, `test/test_sound_player/test_sound_player.cpp`, `test/test_buffered_sample_output/test_buffered_sample_output.cpp`, `test/mocks/JingleDownloadFakes.h`, `test/mocks/SpeakerFakes.h`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) **les GPIO 4, 5 et 6 sont des lignes du bus RGB de la dalle que `main.cpp` configure** (CrowPanel 5″ de la décision #1, `pin_d10`, `pin_d5`, `pin_d6`) : le brochage ne vaut que pour l'Advance 5.0, `Begin` ne doit pas être appelé sur la carte actuelle ; (2) volume à 100 %, constante à régler au smoke (choix d'Olivier) : en pourcentage entier, arrondi vers zéro, sans gain au-delà de 100 ; (3) la fin d'un son est lue à la fin du tampon, pas du DMA (jusqu'à 128 ms à 16 kHz) ; (4) mono sur le canal gauche seul (`ONLY_LEFT`), sans savoir ce que lit l'amplificateur ; (5) un échec en route (`Failed`) laisse jouer ce qui attend déjà dans la sortie, comme une fin ; (6) un haut-parleur qui ne prend plus rien bloquerait la file (aucun délai de vidange) ; (7) tailles du tampon et du DMA non mesurées ; (8) le build `esp32` n'est pas exécuté dans l'espace de la session (registre PlatformIO refusé) : le job `esp32-build` fait foi ; (9) le numéro #184 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (câblage, activation de l'amplificateur, smoke test), le passage à l'Advance, ou un son haché, coupé ou bloqué à l'écoute.

## #185 — fix(sound): fail a jingle whose http header line is too long

**Date** : 2026-12-13. **Contexte** : `HttpResponseReader` (#181) ajoutait chaque octet de la ligne de statut ou d'en-tête à `line` sans limite, et `WiFiHttpStream::Advance` lit tout ce que `available()` rend : un serveur qui envoie une ligne sans fin faisait grossir le tas (dette « Son d'une `url` : ligne d'en-tête HTTP sans plafond », soldée ici).

**Décision** (recommandation retenue par Olivier, non validée fermement : à challenger) —
- **Plafond** : 1 024 octets par ligne, constante nommée `maxLineBytes`, le même pour la ligne de statut et pour les en-têtes ; le CR final n'est pas compté (1 024 octets passent, 1 025 échouent).
- **Dépassement** : la réponse devient illisible (`Failed`, `Status()` rend `failedStatus`, aucun octet de corps), comme `Transfer-Encoding` (#181, constat 22), donc le silence (CA-8) ; dès lors plus aucun octet n'est accumulé : `line` ne dépasse jamais 1 025 octets.
- **Pas de borne** sur le nombre de lignes ni sur la taille totale de l'en-tête (YAGNI) : rien n'est gardé d'une ligne finie, le délai de 10 s (#178) coupe.
- **Adaptateur inchangé** : `WiFiHttpStream::Advance` s'arrête dès que `reader.Status()` a une valeur, `Read` ne rend rien d'une réponse en échec.
- **Tests** (`test_http_stream`, `LongLineTest`, paramétré : ligne de statut ou d'en-tête, avec ou sans CR, morceaux de 1, 7, 1 000, 1 025 octets et d'un coup) : au-delà de la borne (rouge d'abord), à la borne (né vert), et de longues entrées après l'échec ne le défont pas (né vert). Que `line` ne grossisse plus n'est pas observable (membre privé, aucun accesseur ajouté : YAGNI) : seul le comportement après l'échec l'est. Mutants tués à la main : plafond 1 023, plafond 1 025, CR compté, dépassement qui jette la ligne au lieu d'échouer, et, par le test `MakesTheResponseUnreadableWhenAFullLineIsFollowedByMoreThanOneCarriageReturn` (1 024 octets suivis de plusieurs CR ou de `\r\r\n`, né vert), « le CR est accepté à toute longueur une fois la ligne pleine » (20 cas sur 20 rouges).

**Fichiers** : `lib/sound/HttpResponseReader.h`, `test/test_http_stream/test_http_stream.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) 1 024 octets : assez pour un en-tête de Fastify, jamais mesuré sur un vrai hub ; (2) le même plafond pour le statut et les en-têtes ; (3) les lignes d'en-tête nombreuses ne sont pas bornées ; (4) `line` garde au plus 1 024 octets (1 025 avec le CR) après l'échec jusqu'à la destruction du lecteur.

**Condition de réouverture** : un en-tête réel du hub de plus de 1 024 octets, ou un hub qui sert un en-tête sans fin.

## #186 — refactor(game): disarm in one method

**Date** : 2026-12-13. **Contexte** : cinq méthodes de `BuzzerBehavior` (`OnQuestionTitle`, `OnQuestionResult`, `OnGameCompleted`, `OnGameStarted`, `OnTimerEnd`) avaient le même corps, `Disarm()`. La dette « Cinq méthodes `On…` au corps identique » (#103, #143) était arrivée à sa condition de réouverture (`OnGameStarted`). Comportement inchangé.

**Décision** (choix d'Olivier sur la carte de cible du 2026-12-13) —
- `Disarm()` devient publique et remplace les cinq méthodes ; `OnQuestionOpen` l'appelle toujours avant d'armer (#103).
- `HubMessageDispatcher` aiguille les cinq types (`question_title`, `question_result`, `game_completed`, `game_started`, `timer_end`) vers `Disarm()` par `IsDisarming` : un seul `else if` au lieu de cinq.
- Tests : `QuestionBoundaryTest` (paramétré par pointeur de méthode, devenu sans objet) est remplacé par `DisarmTest` ; l'aiguillage de chaque type reste prouvé dans `test_dispatch` (`QuestionBoundaryDisarmsTheBuzzerTest`), où `timer_end` est ajouté aux quatre autres (armé MCQ, armé SPEED, inerte, Éliminé). Mutation constatée : retirer `timer_end` de `IsDisarming` rougit 3 tests.

**Écartés** — garder les cinq méthodes (duplication sans gain) ; nommer la méthode publique d'après le contexte (`OnQuestionBoundary`) : `timer_end` et `game_started` ne sont pas des bornes de question.

**Points à challenger** — (1) `Disarm()` publique expose au code appelant un désarmement sans message, alors qu'avant seuls les types du hub le permettaient ; (2) `IsDisarming` est une liste de chaînes de plus au dispatcher, à côté de la chaîne de `else if`.

**Fichiers** : `lib/game/BuzzerBehavior.h`, `lib/dispatch/HubMessageDispatcher.h`, `test/test_game/test_game.cpp`, `test/test_dispatch/test_dispatch.cpp`, `DEBTS.md` (dette soldée supprimée), `docs/decisions/DECISIONS.md`.

## #187 — chore(sound): switch on the speaker amplifier

> **Modifiée en partie par #249** (2026-12-22) : la séquence d'Elecrow quand 0x30 ne répond pas est reprise au démarrage de l'Advance, 5 s au plus.

**Date** : 2026-12-13. **Contexte** : `I2sSpeaker` (#184) écrit les échantillons, mais l'ampli du haut-parleur de la CrowPanel Advance 5.0 reste éteint : il s'allume par une commande I²C au contrôleur de la carte (STC8H1K28), que la dette « Sortie I²S : brochage de l'Advance 5.0, amplificateur et microSD » laissait ouverte. Source officielle lue : dépôt Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 au commit `a4aed2fcdb55cde8bd1eea12e613b32b6265ef0a` : [`readme.md`](https://github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480/blob/a4aed2fcdb55cde8bd1eea12e613b32b6265ef0a/readme.md) (« Version update points » : V1.1, 0x17 allume le haut-parleur et 0x18 le coupe ; V1.2 et V1.3, autre jeu de commandes), [`lesson-02/OnlineAudio_large.ino`](https://github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480/blob/a4aed2fcdb55cde8bd1eea12e613b32b6265ef0a/example/V1.2_and_V1.3/Arduino/lesson-02/OnlineAudio_large/OnlineAudio_large.ino) (`Wire.begin(15, 16)`, 248 envoyé à 0x30, « 248 : Turn on the speaker »), [`lesson-10/Mic_Record_5s_Playback.ino`](https://github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480/blob/a4aed2fcdb55cde8bd1eea12e613b32b6265ef0a/example/V1.2_and_V1.3/Arduino/lesson-10/Mic_Record_5s_Playback/Mic_Record_5s_Playback.ino) (248 « Unmute the on-board amplifier », 249 « Mute », succès = `endTransmission() == 0`, haut-parleur sur le canal droit). Code dormant : rien dans `main.cpp`, ni `setup()` ni `loop()`.

**Décision** (choix d'Olivier du 2026-12-13) —
- **Cible** : cartes V1.2 et V1.3 seulement : commande d'allumage **248** (0xF8), contrôleur à l'adresse **0x30**, bus I²C **SDA GPIO 15, SCL GPIO 16** (partagé avec le toucher GT911, 0x5D). Aucune constante de la V1.1.
- **Allumé une fois** : la coupure (249) entre deux sons n'est pas codée (YAGNI) : dette « Ampli du haut-parleur : jamais coupé hors lecture ».
- **Échec reporté d'office** (démarrage, hors partie jouée) : un contrôleur qui ne répond pas (NACK, `endTransmission() != 0`) fait échouer l'allumage, sans réessai ni journal imposé (US-FW-021 CA-13, constat 2).
- **Port** `BoardController` (`lib/sound/BoardController.h`, `bool Send(uint8_t command)`) ; **logique** `SpeakerAmplifier` (`lib/sound/SpeakerAmplifier.h`) : `SwitchOn()` envoie la constante privée `switchOnCommand` (248) une fois et rend la réponse du port. **Adaptateur** `WireBoardController` (`src/`) : `Begin()` fait `Wire.begin(15, 16)`, `Send` écrit l'octet à 0x30 et rend `endTransmission() == 0` ; rien ne le construit, comme `I2sSpeaker` (tout `src/` est compilé par l'env `esp32`).
- **Canal non corrigé ici** : `I2sSpeaker` écrit `I2S_CHANNEL_FMT_ONLY_LEFT` alors que lesson-10 met le haut-parleur à droite : dette « Sortie I²S : canal gauche seul, haut-parleur sur le canal droit », session suivante prévue.
- **Tests** : nouvelle suite `test_speaker_amplifier` (3 cas, `FakeBoardController` dans `test/mocks/BoardControllerFakes.h`, état plutôt qu'interaction) : la commande 248 envoyée une fois (rouge de compilation : port et classe absents) ; un NACK fait échouer sans réessai (rouge sur valeur : `SwitchOn` rendait vrai) ; un ACK allume (né vert). Mutants tués à la main : réponse niée (2 tests rouges), `false` constant (1), réessai sur NACK `Send(248) || Send(248)` (1). L'adaptateur n'a ni rouge ni mutant (aucun test natif possible) : compilé par le job `esp32-build`.

**Écartés** — les constantes de la V1.1 (0x17, 0x18) : carte non visée ; couper l'ampli entre deux sons (YAGNI tant qu'aucun souffle n'est entendu) ; réessayer ou journaliser l'échec (aucun consommateur, rien câblé) ; la séquence d'Elecrow quand 0x30 ne répond pas (commande 250 puis GPIO 1 bas 120 ms, en boucle : bloquante, et GPIO 1 est une ligne du bus RGB de la dalle de `main.cpp`) ; un port plus large (rétro-éclairage, toucher) sans consommateur ; l'adresse et les broches dans `lib/` (propres à l'adaptateur) ; écrire les deux canaux dans la même session (périmètre).

**Conséquences** — US-FW-021 : statut, CA-13 (critère, preuve, statut), constat 2, sources. `DEBTS.md` : « Sortie I²S : brochage de l'Advance 5.0, amplificateur et microSD » devient « Sortie I²S : brochage de l'Advance 5.0 et microSD » (partie ampli soldée) ; « Sortie I²S : adaptateur jamais exécuté, tampons non mesurés » perd « canal lu par l'amplificateur » ; ajoutées : « Sortie I²S : canal gauche seul, haut-parleur sur le canal droit », « Ampli du haut-parleur : jamais coupé hors lecture », « Ampli du haut-parleur : bus I²C de l'Advance et séquence de démarrage d'Elecrow ». Les exemples officiels d'Elecrow (lesson-02 et lesson-10, même commit) confirment aussi le brochage I²S de #184 (BCLK 5, LRCLK 6, DOUT 4) : la part « source tierce non officielle » de la dette « Sortie I²S : brochage de l'Advance 5.0 et microSD » est soldée (schéma non lu et commutateur DIP restent ouverts), et la dette « bus I²C de l'Advance et séquence de démarrage d'Elecrow » est scindée en quatre dettes courtes. Aucun code atteignable : pas de smoke test.

**Fichiers** : `lib/sound/BoardController.h`, `lib/sound/SpeakerAmplifier.h`, `src/WireBoardController.h`, `src/WireBoardController.cpp`, `src/I2sSpeaker.h`, `src/I2sSpeaker.cpp` (commentaires seuls), `test/test_speaker_amplifier/test_speaker_amplifier.cpp`, `test/mocks/BoardControllerFakes.h`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) le port `BoardController` vit dans `lib/sound/` alors que le contrôleur sert aussi le rétro-éclairage et le toucher : à déplacer s'il gagne un deuxième consommateur ; (2) `SpeakerAmplifier` n'a qu'une ligne : sa valeur est de nommer la commande et sa source, testées en natif ; (3) GPIO 15 et 16 (et 1) sont des lignes du bus RGB de la dalle de la décision #1 : `Begin` ne doit pas être appelé sur la carte actuelle ; (4) aucune carte V1.1 n'est prise en charge ; (5) le build `esp32` n'est pas exécuté dans l'espace de la session (registre PlatformIO refusé) : le job `esp32-build` fait foi ; (6) le numéro #187 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le `feat` du lot C (câblage de l'ampli au démarrage, smoke test), le passage à l'Advance, un souffle ou aucun son à l'écoute.

## #188 — chore(sound): write each sample on both channels

**Date** : 2026-12-13. **Contexte** : `I2sSpeaker` (#184) ouvrait le pilote en `I2S_CHANNEL_FMT_ONLY_LEFT`, alors que l'exemple officiel d'Elecrow pour les cartes V1.2 et V1.3 (lesson-10 `Mic_Record_5s_Playback.ino`) met le haut-parleur sur le canal droit : l'ampli allumé (#187) pouvait ne rien jouer. Dette « Sortie I²S : canal gauche seul, haut-parleur sur le canal droit », annoncée par #187.

**Décision** (cible proposée par la session précédente, acceptée par Olivier le 2026-12-13 : « Enchaînons ») —
- **Les deux canaux** : le pilote s'ouvre en `I2S_CHANNEL_FMT_RIGHT_LEFT` et chaque échantillon mono part sur le gauche et sur le droit. Le port `Speaker` et `BufferedSampleOutput` restent mono, inchangés.
- **Logique en natif** : `WriteOnBothChannels` (`lib/sound/StereoFrames.h`), un gabarit qui reçoit l'écriture de trames (`frames, frameCount` → trames prises) : paquets de 128 échantillons (`StereoChunkSamples`, 512 octets de pile), arrêt au premier paquet que la sortie ne prend pas entier, nombre d'échantillons pris rendu. `I2sSpeaker::TakeWithoutWaiting` lui passe `i2s_write` (délai 0, CA-10) ; l'adaptateur reste sans test natif, compilé par `esp32-build`.
- **Tests** : suite `test_stereo_frames` (4 cas) : deux canaux (rouge de compilation), échantillons pris rendus (rouge sur valeur : tout était rendu), paquets dans l'ordre (rouge de compilation : un appel par échantillon avant), arrêt au paquet partiel (né vert, `spec:`). Mutants tués à la main : canal droit à 0 (1 test), `break` retiré (boucle sans fin, deux tests ne rendent pas), `written < chunk` devenu `written == 0` (tué par le seul test d'arrêt au paquet partiel, constaté par la revue).

**Écartés** — le canal droit seul, gauche à 0, comme lesson-10 (une carte V1.1, haut-parleur à gauche, resterait muette ; rien ne coûte de plus à doubler) ; un décorateur `Speaker` stéréo (une classe de plus pour un seul consommateur) ; un tampon de 2 × `count` sur le tas ou la pile (taille non bornée) ; un appel du pilote par échantillon.

**Conséquences** — US-FW-021 CA-13 (critère, preuve, statut). `DEBTS.md` : « Sortie I²S : canal gauche seul, haut-parleur sur le canal droit » soldée et supprimée ; « Sortie I²S : adaptateur jamais exécuté, tampons non mesurés » nomme les paquets de 128 parmi les valeurs non mesurées. Les tampons DMA passent de 4 à 8 Kio (trames stéréo), même durée.

**Fichiers** : `lib/sound/StereoFrames.h`, `src/I2sSpeaker.h`, `src/I2sSpeaker.cpp`, `test/test_stereo_frames/test_stereo_frames.cpp`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) l'adaptateur n'est jamais exécuté : le canal réellement audible se juge au smoke du lot C (Advance) ; (2) la fréquence du bus : en `RIGHT_LEFT` le pilote lit `sample_rate` comme fréquence des trames, donc inchangée (non vérifié sur la carte) ; (3) le mutant « `break` retiré » se constate par un test qui ne rend pas (délai d'expiration), pas par un échec net ; (4) le commit de l'adaptateur est préfixé `green:` sans `red:` (aucun test natif possible), `chore:` aurait convenu ; (5) le numéro #188 est à renuméroter si une autre PR l'a pris.

## #189 — chore(sound): switch off the speaker amplifier between sounds

**Date** : 2026-12-13. **Contexte** : l'ampli de l'Advance (#187) était allumé une fois et jamais coupé ; l'exemple officiel d'Elecrow (lesson-10) envoie 249 après chaque lecture contre le souffle (dette « Ampli du haut-parleur : jamais coupé hors lecture »).

**Décision** (trois cartes tranchées par Olivier le 2026-12-13) —
- **Un décorateur de `SoundPlayer`** : `AmplifiedSoundPlayer` (`lib/sound/`) enveloppe le lecteur de la file ; `StreamingSoundPlayer` et la file ne changent pas. `SpeakerAmplifier` gagne `SwitchOff` (249, sans réessai).
- **Allumage avant chaque son** : `Play` et `PlayUrl` allument l'ampli s'il ne l'est pas, puis lancent le son ; un son qui ne démarre pas (CA-8) le dit tel quel.
- **Coupure à 150 ms** : un tour `Advance()` qui voit le lecteur muet note l'heure ; 150 ms plus tard (`Clock`, par différence), l'ampli est coupé. Un son demandé entre-temps arrête le compte et garde l'ampli allumé. Valeur déduite des 128 ms du DMA à 16 kHz, non mesurée.
- **NACK** : à l'allumage, le son joue quand même et le son suivant retente ; à la coupure, l'ampli est dit coupé, jamais recoupé.
- **Tests** : suite `test_amplified_sound_player` (17 cas, son propre `main`) et deux cas de `test_speaker_amplifier`.

**Écartés** — la coupure dans `StreamingSoundPlayer` (une classe de plus à tout faire) ; dans `SpeakerAmplifier` (commande I²C et politique mêlées) ; couper dès la fin (queue de 128 ms coupée net) ; un délai de 500 ms (souffle gardé plus longtemps) ; renoncer au son si l'ampli ne répond pas (un contrôleur muet tairait tous les sons).

**Conséquences** — US-FW-021 CA-13 (critère, preuve). `DEBTS.md` : « jamais coupé hors lecture » remplacée par « politique de coupure jamais entendue ».

**Fichiers** : `lib/sound/AmplifiedSoundPlayer.h`, `lib/sound/SpeakerAmplifier.h`, `test/test_amplified_sound_player/`, `test/test_speaker_amplifier/`, `docs/specs/US-FW-021-sons.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) `Advance()` n'est appelé par personne : le câblage dans `loop()` est dormant ; (2) le délai de 150 ms n'est pas mesuré ; (3) la coupure ne lit que `IsPlaying()` : un son arrêté par `Stop` coupe l'ampli aussi après 150 ms ; (4) la suite `test_amplified_sound_player` a ses deux tests de reprise du compte et de NACK en `red:` ; le reste est né vert (`spec:`), (5) le numéro #189 est à renuméroter si une autre PR l'a pris.

## #190 — chore(rendering): configure the screen of the CrowPanel Advance

> **Modifiée en partie par #249** (2026-12-22) : la dalle de l'Advance passe à 16 MHz, polarités 0 (exemple LovyanGFX d'Elecrow) au lieu de 18 MHz, polarités 1.

**Date** : 2026-12-13. **Contexte** : le son de l'Advance est prêt pour Noël, l'écran est le dernier obstacle pour démarrer sur la nouvelle carte (seul le Basic existe aujourd'hui). Source officielle lue : Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480, commit a4aed2f, `example/V1.2_and_V1.3/PlatformIO` (le brochage est identique de V1.0 à V1.3 ; seuls les timings changent).

**Décision** (trois cartes tranchées par Olivier le 2026-12-13) —
- **Un profil de dalle en données** : `RgbPanelProfile` (`lib/rendering/`), avec `RgbPanelProfiles::Basic` (le câblage de l'ancien `LGFX`, caractérisé) et `RgbPanelProfiles::Advance` (bus 16 bits, DE 42, VSYNC 41, HSYNC 40, PCLK 39, 18 MHz, polarités 1, `pclk_idle_high` 1). `src/Lgfx.h` recopie le profil dans LovyanGFX sans autre logique ; `main.cpp` lit la taille du profil.
- **Choix de la carte à la compilation** : l'env `esp32-advance` (étend `esp32`, `-DBOARD_CROWPANEL_ADVANCE`, flash 16 Mo, même table de partitions) ; `esp32` reste le Basic. La CI construit les deux.
- **Timings V1.2/V1.3** (pas ceux, plus rapides, du pilote d'usine V1.0/V1.1 : 21 MHz, polarités 0).
- **`use_psram` laissé au défaut** de LovyanGFX 1.3.0 (2, PSRAM seule, comme le Basic) : l'exemple Elecrow écrit 1, que le source de LovyanGFX dit « unimplemented ».
- **Tests** : suite `test_rgb_panel_profile` (son propre `main`) : Basic et Advance (broches, timings, taille), vingt broches distinctes par dalle, aucune broche de l'Advance sur l'I²C (15, 16, décision #187) ni l'I²S (4, 5, 6, décision #184).

**Écartés** — deux en-têtes `LGFX` sous `#if` (rien de prouvé en natif) ; les timings 21 MHz de V1.0/V1.1 ; le rétro-éclairage par I²C dans la même PR (une PR, un sujet) ; `use_psram = 1` ; un contrôle de compilation qui refuse le bouton du Basic sur l'Advance (la CI de l'env n'aurait plus rien prouvé).

**Conséquences** — `DEBTS.md` : « Configuration de la dalle (`LGFX`) dans `main.cpp` » soldée et supprimée ; trois dettes nouvelles (dalle jamais allumée et bounce buffer absent ; rétro-éclairage, tactile et bouton encore ceux du Basic ; timings V1.0/V1.1 et flash 16 Mo). Aucun CA d'US touché.

**Fichiers** : `lib/rendering/RgbPanelProfile.h`, `src/Lgfx.h`, `src/main.cpp`, `platformio.ini`, `.github/workflows/ci.yml`, `test/test_rgb_panel_profile/`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

**Points à challenger** — (1) `src/Lgfx.h` et l'env `esp32-advance` ne sont prouvés que par la CI (build) : `pio` est indisponible en session, seule une doublure de l'API LovyanGFX a servi à un contrôle de syntaxe ; (2) `pclk_active_neg` et `de_idle_high` de l'Advance ne sont pas écrits dans le pilote Elecrow : ce sont les défauts de LovyanGFX 1.3.0 (1 et 0), `pclk_active_neg` 1 étant aussi dans le `main.cpp` de l'exemple ; (3) l'exemple V1.2/V1.3 abandonne LovyanGFX pour l'affichage (ESP-IDF, deux tampons, bounce buffer) : la dalle pourrait montrer des lignes corrompues ; (4) l'env `esp32-advance` compile mais n'est pas utilisable en jeu : tactile, bouton (GPIO 38 = B4) et rétro-éclairage (GPIO 2) sont ceux du Basic ; (5) le numéro #190 est à renuméroter si une autre PR l'a pris.

## #191 — refactor(rendering): remove the default arguments of ScreenFor

**Contexte** — `ScreenPresenter::ScreenFor` avait quatre paramètres par défaut (`buzzerBuzzed`, `retainedOpening`, `retainedQuestionHeader`, `buzzerUsername`) pour ne pas toucher une cinquantaine de sites de test (décisions #114, #132, #147). Un appelant de production qui en oublierait un aurait compilé : « Question terminée » à un joueur qui a buzzé, titre vide à un `buzz_unlocked`. Dette « Paramètres par défaut sur `ScreenFor` ».

**Choix** — la signature de production n'a plus aucun défaut : un appel qui omet un argument ne compile plus. Un seul appelant de production (`LcdRenderer::Apply`), qui passait déjà les six. Comportement observable inchangé.

**Tests** — `test_tappable_zones` passe les six arguments. `test_screen_presenter` nomme ses essais par une aide locale `ScreenOf(presenter, message, questionArmed, …)` qui porte les valeurs « rien retenu » ; les défauts sont donc confinés aux essais, où un oubli est sans risque (l'essai nomme ce qui compte pour lui).

**Écartés** — passer les six arguments aux 67 sites de `test_screen_presenter` (bruit qui noie ce que chaque essai prouve) ; la structure de contexte (dette « six paramètres positionnels », pas séparé : un `refactor` à part).

**Conséquences** — `DEBTS.md` : dette « Paramètres par défaut sur `ScreenFor` » soldée et supprimée ; la dette « six paramètres positionnels » mise à jour (plus de défaut). Aucun CA d'US touché, pas de smoke test.

**Fichiers** : `lib/rendering/ScreenPresenter.h`, `test/test_screen_presenter/test_screen_presenter.cpp`, `test/test_tappable_zones/test_tappable_zones.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) l'aide `ScreenOf` rétablit des défauts dans les essais : choix de lisibilité, à contester ; (2) pas de `red:` possible, le « rouge » est un échec de compilation de l'appel qui omet un argument (constaté à la main, non gardé par un test) ; (3) numéro #191 à renuméroter si une autre PR l'a pris.

## #192 — refactor(rendering): group the parameters of ScreenFor

**Contexte** — `ScreenPresenter::ScreenFor` prenait six paramètres positionnels (`message`, `questionArmed`, `buzzerBuzzed`, `retainedOpening`, `retainedQuestionHeader`, `buzzerUsername`) : deux `bool` et deux chaînes voisins, qu'un appel pouvait permuter sans erreur de compilation. Dette « six paramètres positionnels », laissée par la décision #191.

**Choix** — `ScreenFor(message, context)` : le message reste à part (ce qui arrive), les cinq autres valeurs (ce que le renderer sait déjà) forment `ScreenContext`, structure agrégat de `lib/rendering/ScreenPresenter.h`, sans valeur par défaut (le retrait des défauts de la décision #191 est conservé). `LcdRenderer::Apply` construit le contexte à chaque message ; ses champs `retainedOpening` et `retainedQuestionHeader` restent où ils sont. Comportement observable inchangé.

**Tests** — aucun nouveau : les 37 + 115 + 126 essais de `test_screen_presenter`, `test_tappable_zones` et `test_lcd_renderer` prouvent l'inchangé ; seuls les appels changent (aide `ScreenOf`, trois sites de `test_tappable_zones`).

**Écartés** — rendre `LcdRenderer` propriétaire d'un `ScreenContext` mis à jour sur place (déplace l'état retenu, plus gros que la dette) ; des valeurs par défaut dans la structure (rouvre la dette de #191) ; un constructeur ou des noms de champs à l'appel (`.questionArmed =`, extension GCC en C++17).

**Conséquences** — `DEBTS.md` : dette « six paramètres positionnels » soldée et supprimée. Aucun CA d'US touché, pas de smoke test.

**Fichiers** : `lib/rendering/ScreenPresenter.h`, `lib/rendering/LcdRenderer.h`, `test/test_screen_presenter/test_screen_presenter.cpp`, `test/test_tappable_zones/test_tappable_zones.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) l'initialisation positionnelle `ScreenContext{a, b, c, d, e}` garde le risque de permutation de deux `bool` ou de deux chaînes à l'appel : la structure nomme les champs à la lecture mais pas à l'appel ; (2) pas de `red:` possible (refactor, signature changée, le « rouge » est la compilation) ; (3) `ScreenContext` est construit par valeur à chaque message : une copie de `retainedOpening` et des deux chaînes, là où les anciens paramètres passaient par `const&` (sans effet de comportement ; une référence serait possible si le coût gêne l'ESP32) ; (4) numéro #192 à renuméroter si une autre PR l'a pris ; (5) `pio` indisponible : tests natifs compilés à la main (g++ + googletest), `test_connection` seulement en `-fsyntax-only`, la CI fait foi.

## #193 — fix(rendering): keep %, € and … on the line of their number

**Contexte** — US-FW-008 CA-4 (décision #51) : un mot fait seulement de `? ! : ; » )` ne commence pas une ligne. « 50 % », « 10 € » et « Quoi … » séparent le signe du nombre par une espace (typographie française) : le signe pouvait donc ouvrir la ligne suivante. Dette « Ponctuation `%` `€` `…` isolés » (constat reporté depuis #51), faisable sans l'Advance.

**Choix** — d'Olivier (carte du 2026-12-13) : exactement `%`, `€` et `…`, sans `°`, `”` ni monnaies étrangères (YAGNI tant qu'aucun texte réel n'en a besoin). `TextLayout::IsClosingPunctuation` les ajoute à sa liste ; la règle est celle des autres signes (le mot précédent suit le signe, sauf s'il est seul sur sa ligne ou si les deux ne tiennent pas ensemble). Un signe collé à son mot (« 50% », « alors… ») reste un seul mot : inchangé. Pas de smoke test (choix d'Olivier) : mise en page pure, prouvée en natif.

**Tests** — `TextLayoutWrapTest.PercentEuroAndEllipsisShouldFollowTheWordBeforeThemToTheNextLine` (un essai par signe, `red:` constaté avant le `green:`).

**Conséquences** — CA-4 de US-FW-008 étendu ; constat reporté et dette de `DEBTS.md` supprimés.

**Fichiers** : `lib/rendering/TextLayout.h`, `test/test_text_layout/test_text_layout.cpp`, `docs/specs/US-FW-008-afficher-des-textes-lisibles.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `…` isolé en début de phrase (« … et alors ») garde la règle de l'ancre : sans mot avant lui, aucun effet ; (2) un signe collé à un mot isolé par une espace (« 50 %. ») n'est pas un mot de signes seuls : inchangé ; (3) `pio` indisponible, test natif compilé à la main (g++ + googletest), la CI fait foi.

## #194 — fix(input): exclude the right and bottom edges of the touch zones

**Contexte** — `TouchZoneReader::DeduceButton` comptait `x <= right` et `y <= bottom`, alors que `TappableZonesScreen` pose `right = x + largeur` et `bottom = y + hauteur` (bornes exclusives). Le pixel de jonction de deux zones voisines (x = 400, y = 300) appartenait aux deux : la première de la liste (A avant B, A avant C) l'emportait, alors que le dessin le donne à la seconde. Dette relevée avec les essais de #73.

**Choix** — `left ≤ x < right` et `top ≤ y < bottom` : chaque pixel a au plus une zone, le bord commun va à la zone de droite ou du dessous. Aucun pixel de la dalle n'est perdu (B finit à x = 799, D à y = 479).

**Tests** — `test_touch_zone_reader` : les deux essais de bord droit et bas s'inversent (`Unknown`), deux essais « juste dedans » (109, 119) et deux essais de bord commun ; `test_tappable_zones` : les jonctions de la grille 2×2. `red:` constaté (4 échecs), mutant « bords inclus » tué par l'essai de grille.

**Conséquences** — US-FW-001 CA-3 réécrit ; dette de `DEBTS.md` supprimée. Un pixel sur 800 ne se vise pas au doigt : pas de smoke test (choix d'Olivier, 2026-12-13).

**Fichiers** : `lib/input/TouchZoneReader.h`, `test/test_touch_zone_reader/test_touch_zone_reader.cpp`, `test/test_tappable_zones/test_tappable_zones.cpp`, `docs/specs/US-FW-001-detecter-un-appui.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) un point sur x = 800 ou y = 480 (hors dalle) n'a plus de zone : le GT911 ne rend pas ces valeurs ; (2) le contrat « bord exclu » repose sur la convention `x + largeur` de `TappableZonesScreen`, qui reste le seul fabricant de zones.

## #195 — refactor(rendering): write the three-place cap once

**Contexte** — Le plafond de trois places (podium, classement intermédiaire) était écrit quatre fois : `ScreenPresenter::PodiumStepCount`, `PodiumLayout::ColumnCount`, `RankingLayout::PlaceCount` et la taille de `Palette::PlaceColors`, reliés par trois `static_assert` (décision #157). Le 3 restait écrit quatre fois.

**Choix** — `Palette::PlaceCount = 3`, à côté de `PlaceColors` qui en prend la taille (`std::array<uint32_t, PlaceCount>`). `ScreenPresenter` et `RankingLayout` le lisent, `PodiumLayout::ColumnCount` en est la conversion en `int`. Les trois `static_assert` disparaissent : le type du tableau porte déjà le lien. Comportement inchangé, pas de smoke test.

**Tests** — un essai `ThreePlacesHaveOneColorEach` (`spec:`, né vert : mutant « `PlaceCount = 4` » tué ; placé avant `main`) ; les essais de rendu existants (podium, classement, présentateur) passent inchangés.

**Conséquences** — dette « Plafond de trois places écrit quatre fois » supprimée de `DEBTS.md`.

**Fichiers** : `lib/rendering/Palette.h`, `lib/rendering/PodiumLayout.h`, `lib/rendering/RankingLayout.h`, `lib/rendering/ScreenPresenter.h`, `test/test_palette/test_palette.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) la constante vit dans `Palette` (près des couleurs de place) plutôt que dans un en-tête dédié : un seul fichier de plus évité, mais la palette porte un nombre de places ; (2) la table `PodiumLayout::Places` écrit toujours trois entrées (colonne, hauteur de marche), propres au dessin du podium : un 4e rang exigerait de toute façon sa géométrie ; (3) le « avec `RankingRow` » de l'ancienne dette n'a pas été repris : `RankingRow` ne porte pas le plafond ; (4) `pio` indisponible, tests natifs compilés à la main (g++ + googletest 1.14), la CI fait foi.

## #196 — refactor(rendering): name the 30 px font

**Contexte** — L'indice 2 (Oswald 30 px, la plus petite des trois polices de `GfxScreen` : 0 = 48 px, 1 = 38 px, 2 = 30 px) était un littéral recopié : `GfxScreen` (`barFontSize`, `statusBannerFontSize`, `podiumNameFontSize`, `rankingFontSize`), `QuestionTitleLayout::PillFontSize`, `ChoiceCardLayout::SmallLetterFontSize` et les tests qui le mesurent « comme `GfxScreen` ». Rien ne reliait ces 2 entre eux ni à la police.

**Choix** — `GfxFonts::Oswald30` (`lib/rendering/GfxFonts.h`, `inline constexpr int`, en-tête dédié comme `Palette.h` et `ScreenModel.h`) ; tous les sites le lisent. Seul le 30 px est nommé (YAGNI, tranché par l'orchestrateur) : les indices 0 (48 px) et 1 (38 px) restent écrits là où ils servent (`GfxScreen::UseFont(0)`, `UseFont(1)`, `labelFontSize`, `BuzzSentScreen::LabelFontSize`, `LargeLetterFontSize`). On les nommera si une mise en page de `lib/` en dépend de la même façon. Les `PodiumLayout layout{measurer, 0}` des tests (mesureur à une seule police) ne sont pas ce 30 px par indice : intacts.

**Tests** — `test_gfx_fonts` (`red:` constaté : en-tête absent, puis `green:`) : `RealFonts::Three()` mesure à `GfxFonts::Oswald30` comme `RealFonts::Oswald30()` seule (interligne et largeur d'un texte d'exemple), et plus étroit que les indices 1 et 0. Mutants `Oswald30 = 1` et `Oswald30 = 0` tués. Les autres essais passent inchangés.

**Conséquences** — dette « Indice de la police de 30 px écrit plusieurs fois » supprimée de `DEBTS.md`. Comportement inchangé (mêmes valeurs, aucun dessin touché) : pas de smoke test. `GfxScreen.h` n'est compilé que pour l'`esp32` : contrôle de syntaxe seulement (voir la PR).

**Fichiers** : `lib/rendering/GfxFonts.h`, `lib/rendering/QuestionTitleLayout.h`, `lib/rendering/ChoiceCardLayout.h`, `src/GfxScreen.h`, `test/test_gfx_fonts/test_gfx_fonts.cpp`, `test/test_text_layout/test_text_layout.cpp`, `test/test_question_title_layout/test_question_title_layout.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `PillFontSize` et `SmallLetterFontSize` gardent leur nom de rôle (ils valent `GfxFonts::Oswald30`) plutôt que d'être remplacés : les tests et `LetterFontSizeFor` les lisent ; (2) `GfxScreen::UseFont` et `TextLayout` (la plus petite taille = nombre de polices − 1) ne lisent pas la constante : ils ne désignent pas « le 30 px » mais « la dernière police » ; (3) `pio` indisponible, tests natifs compilés à la main (g++ + googletest).

## #197 — refactor(rendering): group the resets done on auth_success

**Contexte** — `LcdRenderer::Apply` finissait par deux `if` distincts sur `auth_success` : l'un remettait à zéro la question retenue (`retainedOpening`, `retainedQuestionHeader`), l'autre l'état et les propositions retenues (`buzzedState`, `retainedZonesEraser`), ce dernier aussi sur `question_open` (décisions #26 et #114).

**Choix** — deux méthodes privées nommées par leur sens, `ForgetTheRetainedQuestion` et `ForgetThePreviousQuestionState`, et un seul aiguillage : `question_open` appelle la seconde, `auth_success` appelle les deux. Les commentaires (US-FW-012 CA-7, US-FW-013 CA-6, décision #26) sont déplacés sur les méthodes. Comportement inchangé : mêmes effets, mêmes cas, un message ignoré ne touche rien, la réponse à `auth_refresh` n'arrive pas ici. Pas de smoke test.

**Tests** — aucun test ajouté : chaque remise était déjà éprouvée. Sept mutants joués à la main sur le code d'avant, tous tués : retrait de `retainedOpening.reset()` (`RetainedQuestionTest.AnAuthSuccessForgetsTheQuestion`), de `retainedQuestionHeader.clear()` (`LcdRendererTimeUpHeaderTest.AnAuthSuccessForgetsTheRetainedHeader`), de `buzzedState.Reset()` et de `EraseRetainedZones()` (à `auth_success` seul et à `question_open` seul), remise de la question retenue aussi à `question_open` (`RetainedQuestionTest.*DoesNotReplaceTheQuestionThatABuzzUnlockedBringsBack`), remise sur `buzz_unlocked` (`MessageThatKeepsTheBuzzedStateTest`, `MessageThatKeepsTheRetainedZonesTest`).

**Conséquences** — dette « `LcdRenderer::Apply` : deux remises à zéro sur `auth_success` » supprimée de `DEBTS.md`.

**Fichiers** : `lib/rendering/LcdRenderer.h`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `ForgetThePreviousQuestionState` porte le commentaire de la décision #26 alors que l'`auth_success` l'appelle aussi : le nom dit « question d'avant », vrai pour les deux ; (2) `pio` indisponible, tests natifs compilés à la main (g++ + googletest).

## #198 — chore(rendering): switch on the backlight of the Advance

> **Modifiée en partie par #249** (2026-12-22) : la séquence d'Elecrow quand 0x30 ne répond pas est jouée avant l'allumage du rétro-éclairage.

**Date** : 2026-12-13. **Contexte** : sur la CrowPanel Advance 5.0 (cartes V1.2 et V1.3), le rétro-éclairage ne s'allume pas par le GPIO 2 du Basic (`digitalWrite(2, HIGH)` de `main.cpp`) mais par une commande I²C au contrôleur de la carte (dette « Env `esp32-advance` : rétro-éclairage, tactile et bouton encore ceux du Basic »). Source officielle lue : dépôt Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 au commit `a4aed2f`, `example/V1.2_and_V1.3/Arduino/lesson-03/BigInch_LVGL/BigInch_LVGL.ino` : `Wire.begin(15, 16)`, contrôleur à 0x30, `sendI2CCommand(0); // 0 is the brightest backlight. / 245 backlight off (0-245)` ; si 0x30 ne répond pas, commande 250 puis GPIO 1 tenu bas 120 ms. Aucun CA d'US ne parle du rétro-éclairage : cas de démarrage, hors partie jouée ; aucune US touchée. Code dormant : l'env `esp32-advance` n'est jamais flashé, `main.cpp` et `setup()` sont inchangés.

**Décision** (choix d'Olivier du 2026-12-13) —
- **Logique** `Backlight` (`lib/rendering/Backlight.h`, en-tête seul) : `SwitchOn()` envoie la constante privée `brightestCommand` (**0**, luminosité maximale, commentée par sa source Elecrow) une fois au port `BoardController` et rend sa réponse : faux si le contrôleur n'acquitte pas, sans réessai (comme `SpeakerAmplifier`, décision #187). Calquée sur `SpeakerAmplifier`.
- **Port partagé** : `BoardController` quitte `lib/sound/` pour une nouvelle bibliothèque `lib/board/` (commit `refactor:`, suite verte), puisque le son et l'affichage en dépendent sans dépendre l'un de l'autre (point à challenger (1) de #187). Aucun include à changer : PlatformIO et la compilation manuelle trouvent l'en-tête par son nom.
- **Adaptateur** : `WireBoardController` (`src/`, #187) sert tel quel ; seul son commentaire change.
- **Tests** : nouvelle suite `test_backlight` (3 cas, `FakeBoardController`, état plutôt qu'interaction) : la commande 0 envoyée une fois (rouge de compilation : `Backlight.h` absent) ; un NACK fait échouer sans réessai (rouge de compilation : `SwitchOn` rendait `void` ; vert en dur `return false`) ; un ACK allume (rouge sur valeur). Mutants tués à la main : commande 1 (2 tests rouges), réponse niée (2), `true` constant (1), réessai sur NACK `Send(0) || Send(0)` (1).

**Écartés** — un réglage de luminosité ou l'extinction (245) : aucun consommateur (YAGNI) ; la séquence d'Elecrow quand 0x30 ne répond pas (250 puis GPIO 1 bas 120 ms : bloquante, GPIO 1 sur le bus RGB du Basic) ; câbler l'allumage dans `setup()` maintenant : le bus 15/16 est partagé avec le tactile de l'Advance, alors que le GT911 du Basic ouvre `Wire` sur 19/20 ; garder le port dans `lib/sound/` (le rendu dépendrait du son) ; un port plus large (luminosité, tactile) sans consommateur.

**Conséquences** — `DEBTS.md` : la dette « Env `esp32-advance` : rétro-éclairage, tactile et bouton encore ceux du Basic » devient « rétro-éclairage écrit non câblé, tactile et bouton encore ceux du Basic » et renvoie aux dettes « Ampli du haut-parleur » sur `WireBoardController` (adaptateur jamais exécuté, bus partagé, GPIO 1, 15 et 16 sur le bus RGB du Basic, séquence 250 puis GPIO 1 non reprise), qui valent aussi pour le rétro-éclairage. `platformio.ini` : commentaire de l'env `esp32-advance`. Aucun code atteignable : pas de smoke test.

**Fichiers** : `lib/rendering/Backlight.h`, `lib/board/BoardController.h` (déplacé de `lib/sound/`), `src/WireBoardController.h` (commentaire seul), `test/test_backlight/test_backlight.cpp`, `platformio.ini` (commentaire seul), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `Backlight` n'a qu'une ligne : sa valeur est de nommer la commande et sa source, testées en natif ; (2) `Backlight` vit dans `lib/rendering/` alors qu'il ne rend rien : choisi parce que le rétro-éclairage est de l'affichage, `lib/board/` ne gardant que le port ; (3) la lib `lib/board/` ne contient qu'un en-tête ; (4) le build `esp32` et `esp32-advance` n'est pas exécuté dans l'espace de la session (`pio` indisponible) : le job `esp32-build` fait foi pour le déplacement du port ; (5) le numéro #198 est à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : le câblage du tactile de l'Advance (ouverture du bus 15/16, appel de `SwitchOn` au démarrage), un écran noir ou un NACK du contrôleur au smoke de l'Advance.

## #199 — refactor(rendering): move the backlight next to the board controller

**Date** : 2026-12-13. **Contexte** : le point à challenger (2) de #198 notait que `Backlight` vivait dans `lib/rendering/` alors qu'il ne dessine rien : il envoie une commande au contrôleur de la carte par le port `BoardController`, déjà dans `lib/board/`.

**Décision** (choix d'Olivier du 2026-12-13, carte « lib/board ») — `Backlight.h` passe de `lib/rendering/` à `lib/board/`, à côté du port qu'il utilise. Comportement inchangé : aucune ligne de code modifiée, `#include "BoardController.h"` résolu dans le même dossier, `test_backlight` inchangé et vert.

**Écartés** — `lib/sound` ou `src/` (ni son ni I²C concret) ; une lib `lib/backlight` d'un seul en-tête (YAGNI).

**Conséquences** — `DEBTS.md` : la dette « Env `esp32-advance` » renvoie à `lib/board/`. Le point (3) de #198 (la lib `lib/board/` ne contient qu'un en-tête) n'est plus vrai : elle en contient deux.

**Fichiers** : `lib/board/Backlight.h` (déplacé de `lib/rendering/`), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — `pio` indisponible dans l'espace de la session : le job `esp32-build` et les tests natifs de la CI font foi pour la résolution de l'include.

## #200 — chore(input): prepare the touch screen of the Advance

> **Modifiée en partie par #249** (2026-12-22) : le démarrage attend 0x30 et 0x5D, 5 s au plus, en jouant la séquence d'Elecrow ; un échec ne l'arrête toujours pas.

**Date** : 2026-12-13. **Contexte** : sur la CrowPanel Advance 5.0 (cartes V1.2 et V1.3), le tactile GT911 est à 0x5D sur le bus SDA 15, SCL 16, partagé avec le contrôleur de la carte (0x30), sans expandeur PCA9557 (Elecrow, commit a4aed2f, `lesson-03/BigInch_LVGL/LovyanGFX_Driver.h` : `pin_rst = -1`, `i2c_addr = 0x5D`) ; `main.cpp` lisait encore le GT911 du Basic (bus 19/20, reset par le PCA9557) et allumait le rétro-éclairage par le GPIO 2. Dettes « Env `esp32-advance` » et « Ampli du haut-parleur : bus I²C partagé avec le GT911 ».

**Décision** (choix d'Olivier du 2026-12-13, quatre cartes) —
- **Lecteur** : TAMC_GT911 est gardé pour les deux cartes ; le câblage devient des données, `TouchPanelProfile` (`lib/input/`, `TouchPanelProfiles::Basic` 19/20, 0x5D, reset par l'expandeur ; `Advance` 15/16, 0x5D, sans), testé en natif (`test_touch_panel_profile`). `Gt911TouchReader` reçoit le profil : le Basic fait exactement ce qu'il faisait (`Wire.begin(19, 20)`, séquence PCA9557, `begin()` à l'adresse par défaut 0x5D) ; l'Advance saute la séquence PCA9557 et laisse `ts.begin(0x5D)` rouvrir le bus.
- **Démarrage** : `#ifdef BOARD_CROWPANEL_ADVANCE` dans `main.cpp` (comme `BoardPanel`), sans classe de plus : `boardController.Begin()` (le bus, une fois), `backlight.SwitchOn()`, puis `gt911.Begin()`. Le GPIO 2 du Basic n'est plus écrit sur l'Advance.
- **0x30 muet** : un NACK met une ligne sur le port série et le démarrage continue, sans réessai ni boucle ; la séquence d'Elecrow (commande 250, GPIO 1 bas 120 ms) reste en dette.
- **Bouton** : hors périmètre (GPIO 38 = B4 du bus RGB de l'Advance), en dette, session suivante.

**Écartés** — `Touch_GT911` de LovyanGFX (chemin d'Elecrow, mais remplace TAMC aussi sur le Basic) ; une classe `BoardStartup` (trois appels, rien à prouver : YAGNI) ; la boucle d'attente de 0x30 et 0x5D d'Elecrow (bloque le démarrage).

**Tests** — `test_touch_panel_profile` (`red:` : en-tête absent ; `green:`) : les deux profils. Le câblage de `main.cpp` et le changement de `Gt911TouchReader` (adaptateur) ne sont pas testables en natif : syntaxe de l'adaptateur vérifiée contre des doublures d'`Arduino.h` et `Wire.h` et le vrai `TAMC_GT911.h` 1.0.2 ; le build `esp32` (inchangé en comportement) et `esp32-advance` de la CI fait foi. Pas de smoke test : la carte n'est pas là.

**Conséquences** — `DEBTS.md` : « bus I²C partagé avec le GT911 » supprimée (ordre fixé : bus, rétro-éclairage, tactile) ; « Env `esp32-advance` » réécrite autour du bouton et du démarrage jamais exécuté ; « adaptateur I²C jamais exécuté » et « GPIO 1, 15 et 16 » mises à jour. Comportement du Basic inchangé.

**Fichiers** : `lib/input/TouchPanelProfile.h`, `test/test_touch_panel_profile/test_touch_panel_profile.cpp`, `src/Gt911TouchReader.{h,cpp}`, `src/main.cpp`, `src/WireBoardController.h` (commentaire), `platformio.ini` (commentaire), `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) `Wire.begin(15, 16)` est appelé deux fois sur l'Advance (contrôleur puis `TAMC_GT911::begin`) : sans effet d'après `Wire.cpp` 2.0.17 (avertissement `Bus already started`), à constater sur la carte ; (2) les broches 15/16 sont écrites dans `WireBoardController.cpp` et dans le profil ; (3) sur l'Advance le bouton du GPIO 38 est toujours construit et lu (`pinBuzzReader.Begin()` avant `lcd.init()`, qui reprend la broche pour le bus RGB) ; (4) `Gt911TouchReader` n'a pas de test : le `if (profile.resetThroughExpander)` n'est vu qu'au build.

## #201 — chore(input): read the button of the Advance on GPIO 44

**Date** : 2026-12-14. **Contexte** : sur l'Advance, `main.cpp` lisait encore le bouton du Basic, GPIO 38, qui y est B4 du bus RGB de la dalle (dette « Env `esp32-advance` », point 1, reportée par #200). Le CDC du boîtier (§3.3, Q3) recommandait IO19 (UART1-OUT) ; le 2026-12-09, Olivier a retenu IO44 (RX de l'UART0, prise UART0-IN) parce que le haut-parleur exige le sélecteur sur MIC&SPK, où IO19/IO20 vont au micro. Ce choix n'avait jamais été reporté dans le dépôt.

**Décision** (choix d'Olivier du 2026-12-14, carte « GPIO 44 + CDC réaligné ») — la broche du bouton devient une constante par carte, `ButtonPins` (`lib/input/ButtonPin.h` : `Basic` 38, `Advance` 44), testée en natif (`test_button_pin`). `main.cpp` construit `pinBuzzReader` avec `BoardButtonPin`, choisie par `BOARD_CROWPANEL_ADVANCE` comme `BoardTouch`. `pinBuzzReader.Begin()` (tirage interne) reste après `Serial.begin` : le port série n'émet plus que sur IO43, il ne recevait déjà rien. Le CDC du boîtier (§3.3, Q3) est réaligné sur IO44.

**Écartés** — IO19 (micro, incompatible avec le haut-parleur) ; un champ du bouton dans `TouchPanelProfile` (le bouton n'est pas le tactile) ; un profil « carte » qui regrouperait dalle, tactile et bouton (YAGNI tant que rien d'autre ne le lit).

**Tests** — `test_button_pin` (`red:` : en-tête absent ; `green:`). Le câblage de `main.cpp` n'est pas testable en natif : le build `esp32` (inchangé : 38) et `esp32-advance` de la CI fait foi. Pas de smoke test : la carte n'est pas là.

**Conséquences** — `DEBTS.md` : « Env `esp32-advance` » réécrite (le bouton du GPIO 44 est à constater sur la carte). Comportement du Basic inchangé.

**Fichiers** : `lib/input/ButtonPin.h`, `test/test_button_pin/test_button_pin.cpp`, `src/main.cpp`, `platformio.ini` (commentaire), `hardware/enclosure/CDC-boitier.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) IO44 peut être relié à la puce USB-série de la carte : appui mal lu avec l'USB branché, à constater ; (2) `pio` indisponible dans l'espace de la session : tests natifs lancés avec g++ et googletest 1.14, la CI fait foi pour les builds.

## #202 — docs(specs): specify the debounce of the red button

**Date** : 2026-12-14. **Contexte** : le CDC §3 cite un anti-rebond pour le GPIO du bouton rouge ; le code n'en a pas (dette « Anti-rebond du bouton rouge absent », constat reporté en #44 sans durée ni sens). Trou de partie jouée (buzzer) : tranché par Olivier, session `docs(specs)` avant le code.

**Décision** (trois cartes d'Olivier, toutes sur la recommandation) — (1) **appui immédiat puis fenêtre d'ignorance** (pas de validation après stabilité : aucune latence ajoutée au buzz) ; (2) **30 ms** ; (3) **bouton physique seulement** (le tactile n'a pas de contact mécanique, CA-6 glissement préservé). Précisé dans US-FW-001 CA-9 : la fenêtre court depuis le dernier changement de lecture accepté, appui comme relâchement (les rebonds au relâchement sont le vrai risque d'un faux appui) ; un changement refusé n'est pas mémorisé, la lecture suivante est comparée à l'état accepté ; le temps vient du port `Clock` (US-FW-016 CA-1).

**Écartés** — validation après X ms stables (latence) ; fenêtre sur le tactile ; 10 ms (marge juste) et 50 ms (ignore un second appui volontaire rapide).

**Conséquences** — US-FW-001 : CA-9 ajouté, statut et constats reportés ; `DEBTS.md` : dette réécrite, ouverte jusqu'au code ; `docs/specs/README.md` et US-FW-016 mis à jour. Code : session suivante `feat(input): ignore the bounces of the red button` (`chore` si câblé en code dormant sur le Basic : à trancher alors, le bouton du Basic est utilisé).

**Fichiers** : `docs/specs/US-FW-001-detecter-un-appui.md`, `docs/specs/README.md`, `docs/specs/US-FW-016-animer-lecran.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) la fenêtre qui court aussi depuis le relâchement est un ajout de ma part, non demandé par les cartes ; (2) un nouvel appui volontaire < 30 ms après un relâchement est compté avec un retard (fin de fenêtre), jamais perdu s'il est tenu ; (3) 30 ms est une valeur de départ, aucun rebond n'a été mesuré ; (4) comportement actuel du code inchangé : docs seul.

## #203 — feat(input): ignore the bounces of the red button

**Date** : 2026-12-14. **Contexte** : CA-9 d'US-FW-001 (décision #202) était spécifié, non codé. `physicalButtonReader` est câblé dans `loop()` (GPIO 38 du Basic) : le code est atteignable, donc `feat` et non `chore`.

**Décision** (choix d'implémentation, non observable) — un décorateur `DebouncedButtonReader` enveloppe `PhysicalButtonReader` (port `Clock`, `ButtonDebounce::WindowMilliseconds` = 30) ; `ButtonPressDetector` et le chemin tactile restent inchangés, `main.cpp` passe `ArduinoClock` au décorateur du seul bouton rouge. Tests natifs sur `FakeClock` : rebonds à l'appui et au relâchement, appui tenu, nouvel appui après la fenêtre, appui tenu à la fin de la fenêtre, débordement de l'horloge, premier appui juste après la mise sous tension, tactile non filtré. Sans smoke : le bouton n'est pas branché sur le Basic (choix d'Olivier).

**Conséquences** — dette « Anti-rebond du bouton rouge absent » supprimée ; nouvelle dette : fenêtre de 30 ms à constater sur le microrupteur de l'Advance. US-FW-001 : CA-9 implémenté.

**Fichiers** : `lib/input/DebouncedButtonReader.h`, `src/main.cpp`, `test/test_press_detector/test_press_detector.cpp`, `docs/specs/US-FW-001-detecter-un-appui.md`, `docs/specs/US-FW-003-buzzer-sur-une-question-de-rapidite.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le filtre vit dans un décorateur de `ButtonReader` plutôt que dans `ButtonPressDetector` : le détecteur ne connaît pas le temps, le tactile n'est pas touché ; (2) la fenêtre court depuis le premier changement accepté, y compris le tout premier depuis la mise sous tension ; (3) `main.cpp` n'est pas compilé ici (pas de `pio`), la CI compile l'env `esp32` ; (4) sept tests de la fixture sont nés verts (`spec:`) : mutations tuées (`>=` en `>`, `>= 29`, retrait de `hasAcceptedChange`, différence non signée remplacée, lecture brute rendue) ; survivante équivalente : différence castée en `(long)` (identique tant que la fenêtre est courte).

## #204 — refactor(rendering): write the side band of the screens once

**Date** : 2026-12-14. **Contexte** : la bande latérale (marge de 12 px, 776 px sur une dalle de 800) était écrite deux fois : `PodiumLayout` (`BandX = 12`, `BandWidth = 776`) et `RankingLayout` (`RowX = 12`, `PanelWidth = 800`, `RowWidth = PanelWidth - 2 * RowX`). Rendu inchangé : pas de smoke.

**Décision** (choix de session, non dicté par le CDC) —
- **`ContentBand`** dans `ScreenModel.h`, à côté de `HeaderBand` : `PanelWidth = 800`, `SideMargin = 12`, `Width = PanelWidth - 2 * SideMargin` (776). `PodiumLayout::BandX`/`BandWidth` et `RankingLayout::RowX`/`RowWidth` gardent leurs noms et en sont les alias ; `RankingLayout::PanelWidth` (sans lecteur) disparaît. Valeurs, colonne de 250 px du podium et colonne du nom de 566 px inchangées.
- **Largeur de dalle** : pas de source existante utilisable depuis `lib/rendering` sans passer par `src/` (`RgbPanelProfile.h` porte 800 en littéral dans chaque profil, sans constante) : `ContentBand::PanelWidth` est la seule lecture de la mise en page, les autres 800 sont nommés en dette (« Largeur de dalle 800 écrite à plusieurs endroits »). Sites : `RgbPanelProfiles::Basic` et `Advance` (`RgbPanelProfile.h`, champ largeur), `Gt911TouchReader` (`TouchProjection{{0, 0}, {800, 480}}`, `src/Gt911TouchReader.h`), `PanelWidth` de `test_text_layout`, `BandWidth` de `test_question_title_layout` ; `src/main.cpp` lit `BoardPanel.width`.
- **Autres recopies de 12/776** : aucune dans `src/` (les 12 de `GfxScreen` sont d'autres grandeurs : écart de la coche, rayon des marches, coins) ni dans le reste de `lib/` ; les tests gardent les littéraux de la spec. Aucune dette de la bande n'existait dans `DEBTS.md` : rien à retirer.
- **Tests** : `ContentBandTest.TheBandIs776PixelsWideBetweenTwoMarginsOf12PixelsOnAPanelOf800` (rouge : `ContentBand` absent, erreur de compilation ; vert : la struct), qui épingle 800/12/776 ; la lecture partagée est prouvée par ce pin et par les tests à littéraux déjà présents des deux mises en page (podium : 12 et 776, colonnes de 250 px ; classement : 12, 776, colonne du nom de 566 px). Deux tests `TheBandIsTheSharedSideBandOfTheScreens` / `TheRowsAreTheSharedSideBandOfTheScreens` (`ContentBand::X == Layout::X`) avaient été écrits puis retirés : tautologiques, car muter `SideMargin` déplace les deux côtés ensemble et ils restent verts ; ils ne tuaient aucun mutant que les tests à littéraux ne tuent déjà.
- **Mutants** (à la main, production restaurée) — tués : `SideMargin` 13 (le pin de `ContentBand` et les tests à littéraux des deux mises en page ; pas un test « bande partagée », retiré), `PanelWidth` 801 (tests de largeur, de colonne et de nom), `BandX = 11`, `RowWidth = 775` (écrits en dur à une autre valeur). Survivants inévitables : **le littéral réécrit à la même valeur** (`BandX = 12`, `BandWidth = 776`, `RowX = 12`, `RowWidth = 776`) : indiscernable de la lecture par une valeur, aucun test ne peut le tuer ; seule la lecture du code la garantit, comme #171.

**Écartés** — dériver `PanelWidth` de `RgbPanelProfile.h` (littéral dans deux profils, et `lib/rendering` ne lit pas `src/`) ; faire lire la largeur de dalle aux autres sites (hors périmètre, dette) ; `static_assert` dans `lib/` (tautologique).

**Fichiers** : `lib/rendering/ScreenModel.h`, `lib/rendering/PodiumLayout.h`, `lib/rendering/RankingLayout.h`, `test/test_screen_model/test_screen_model.cpp`, `test/test_podium_layout/test_podium_layout.cpp`, `test/test_ranking_layout/test_ranking_layout.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

**Points à challenger** — (1) le nom `ContentBand` et ses champs `SideMargin`/`Width`, et sa place dans `ScreenModel.h` ; (2) `PanelWidth` dans la struct alors qu'il ne vient pas de la dalle réelle ; (3) les survivants du littéral réécrit ; (4) tests natifs lancés par un banc g++ 13 hors dépôt (googletest 1.14.0, ArduinoJson 7.4.3), pas par `pio test -e native` (registre PlatformIO injoignable) ; `test_connection` et `test_deserialization` n'ont pas lié sur le banc ; build `esp32` non exécuté : la CI fait foi ; (5) numéro #204 : à renuméroter si une autre PR l'a pris.

**Condition de réouverture** : la marge latérale ou la largeur de dalle change, ou un troisième écran prend la même bande.

## #205 — refactor(rendering): read the panel width from the board profile

**Date** : 2026-12-14. **Contexte** : la dette « Largeur de dalle 800 écrite à plusieurs endroits » (#204) : `ContentBand::PanelWidth`, `Gt911TouchReader` (`{800, 480}` en deux endroits) et deux tests recopiaient la largeur des profils de dalle. Comportement inchangé : pas de smoke.

**Décision** (choix d'Olivier sur carte de décision, option A) —
- **`BoardPanel`** déplacé de `src/Lgfx.h` vers `lib/rendering/BoardPanel.h` (Advance si `BOARD_CROWPANEL_ADVANCE`, Basic sinon et en test natif). `Lgfx.h` l'inclut ; `lib/rendering` peut désormais le lire sans passer par `src/`.
- `ContentBand::PanelWidth = BoardPanel.width` ; `Gt911TouchReader` lit `BoardPanel.width` et `BoardPanel.height` (projection et construction de `TAMC_GT911`) ; `PanelWidth` de `test_text_layout` et `BandWidth` de `test_question_title_layout` aussi.
- Restent des littéraux voulus : les profils (la source), `test_rgb_panel_profile` (épingle la spec), `ContentBandTest` (800/12/776 de la spec), et les `800, 480` passés en entrée aux tests de `TouchProjection` et de `TappableZonesScreen` (valeurs d'essai, non la dalle).
- **Test** : `BoardPanelTest.TheBoardPanelIsTheBasicOneWithoutTheAdvanceFlag` (rouge : `BoardPanel.h` absent). **Mutant** tué : `ContentBand::PanelWidth = 801` fait échouer `ContentBandTest`.

**Écartés** — `ContentBand` lisant `RgbPanelProfiles::Basic` en dur ; constante de largeur dans chaque profil.

**Fichiers** : `lib/rendering/BoardPanel.h`, `lib/rendering/ScreenModel.h`, `src/Lgfx.h`, `src/Gt911TouchReader.{h,cpp}`, deux tests de mise en page, `test/test_rgb_panel_profile`, `DEBTS.md`.

**Points à challenger** — (1) `Gt911TouchReader` dépend de `BoardPanel` plutôt que de recevoir la taille ; (2) build `esp32` et `esp32-advance` non exécutés ici (pio inaccessible) : la CI fait foi ; (3) tests lancés par un banc g++/googletest hors dépôt.

## #206 — refactor(rendering): read the panel height from the board profile

**Date** : 2026-12-14. **Contexte** : suite de #205 (largeur) : la hauteur 480 de la dalle restait écrite en littéral dans sept tests de mise en page (`test_text_layout` : cinq `480 - …`, `test_screen_presenter` : deux `panelHeight = 480`). Comportement inchangé, tests seulement : pas de smoke.

**Décision** —
- `test_text_layout` : `PanelHeight = BoardPanel.height`, à côté de `PanelWidth` ; `test_screen_presenter` : `panelHeight = BoardPanel.height`. Aucun code de production touché : `main.cpp` et `Gt911TouchReader` lisaient déjà `BoardPanel.height`, et `lib/` n'écrit plus 480.
- Restent des littéraux voulus (comme #205) : les profils, `test_rgb_panel_profile`, et les `800, 480` d'entrée de `TouchProjection`, `ZoneGrid` et `TappableZonesScreen` (valeurs d'essai, non la dalle).
- **Mutant** : `Basic.height = 481` fait échouer les deux tests de géométrie de `test_screen_presenter` ; les cinq sites de `test_text_layout` y survivent (ajustements de bande qui ne dépendent pas de la valeur exacte), comme `PanelWidth` avant eux : pas de test ajouté, un test qui relirait la même source ne tuerait rien (leçon de #204).

**Points à challenger** — (1) `ZoneGrid(800, 0, 480)` des tests garde ses littéraux : à trancher si on veut aussi les lier à la dalle ; (2) banc g++/googletest hors dépôt (pio inaccessible), la CI fait foi.

## #207 — feat(rendering): blink the highlighted zone of a multiple-choice question

**Date** : 2026-12-14. **Contexte** : première tranche de US-FW-016 (animer l'écran), choisie par Olivier parmi trois cibles (feat clignotement, dette Sonar `compile_commands.json`, README vide). Le port `Clock` existe depuis #203. Visés : CA-1 à CA-4, CA-6, CA-8 ; CA-5 et CA-9 pour la zone en évidence. Hors tranche : les bandeaux « À toi ! » et « Validé », le chrono (CA-7). Smoke : oui, sur le Basic avec le faux hub.

**Choix d'Olivier (cartes, 2026-12-14)** —
- **Q1, zones** : la bonne réponse d'un résultat MCQ **et** la zone choisie (appui local, puis `answer_received`), qui passent par le même modèle (`MarkedZonesScreen`). Écarté : la bonne réponse seule (un drapeau de plus pour retirer un comportement que CA-5 demande).
- **Q2, phase éteinte** : la zone est une **carte blanche vive**, comme une proposition d'une question ouverte, distincte de ses voisines estompées. Écarté : estompée comme ses voisines (rien ne la distinguerait). CA-9 disait « l'aspect d'une zone non en évidence », ambigu sous une mise en évidence ; le constat « Teintes du clignotement » (`#4a27d6` éteint) vaut pour les bandeaux.

**Décision (réalisation)** —
- `BuzzerLoop` lit `Clock` une fois au début du tour et donne l'heure à un `ScreenAnimator` après le réseau et les deux `Poll()` (CA-1, CA-2). Rien quand le démarrage ou le réseau est arrêté.
- `RetainingScreen` est l'animateur (CA-3) : il retient le dernier `MarkedZonesScreen` transmis s'il a une zone en évidence ; tout autre écran transmis (coupure comprise, CA-6) met fin au clignotement ; `ScreenUnchanged` n'a aucun effet. Le départ est l'heure du premier `Animate` qui suit l'affichage, donc celle du tour où l'écran est affiché. Phase = (temps écoulé / 500 ms) pair : allumé, impair : éteint, par différence non signée (CA-1, CA-4) ; un redessin seulement quand la phase change (CA-2).
- `Screen::RedrawHighlightedZone(modèle, phase)` est le redessin d'une région (CA-8) : `TappableZonesScreen` le transmet sans toucher aux zones tactiles (CA-4), `GfxScreen` repeint la cellule de la zone du fond puis sa carte (`DrawZone`, extrait de `DrawZones`), sans `fillScreen`. Le fond est repeint d'abord pour que les bords lissés ne se mélangent pas à la phase d'avant.
- `ZoneStyle::For` prend la phase (`BlinkPhase`, par défaut allumée : l'écran statique reste l'état allumé de #128 Q6).
- Choix non observable : le modèle ne porte pas de champ « clignote » (CA-5 parlait de `test_screen_presenter`) ; c'est `RetainingScreen` qui décide d'après la zone en évidence. Nommé en dette.

**Fichiers** : `lib/rendering/{BlinkPhase,ScreenAnimator,Screen,ZoneStyle,RetainingScreen,TappableZonesScreen}.h`, `lib/startup/BuzzerLoop.h`, `src/GfxScreen.h`, `src/main.cpp`, tests `test_zone_style`, `test_retaining_screen`, `test_tappable_zones`, `test_startup`, mocks, `DEBTS.md`, US-FW-016, index des specs.

**Points à challenger** — (1) départ du clignotement pris au `Animate` qui suit l'affichage plutôt qu'une heure passée au `Display` ; (2) l'anti-rebond (#203) lit encore l'horloge lui-même : deux lectures par tour (dette) ; (3) adaptateur `GfxScreen` et câblage sans test natif, build `esp32` non exécuté ici (pio inaccessible) : la CI et le smoke font foi ; (4) le clignotement de la zone choisie repart allumé à `answer_received` (nouvel écran, CA-4), un saut de phase possible à l'œil.

**Après la revue indépendante (même session)** — (1) `BuzzerLoop` n'anime plus l'écran quand le réseau s'est arrêté pendant le tour : l'écran de refus d'un `401` au renouvellement, dessiné hors de `RetainingScreen`, aurait pu être recouvert par la carte d'une phase (CA-6) ; (2) la phase éteinte se peint comme une zone hors évidence (`ZoneStyle`) et la grille des zones est partagée entre le dessin et le redessin (`GfxScreen::ZonesUnderHeader`) : DRY ; (3) CA-9 réécrit avec le choix d'Olivier.

## #208 — feat(rendering): blink the your-turn and validated banners

**Date** : 2026-12-14. **Contexte** : suite de #207 (US-FW-016 : reste de CA-5 et CA-9). Les bandeaux « À toi ! » (`buzz_accepted`) et « Validé » (résultat SPEED) clignotaient fixes, à l'état allumé. Smoke sur le Basic, à jouer au retour d'Olivier.

**Choix d'Olivier (carte, 2026-12-14)** —
- **Coche de « Validé » éteint** : blanche, comme le texte (bandeau `#4a27d6`). Écartés : coche masquée (le texte saute à chaque phase), coche en encre (peu lisible sur violet).
- **Smoke** : un nouveau script dédié aux bandeaux ; le script de #264 reste à jouer tel quel.

**Décision (réalisation)** —
- `BannerStyle::YourTurn(phase)` et `BannerStyle::For(verdict, phase)` : allumé, inchangé ; éteint, fond `#4a27d6`, texte blanc (la coche de « Validé » aussi). « Raté » et « Question terminée » ignorent la phase (CA-5). `StatusBannerStyle::For(screen, phase)` ne change que le bandeau : titre et pied restent fixes.
- `Screen::RedrawBanner` (deux surcharges : `StatusBannerScreen`, `SpeedResultScreen`) est le redessin de la région du bandeau (CA-8) ; `TappableZonesScreen` et `RetainingScreen` le transmettent, `GfxScreen` repeint le fond puis le texte du bandeau de 800 × 60 px sous le bandeau du haut, sans `fillScreen`.
- `RetainingScreen` retient un `std::variant<MarkedZonesScreen, StatusBannerScreen, SpeedResultScreen>` : un seul écran clignote à la fois, le dernier transmis remplace le précédent (CA-4). « À toi ! » est reconnu par `StatusBannerScreen::IsYourTurn()` (nom vide), « Validé » par le verdict `Validated`. Même phase sur l'heure (500 ms), même coupure qui fige (CA-6) que la zone.
- Choix non observable : pas de champ « clignote » dans les modèles (comme #207).

**Fichiers** : `lib/rendering/{BannerStyle,StatusBannerStyle,ScreenModel,Screen,RetainingScreen,TappableZonesScreen}.h`, `src/GfxScreen.h`, tests `test_banner_style`, `test_status_banner_style`, `test_retaining_screen`, `test_tappable_zones`, mocks, `DEBTS.md`, US-FW-016, index des specs.

**Points à challenger** — (1) l'adaptateur `GfxScreen` n'a pas de test natif et n'a pas été compilé ici (pas de `pio` : la CI fait foi) ; (2) tests lancés par un banc g++/googletest hors dépôt, quatre dossiers (`test_connection`, `test_deserialization`, `test_http_token_fetcher`, `test_login_deserialization`) non compilables dans ce banc (ArduinoJson et sources `.cpp`) ; (3) le texte du bandeau est repeint sur un fond plein, mais le rendu partiel sur tampon unique n'est pas vu sur la dalle (smoke).

## #209 — chore(ci): resolve the library includes in the Sonar analysis

**Date** : 2026-12-15. **Contexte** : l'analyse CFamily de `main` (AutoConfig, run 49417132076) laissait 28 des 525 directives `#include` non résolues (score C/C++ 88,6/100), LovyanGFX et WebSockets en tête.

**Choix d'Olivier** : bibliothèques seules plus `customIncludes` ; `compile_commands.json` (framework Arduino) écarté pour cette session.

**Décision (réalisation)** —
- Étape de `native-tests` avant l'analyse : `pio pkg install -e esp32 --skip-dependencies --no-save --library …` télécharge WebSockets 2.7.3 et LovyanGFX 1.3.0 dans `.pio/libdeps/esp32/` sans la plateforme ni la toolchain espressif32 (une vingtaine de secondes au run de la PR). `--no-save` : sans lui, PlatformIO réécrit `platformio.ini`.
- `sonar-project.properties` : `customCIncludes` et `customCppIncludes`, chemins relatifs entre guillemets séparés par une virgule (doc SonarQube Cloud) ; le scanner les résout depuis la racine du projet (journal du run). La garde Sonar (#175) est inchangée : aucune exclusion touchée.
- Pas de cache : les deux paquets pèsent peu, et `.pio/libdeps` n'est pas dans `~/.platformio`.
- Les versions sont écrites deux fois (`ci.yml`, `platformio.ini`) : duplication assumée, nommée en dette.

**Fichiers** : `.github/workflows/ci.yml`, `sonar-project.properties`, `DEBTS.md`.

## #210 — fix(startup): stop the login retries on a non-401 status that cannot recover

> **Remplacée en partie par #211** (2026-12-15) : la reconnexion arrête aussi le login sur un `400` (la dette « la reconnexion réessaie encore un `400` » est soldée).

**Date** : 2026-12-15. **Contexte** : au démarrage seul un `401` arrêtait le login (US-FW-005 CA-5) ; tout autre statut était réessayé toutes les 5 s sans fin (CA-4), y compris un `400` (corps de login mal formé) qui ne se corrigera pas en réessayant. Le buzzer restait sur l'écran d'init, sans explication, jusqu'à un redémarrage manuel (dette « Seul `401` arrête le login »).

**Choix d'Olivier (2026-12-15)** —
- **`400` seul** arrête le login. Écartés : tous les `4xx` sauf `408` et `429` ; `400` et `403`. `403`, `404`, `408`, `429`, `5xx`, transport négatif, `201`, `204`, `302` restent réessayés.
- **Écran existant réutilisé** : « Connexion refusée » (US-FW-015 CA-9), aucun nouveau dessin.
- **Démarrage seulement** : le login de reconnexion en jeu ne change pas.

**Décision (réalisation)** —
- `LoginStatus::Rejected` (`lib/startup/LoginResult.h`) : `HttpTokenFetcher` le rend pour un `400`, avec ou sans token dans le corps (jamais de token).
- `StopsTheStartup(LoginResult)` (même en-tête) porte la règle « `InvalidCredentials` ou `Rejected` » ; `TokenAcquisition` (aucun `Sleep`), `StartupSequence` (`Halted`, `IsHalted()`, pas d'ouverture du WebSocket) et `LoginOutcomeDisplay` (écran de refus) l'utilisent : une règle, un endroit.
- `TokenSessionMessageSender` ne change pas : `Rejected` y vaut l'ancien `Failed` (`auth` avec le dernier token, aucun `auth_refresh`), prouvé par `test_session`.
- `src/main.cpp` : message série « Login refused by the hub (invalid credentials or malformed request). Startup halted. » (non testable en natif).

**Conséquences** — un `400` au démarrage affiche « Connexion refusée » et arrête le buzzer jusqu'au redémarrage. Dettes : la reconnexion réessaie encore un `400` ; les autres `4xx` non classés sont réessayés (la dette « Seul `401` arrête le login » est supprimée).

**Fichiers** : `lib/startup/{LoginResult,HttpTokenFetcher,TokenAcquisition,StartupSequence,LoginOutcomeDisplay}.h`, `src/main.cpp`, tests `test_http_token_fetcher`, `test_startup`, `test_session`, `DEBTS.md`, US-FW-005, US-FW-010, US-FW-015.

## #211 — fix(reconnection): stop the login retries on a rejected login

**Date** : 2026-12-15. **Contexte** : la dette laissée par #210 : le login d'une reconnexion traitait `Rejected` (`400`) comme l'ancien `Failed` (`auth` avec le dernier token, tentatives réessayées jusqu'à l'élimination), alors que le démarrage s'arrêtait.

**Choix d'Olivier (2026-12-15)** —
- **Arrêt comme le `401`** : écran « Connexion refusée » existant, réseau arrêté, plus de tentative ni d'élimination. Écartés : écran distinct pour le `400` ; garder les réessais.
- **Login de renouvellement inchangé** : un `400` n'y envoie aucun `auth_refresh` et n'arrête rien (US-FW-007 CA-3).

**Décision (réalisation)** — `TokenSessionMessageSender::Complete` prévient `LoginRefusalListener` pour `StopsTheStartup(result)` (`InvalidCredentials` ou `Rejected`) au lieu de `InvalidCredentials` seul : la règle reste écrite à un seul endroit. `LoginRefusalHalt` est inchangé. Le nom `StopsTheStartup` couvre maintenant aussi la reconnexion (dette de nommage).

**Conséquences** — un `400` au login d'une reconnexion affiche « Connexion refusée » et arrête le buzzer jusqu'au redémarrage. La dette « Login de reconnexion : un `400` est réessayé » est supprimée. Preuve natif seulement (`test_session`) ; pas de smoke.

**Fichiers** : `lib/session/TokenSessionMessageSender.h`, `lib/startup/LoginResult.h`, test `test_session`, `DEBTS.md`, US-FW-005, US-FW-006 CA-11, US-FW-015.

## #212 — fix(rendering): erase the retained choices at each question title

**Date** : 2026-12-15. **Contexte** : la dette « Propositions retenues non effacées si `question_choices` manque » : l'effacement des propositions retenues (US-FW-013 CA-6, décision #121) n'avait que deux déclencheurs, l'`auth_success` d'une connexion et le `question_open` rendu. Or `question_open` n'existe qu'en SPEED ; en MCQ le hub envoie `question_title` puis `question_choices` (il n'émet `question_title` qu'en MCQ, `src/games/default-game-pilot.ts` du hub). Une `question_choices` manquante ou ignorée laissait donc les propositions de la question d'avant sous le résultat MCQ suivant.

**Choix d'Olivier (2026-12-15)** —
- **Effacer aussi à chaque `question_title` rendu.** Trois déclencheurs : l'`auth_success` d'une connexion ou d'une reconnexion (pas celui qui répond à un `auth_refresh`), le `question_open` rendu, le `question_title` rendu.
- **`question_open` gardé** : il couvre une réponse SPEED d'une lettre lue comme MCQ (constat A6, dette « Réponse SPEED d'un seul caractère de A à D prise pour un MCQ »).
- **Périmètre** : ni l'état « a buzzé » (`BuzzedState`) ni la question retenue ne changent au `question_title`.
- Écartés : **dette close sans code** (le hub garantit quatre propositions) ; **laisser la dette ouverte**.

**Décision (réalisation)** — `LcdRenderer::Apply` appelle `RetainedZonesEraser::EraseRetainedZones` pour un `question_title` rendu (après le retour sur `ScreenUnchanged`, comme les deux autres déclencheurs) ; `ForgetThePreviousQuestionState` n'est pas appelé, il remettrait aussi l'état « a buzzé » à faux. Le port et `RetainingScreen` sont inchangés (commentaires seulement).

**Conséquences** — un résultat MCQ qui suit un `question_title` sans `question_choices` rendue s'affiche sans zones (texte plein écran, CA-6). La dette est supprimée de DEBTS.md. Preuve en natif seulement (`test_lcd_renderer`, `test_connection`). **Smoke : aucun**, choix d'Olivier : le vrai hub n'envoie jamais un titre sans propositions et aucun dessin ne change.

**Fichiers** : `lib/rendering/{LcdRenderer,RetainingScreen,RetainedZonesEraser}.h`, tests `test_lcd_renderer`, `test_connection`, `DEBTS.md`, US-FW-013.

## #213 — refactor(rendering): list the messages that clear the previous question

**Date** : 2026-12-15. **Contexte** : la dette « Effacement des propositions retenues : une chaîne `if`/`else if` sur le type du message » : `LcdRenderer::Apply` appliquait l'effacement de l'état de la question (`auth_success`, `question_open`, `question_title`, décision #212) par une chaîne `if`/`else if` sur `message.Type()` ; un déclencheur de plus allongeait la chaîne (principe O).

**Décision (réalisation)** — `LcdRenderer` porte une table `clearingMessages` : par type de message, trois effets (oublier la question retenue, oublier que le buzzer a buzzé, effacer les propositions retenues), toujours appliqués dans cet ordre, après `Display` et après le retour sur `ScreenUnchanged`. Un déclencheur de plus est une ligne de la table. `ForgetThePreviousQuestionState` disparaît (ses deux effets sont des colonnes). Écartés : une table de fonctions ou de rappels (abstraction sans second besoin) ; garder la chaîne (la dette).

**Conséquences** — comportement inchangé, aucun écran touché. Les tests existants de `test_lcd_renderer` prouvent chaque effet de chaque ligne : les sept mutants (un drapeau retourné par ligne) sont tués. Preuve en natif seulement, compilée à la main avec g++ ; build esp32 non exécuté. La dette est supprimée de DEBTS.md. **Smoke : aucun.**

**Fichiers** : `lib/rendering/LcdRenderer.h`, `DEBTS.md`.

## #214 — chore(rendering): draw the buzzer screens as images on a PC

**Date** : 2026-12-15. **Contexte** : le dessin de `src/GfxScreen.h` n'est vu que sur la dalle, au smoke test, ou par des rendus faits hors dépôt (dettes « D3 et D4 : dessin sans test natif ni mutation » et « Adaptateurs validés par smoke test seulement »). Un prototype hors dépôt a montré que LovyanGFX 1.3.0 compile sous Linux avec `LGFX_LINUX_FB` et que `GfxScreen`, inchangé, dessine sur une dalle en mémoire, au pixel près d'un lancement à l'autre.

**Choix d'Olivier (2026-12-15, porte 1)** — un outil `chore`, sans changement du firmware ni smoke test : les écrans rendus en PNG sur PC dans un env PlatformIO dédié, publiés en artefact de la CI ; **pas de comparaison à des images de référence** dans cette session (après validation à l'œil des PNG).

**Décision (réalisation)** —
- **Dalle en mémoire** (`tools/screen-render/MemoryPanel.h`) : une classe dérivée de `lgfx::Panel_FrameBufferBase`, la base de `Panel_RGB` de l'ESP32-S3, en RVB 565 sur 2 octets, dont les lignes pointent dans un `std::vector` ; un `LGFX_Device` la pose avec `setPanel`. Le dessin passe par le même code de LovyanGFX que sur la carte.
- **Programme** (`tools/screen-render/main.cpp`) : 24 écrans (chaque type de `ScreenModel` sauf `ScreenUnchanged`, plus les variantes : verdicts de rapidité, D3 et D4, coupure sur des propositions et sur D4), textes français plausibles, libellés fixes recopiés de `DisplayState` ; un `GfxScreen` neuf par image ; PNG par `createPng` (miniz de LovyanGFX) ; `unloadFont()` avant la destruction de la dalle (sinon `~VLWfont` appelle une méthode virtuelle pure, constaté à -O0).
- **Env `screen-render`** : `platform = native`, LovyanGFX 1.3.0 seul en `lib_deps` (ArduinoJson inutile), `build_src_filter` réduit à `tools/screen-render/`, `-DLGFX_LINUX_FB`, `-lpthread`. `scripts/compiler-warnings.py` inchangé : `tools/` reste hors de sa liste blanche, les en-têtes de LovyanGFX pour Linux lèvent `-Wunused-parameter`.
- **CI** : un job `screen-render`, parallèle aux deux autres, qui construit l'env, lance le programme, échoue si l'un des 24 PNG attendus manque ou est vide (liste répétée à dessein dans le workflow) et publie l'artefact `buzzer-screens` (`actions/upload-artifact` v7.0.2 épinglé par SHA).

**Écartés** —
- **SDL** (`LGFX_SDL`) : une fenêtre et une bibliothèque système de plus pour un rendu qu'on veut écrire en fichier ; inutile en CI sans écran.
- **Le vrai framebuffer Linux** (`Panel_fb`, `/dev/fb0`) : exige un périphérique, absent des runners.
- **Une sprite** (`LGFX_Sprite`) : `GfxScreen` reçoit un `LGFX_Device`, pas une sprite ; il faudrait changer l'adaptateur.
- **La comparaison à des images de référence** : reportée, les PNG doivent d'abord être validés à l'œil.

**Conséquences** — `GfxScreen` compile et dessine en natif sous Linux, sans assertion : les dettes « D3 et D4 » et « Adaptateurs validés par smoke test seulement » sont mises à jour, pas soldées ; nouvelle dette « `screen-render` : données recopiées, liste des PNG répétée ». Sous Windows, l'env ne se construit pas (WSL ou l'artefact). Aucun code de production ne change (un commentaire de `CountdownAdjuster.h` mis à part) : couverture et garde Sonar inchangées (`tools/` hors de `sonar.sources`). Build PlatformIO non exécuté dans la session (registre injoignable) : vérifié à la main avec g++ 13, la CI de la PR fait foi. **Smoke : aucun.**

**Fichiers** : `tools/screen-render/{MemoryPanel.h,main.cpp,README.md}`, `platformio.ini`, `.github/workflows/ci.yml`, `DEBTS.md`.

## #215 — fix(rendering): keep a word whole when a smaller font fits it

**Date** : 2026-12-15. **Contexte** : la dette « Mot plus large que la carte QCM coupé au milieu », vue dans les PNG de `tools/screen-render` (décision #214) : « Pierre-Auguste Renoir » s'affichait « Pierre-August / e Renoir » dans les cartes QCM. `TextLayout::Compute` gardait la plus grande taille qui tenait en hauteur et coupait à la lettre un mot plus large qu'une ligne, même quand une taille plus petite l'aurait gardé entier (« Pierre-Auguste » : 259 px en 48 px, 207 px en 38 px, pour 256 px). Sur D5, la boîte du nom du quiz était calculée par `Wrap` en 48 px alors que le nom est dessiné par `DrawTextIn`, donc par `Compute`.

**Choix d'Olivier (2026-12-15)** —
1. **Taille** : `TextLayout::Compute` retient la plus grande taille pour laquelle le texte tient en hauteur **et** aucun mot n'est coupé à la lettre (US-FW-008 CA-2).
2. **Repli** : si aucune taille ne garde tous les mots entiers en tenant en hauteur, le comportement d'avant : la plus grande taille qui tient en hauteur, sinon la plus petite, mot coupé à la lettre sans trait d'union (US-FW-008 CA-3). 40 « W » restent en 48 px sur deux lignes (US-FW-019 CA-3, US-FW-013 CA-11).
3. **D5** : la pile suit la taille réellement dessinée, l'écart de 24 px avant « N questions » est conservé. `CULTURE_GENERALE_SAISON_1_SAMEDI_SOIR` (798 px en 48 px, 623 px en 38 px) est dessiné en 38 px sur une ligne, boîte de 50 px, pile de 124 px (US-FW-019 CA-3, CA-8). Les noms réalistes et les 40 « W » ne changent pas.
4. **Preuve** : un écran de présentation au nom en un seul long mot ajouté à `tools/screen-render` (`game-intro-one-word`), outillage dans la même PR ; **smoke : aucun**, les PNG de la CI sont à regarder.

**Écartés** —
- **Couper au trait d'union** (« Pierre- / Auguste ») : garde le 48 px mais coupe encore un mot ; ne règle pas un mot sans trait d'union.
- **Points de suspension** : un texte tronqué perd une partie du texte, contraire à la décision #7 (tronquer avec « ... » y est écarté).
- **Descendre en 30 px un mot qui ne tient entier à aucune taille** : le mot serait coupé quand même, dans une taille plus petite ; le repli garde la plus grande taille.
- **Figer le nom du quiz à 48 px sur D5** : il serait coupé à la lettre alors que 38 px le garde entier, à l'inverse de la règle 1.
- **Garder la boîte de `Wrap` en 48 px sur D5** : un nom en 38 px sur une ligne, centré dans une boîte de deux lignes de 48 px, laisse environ 63 px avant « N questions » au lieu de 24.

**Décision (réalisation)** —
- `TextLayout::Compute` parcourt les tailles une fois : il rend la première où les lignes tiennent en hauteur et où chaque mot (séparé par une espace ou un saut de ligne) tient sur une ligne, et retient la première qui tient seulement en hauteur comme repli.
- `GameIntroLayout` (`lib/rendering/`, sur le modèle de `QuestionTitleLayout`) place la pile de D5 : le nom mis en page par `Compute` dans la bande moins les marges, l'écart et la ligne « N questions » (326 px sous le bandeau), la boîte du nom à la hauteur des lignes de la taille retenue, « N questions » 24 px dessous, la pile centrée. `GfxScreen::DrawGameIntroStack` dessine à ces places ; un `static_assert` lie l'écart et la boîte de ligne à `stackGap` et `lineBoxHeight`. `DrawTextIn` rend la même taille et les mêmes lignes dans cette boîte : toute taille plus grande y est trop haute ou coupe un mot.

**Revue indépendante (même PR)** — `EveryWordFits` redéfinissait le mot (`find_first_of(" \n")`) à côté de `Wrap` et `WrapParagraph` : `TextLayout` découpe désormais les parties (`Paragraphs`, sur `\n`) et borne les mots (`StartOfWord`, `EndOfWord`, sur l'espace) en un seul endroit, pour la coupure comme pour le choix de la taille. `GameIntroLayoutTest.TheQuizNameWrapsOnOneOrTwoLinesAt48PixelsAndTheQuestionCountFitsOnOneLineAt38Pixels` (`test_text_layout`, cité par la décision #155) recalculait la pile avec `Wrap` en 48 px : la pile est prouvée par `test_game_intro_layout`, ce qu'il prouvait seul (435 et 716 px en 48 px, « N questions » en 38 px, dont « 1 question » 141 px) reste dans `GameIntroTextWidthTest.AQuizNameOf25Or40CharactersFitsOnOneLineAt48PixelsAndTheQuestionCountOnOneLineAt38Pixels`.

**Conséquences** — cinq PNG changent par rapport à `main` (`mcq-choices`, `mcq-highlighted`, `mcq-answer-received`, `mcq-result`, `connection-lost-choices` : « Pierre-Auguste / Renoir » en 38 px) ; les autres sont identiques à l'octet ; `game-intro-one-word` s'ajoute (25 PNG). La dette est supprimée de DEBTS.md. Le dessin reste non constaté sur la dalle ; le build `esp32` n'est prouvé que par la CI.

**Fichiers** : `lib/rendering/{TextLayout,GameIntroLayout}.h`, `src/GfxScreen.h`, tests `test_text_layout`, `test_choice_card_layout`, `test_game_intro_layout` (nouvelle suite), `tools/screen-render/main.cpp`, `.github/workflows/ci.yml`, `DEBTS.md`, US-FW-008, US-FW-019.

## #216 — test(protocol): compare the buzzer messages with the hub protocol

**Date** : 2026-12-15. **Contexte** : le hub publie `docs/protocol/messages.json` (PR #390 du hub, décision #241) : les messages exacts qu'il envoie et accepte, 84 entrées dont 31 adressées à un buzzer et 5 envoyées par un buzzer. Rien dans le firmware ne comparait ses messages à cette référence : une dérive du protocole ne se voyait qu'au smoke test.

**Choix d'Olivier (2026-12-15, porte 1)** — copie locale dans le dépôt, à `docs/protocol/messages.json` (même chemin que le hub) ; une garde CI qui compare la copie au fichier de main du hub, dans un **job séparé** (`protocol-drift`, `curl` du raw main, JSON aux clés triées) pour qu'une panne réseau ne rende pas rouges les tests natifs ; tests natifs sur **tous** les messages du buzzer, par une table explicite (lu, ignoré ou non envoyé).

**Décision (réalisation)** —
- **`test/test_protocol`** (googletest) lit la copie (`PROTOCOL_MESSAGES_PATH`, par défaut le chemin relatif à la racine, où `pio test` s'exécute) et fait passer chaque message `hub → buzzer` par `MessageDeserializer::Parse` : un type absent des tables `ReadTypes` et `IgnoredTypes` fait échouer le test, de même qu'un champ de premier niveau absent de `ReadKeys`, des champs propres à un type et d'`IgnoredKeys` ; pour un type lu, les champs requis doivent exister et chaque champ lu doit retrouver la valeur de l'exemple dans le `HubMessage`. Chaque type des tables doit aussi figurer dans le fichier (table périmée).
- **Sens inverse** : `auth`, `auth_refresh`, `answer` et `buzz` du fichier sont comparés (JSON, ordre des clés indifférent) à ce que produit `MessageSerializer` ; `request_game_state` est déclaré non envoyé (aucun code du firmware ne l'envoie).
- **Hors périmètre** : les messages adressés à l'admin, dont `buzzer_connected` (le défaut du hub, B1 de la PR #390, ne concerne pas le buzzer).
- **Mise à jour** : `docs/protocol/README.md` (copier le fichier, lancer `pio test -e native -f test_protocol`).

**Écartés** —
- **Une étape dans `native-tests`** : une panne de `raw.githubusercontent.com` rendrait les tests rouges.
- **Un clone épars du hub** : plus lourd pour un seul fichier.
- **Ne couvrir que les types lus** : un type ajouté par le hub passerait inaperçu.

**Conséquences** — comportement du buzzer inchangé, aucun code de production touché. Les 6 tests passent sur la copie actuelle ; 5 mutations de la copie (champ renommé, type renommé, champ du buzzer renommé, type d'un champ changé, champ nouveau) font échouer le test attendu. Les tests n'ont pas été lancés par `pio` (indisponible dans la session) mais compilés avec g++ contre googletest 1.17 et ArduinoJson 7.4.3 ; la CI fait foi.

**Fichiers** : `docs/protocol/{messages.json,README.md}`, `test/test_protocol/test_protocol.cpp`, `.github/workflows/ci.yml`, `DEBTS.md`.

## #217 — test(rendering): compare the buzzer screens with reference images

**Date** : 2026-12-15. **Contexte** : le job `screen-render` (décision #214) dessine 25 écrans du buzzer en PNG de 800 × 480 et ne vérifiait que leur présence, par une liste de noms recopiée dans le workflow (dette « `screen-render` : données recopiées, liste des PNG répétée »). Le dessin de D3, D4 et de l'atténuation à la coupure n'avait ni test ni mutation (dette « D3 et D4 »). Le rendu est déterministe au pixel.

**Choix d'Olivier (2026-12-15, porte 1)** —
1. **Références** : les 25 rendus de `main` (après #215), validés à l'œil **tels quels**, copiés dans `tools/screen-render/references/` ; jamais produits par un autre outil que le programme de l'env `screen-render`.
2. **Comparaison au pixel exact**, images décodées (pas les octets du PNG), aucune tolérance, par `scripts/compare-screens.py` (Pillow), testé par `scripts/test_compare_screens.py` (unittest, lancé par la CI avec les autres scripts ; Pillow épinglé, roue binaire).
3. **Le dossier des références remplace la liste de noms** du job : chaque référence a son rendu, chaque rendu sa référence ; manquant, en trop ou taille différente : échec nommé.
4. **Écart** : CI rouge, nombre de pixels différents par écran, une image des différences par écran (pixels différents en rouge sur la référence atténuée) ; l'artefact `buzzer-screens` est gardé, un artefact des différences est publié en cas d'échec.
5. **`--update`** : recopie les rendus dans les références, mise à jour volontaire documentée dans `tools/screen-render/README.md`.
6. **Smoke : aucun** ; aucun code de production ne change (type `test`).

**Décision (réalisation)** —
- **Comparaison** : chaque image est convertie en RVBA, `ImageChops.difference` canal par canal, un pixel compte une fois quel que soit le nombre de ses canaux différents. La taille est comparée **avant** les pixels : `ImageChops.difference` rogne les deux images à leur partie commune, un rendu plus grand ou plus petit passait sans cela (rouge constaté). Un PNG vide ou illisible est un échec nommé, les autres écrans sont comparés quand même.
- **Différences** : pour chaque écran aux pixels différents, `screens-diff/` reçoit `<écran>-diff.png` (référence au quart de sa luminosité, pixels différents en rouge pur), `<écran>-render.png` et `<écran>-reference.png` ; le dossier n'est créé qu'en cas d'écart.
- **`--update`** ne recopie un rendu que si ses pixels diffèrent de la référence (un PNG réencodé identique au pixel n'est pas réécrit : pas de bruit dans git), ajoute les références des nouveaux écrans et supprime celles des écrans retirés du programme.
- **CI** : Pillow 13.0.0 (`--only-binary :all:`) installé dans `native-tests` (tests unittest, garde « aucun test ignoré » inchangée : sans Pillow, le module de test échoue à l'import) et dans `screen-render` ; l'étape de rendu ne vérifie plus de liste ; l'étape « Compare the screens with the references » échoue sur tout écart ; `buzzer-screens` est publié même en cas d'échec (`!cancelled()`), `buzzer-screens-differences` en cas d'échec (`failure()`).

**Écartés** —
- **Comparer les octets des PNG** (`cmp`, SHA-256) : l'encodage peut changer sans que l'image change ; constaté ici : les 25 références et le rendu local (g++ 13 hors PlatformIO) ont les mêmes pixels mais pas les mêmes octets.
- **Une tolérance** (pourcentage de pixels, écart de couleur) : le rendu est déterministe ; une tolérance laisserait passer un trait d'un pixel.
- **Garder la liste de noms dans le workflow** en plus des références : deux listes à tenir à jour pour la même garde.
- **Un outil de comparaison tiers** (ImageMagick `compare`, action GitHub) : une dépendance système de plus, et un script Python testé suit le style des autres scripts du dépôt.

**Conséquences** — la dette « D3 et D4 : dessin sans test natif ni mutation » est supprimée (PNG validés à l'œil, dessin figé par les références, mutation : l'anneau d'un pixel plus fin dans `GfxScreen::DrawRing` change 348 pixels sur les six écrans à anneau) ; la dette `screen-render` est réécrite (données saisies à la main, Linux seulement, rendu hors dalle). Les références figent aussi les défauts connus (symbole des ondes, traits épais) : la session qui les corrige met à jour les références dans son commit. Rendu PlatformIO non exécuté dans la session (registre injoignable) : rendu local avec g++ 13 identique au pixel aux références, la CI de la PR fait foi.

**Revue indépendante (même PR)** — `--update` lancé sur un dossier de rendus vide supprimait toutes les références sans prévenir, et un dossier absent donnait une trace Python : un dossier de rendus absent ou sans PNG est refusé par `main()` (code 1, « aucun PNG rendu dans … », aucune référence touchée), en comparaison comme en `--update`. La référence atténuée est calculée tant que son fichier est ouvert (`write_differences` la lisait après la sortie du `with`). Pillow est épinglé une seule fois, dans `scripts/requirements-compare-screens.txt`, lu par `pip install -r` dans `native-tests` et `screen-render` et cité par le README (la version était écrite trois fois). `screens/` et `screens-diff/` sont ignorés par git. Restent : sans effet, un PNG 16 bits serait ramené à 8 bits par la conversion en RVBA (LovyanGFX écrit du RVB 8 bits) ; pas d'image des différences pour une taille différente, un rendu manquant ou illisible (point à challenger de la PR) ; dette « `compare-screens.py` : deux cas limites non gardés » (`--update` recopie un rendu illisible, `screens-diff/` non vidé).

**Fichiers** : `scripts/{compare-screens.py,test_compare_screens.py}`, `tools/screen-render/references/*.png` (25), `scripts/requirements-compare-screens.txt`, `tools/screen-render/README.md`, `.github/workflows/ci.yml`, `.gitignore`, `DEBTS.md`.

## #218 — fix(rendering): keep a choice on one line when a smaller font fits it

**Date** : 2026-12-16. **Contexte** : dans le PNG `mcq-choices` (références de #217), « Claude Monet » tient sur une ligne en 48 px et « Édouard Manet » en prend deux, la règle du CA-2 étant « la plus grande taille qui tient en hauteur, mots entiers » alors que 38 px tient sur une ligne. Signalé à Olivier le 2026-12-15 (point non tranché de #217).

**Choix d'Olivier (2026-12-16, carte)** — option A : **cartes de proposition seulement** (pas de taille commune aux quatre cartes, pas de règle globale de `TextLayout`).

**Décision (réalisation)** — `TextLayout::Compute` prend une `LinePreference` (`LargestSize` par défaut : comportement inchangé ; `FewestLines`). `FewestLines` garde, parmi les tailles qui tiennent en hauteur et gardent chaque mot entier, celle qui a le moins de lignes, la plus grande à nombre de lignes égal ; sans taille à mots entiers, le repli du CA-3 est le même. `GfxScreen::DrawZone` seul demande `FewestLines`.

**Conséquence visible à relire (pas demandée explicitement)** — « Pierre-Auguste Renoir » tient sur une ligne en 30 px : la carte C passe de deux lignes en 38 px à une ligne en 30 px, plus petite que ses voisines (Monet et Cézanne en 48 px, Manet en 38 px). Le même critère, appliqué sans exception. Les cinq écrans à cartes changent : `mcq-choices`, `mcq-answer-received`, `mcq-highlighted`, `mcq-result`, `connection-lost-choices` (références mises à jour par `--update`, premier usage réel de #217).

**Écartés** — taille commune aux quatre cartes (Monet passait en 38 px) ; règle globale (touche tous les écrans).

**Fichiers** : `lib/rendering/TextLayout.h`, `src/GfxScreen.h`, `test/test_choice_card_layout`, `test/test_text_layout`, `tools/screen-render/references/*.png` (5), `docs/specs/US-FW-008-afficher-des-textes-lisibles.md`. Non constaté sur la dalle ; pas de smoke (preuve : PNG).

## #219 — fix(rendering): fill the bottom of the intermediate ranking

**Date** : 2026-12-16. **Contexte** : le PNG `ranking` (références de #217) montre quatre lignes de 50 px à 6 px d'écart, de y 128 à y 346, et 134 px vides en bas de la dalle de 480 px ; la maquette `rank-01` (lignes de 6,2 u, mais six lignes) remplit la bande jusqu'à 12 px du bord. Signalé à Olivier le 2026-12-15 (point non tranché de #217).

**Choix d'Olivier (2026-12-16, cartes)** — option A : **lignes plus hautes, 76 px (9,5 u) à 12 px d'écart (1,5 u)** ; texte (30 px) et cercle de rang (34 px) **inchangés**. Écartés : bloc centré, cinq premières lignes (contredit #137 D1), hauteur répartie selon le nombre de lignes.

**Décision (réalisation)** — `RankingLayout::RowHeight` 50 → 76 et `RowGap` 6 → 12 : quatre lignes de y 128 à y 468 (12 px de marge, comme la maquette). Aucun autre comportement ne change (noms, scores, colonnes, trois lignes plus celle du buzzer). La référence `ranking.png` est mise à jour par `compare-screens.py --update` ; les 24 autres références sont identiques.

**Conséquence visible** — avec trois lignes seulement (buzzer sans ligne propre), le bas reste libre à partir de y 380 : non traité, le choix d'Olivier est une hauteur fixe. Non constaté sur la dalle ; pas de smoke (preuve : PNG et tests natifs).

**Fichiers** : `lib/rendering/RankingLayout.h`, `src/GfxScreen.h` (commentaire), `test/test_ranking_layout`, `tools/screen-render/references/ranking.png`, `docs/specs/US-FW-017-classement-intermediaire.md`.

## #220 — fix(rendering): keep the speed answer close to its label

**Date** : 2026-12-16. **Contexte** : sur le PNG `speed-result-*` (références de #217), « Bonne réponse » est à y 120-180 et la réponse, centrée dans y 180-480, à y ~330 : ~120 px d'écart, alors que dans les maquettes `speed-06` à `08` le libellé et la réponse forment un groupe serré. Dernier défaut visuel signalé à Olivier le 2026-12-15.

**Choix d'Olivier (2026-12-16, carte)** — option A : **libellé collé à la réponse**. La réponse reste centrée dans sa zone (y 180 à 480) ; le libellé descend juste au-dessus de son bloc de lignes. Écartés : réponse collée au libellé (bas d'écran vide), groupe centré dans la dalle (plus invasif).

**Décision (réalisation)** — `SpeedResultScreen::LabelTop(answerZoneHeight, answerBlockHeight)` (fonction pure de `ScreenModel.h`) ; `GfxScreen::ShowSpeedResult` mesure le bloc de lignes de la réponse (`TextBlockHeight`, même `TextLayout` que `DrawTextIn`) et y pose le libellé. Une ligne de 48 px : libellé à y 240 ; deux lignes : y 206. La réponse atténuée à la coupure ne change pas (y 180, décisions #118 et #169) ; le libellé n'y est pas redessiné. Les références `speed-result-validated`, `speed-result-missed` et `speed-result-over` sont mises à jour par `compare-screens.py --update` ; les 22 autres sont identiques.

**Points à challenger** — `GfxScreen` reste hors des tests natifs : seul le diff PNG de la CI voit une régression du câblage ; `TextBlockHeight` et `DrawTextIn` partagent `PlaceText` (revue : la première version dupliquait le calcul, corrigé par le commit `refactor:`, rendu identique au pixel sur les 25 écrans) ; une réponse vide (0 ligne) laisse le libellé à y 270, au milieu de la zone : non produite (US-FW-013 CA-10), non testée. Non constaté sur la dalle ; pas de smoke (preuve : PNG et tests natifs).

**Fichiers** : `lib/rendering/ScreenModel.h`, `src/GfxScreen.h`, `test/test_screen_presenter`, `tools/screen-render/references/speed-result-*.png` (3), `docs/specs/US-FW-013-resultat-dune-question.md`.

## #221 — test(rendering): prove the blink redraws only touch their own region

**Date** : 2026-12-16. **Contexte** : US-FW-016 CA-8 (« ni `fillScreen`, ni redessin du reste de l'écran ») était « implémenté, non testé » : les 25 images de référence (#217) ne couvrent que `Display`, et `RedrawHighlightedZone` et `RedrawBanner` n'étaient éprouvés qu'avec des mocks (`test_retaining_screen`, `test_tappable_zones`), jamais en pixels. Le smoke du clignotement (#264) est reporté.

**Choix d'Olivier (2026-12-16, cartes)** — cible : le redessin partiel du clignotement ; emplacement : un second programme de l'outil `screen-render` (assertions sur la dalle en mémoire), pas l'env `native` ni de nouvelles images.

**Décision (réalisation)** — `tools/screen-render/redraw-check.cpp`, env `screen-redraw-check` (hérite de `screen-render`, une seule source), lancé par le job CI `screen-render` après la comparaison des images. 49 vérifications : zone en évidence (4 zones choisies, bonne réponse avec réponse fausse) : phase allumée = écran affiché, phase éteinte différente et confinée à la cellule, deux redessins éteints identiques, retour à l'allumé = écran affiché ; aucune zone ou zone hors du texte : aucun pixel ne change ; bandeaux (« À toi ! », « Validé » clignotent ; « X a buzzé », « Raté », « Question terminée » non) : confinés au bandeau de 800 × 60 px. Aucun code de production modifié ; le filtre de `screen-render` nomme désormais `main.cpp`.

**Points à challenger** — preuve par mutation sur `GfxScreen` (g++ 13, local) : `fillScreen` dans le redessin de zone (15 échecs), phase ignorée par le bandeau « À toi ! » (1), bandeau SPEED décalé de 10 px (11), fond de cellule non repeint (15), phase forcée allumée dans la zone (5). Le fond de cellule non repeint n'échoue que sur le cas à cadre rouge : sur une carte seule, la carte recouvre tout. Build PlatformIO non exécuté dans la session (registre injoignable) : la CI fait foi pour l'env. Reste à constater sur la dalle : le clignotement vu à l'œil (smoke de #264).

**Fichiers** : `tools/screen-render/{redraw-check.cpp,README.md}`, `platformio.ini`, `.github/workflows/ci.yml`, `docs/specs/US-FW-016-animer-lecran.md`.

## #222 — test(rendering): prove extreme texts stay inside the content area

**Date** : 2026-12-16. **Contexte** : US-FW-008 promet qu'un texte « ne sort pas de l'écran », mais seul un texte réaliste était éprouvé (CA-6, images de référence #217) ; le débordement du pire cas (CA-7, décision #131) n'avait jamais été mesuré. Suite de #221.

**Choix d'Olivier (2026-12-16, cartes)** — textes : les bornes du hub (titre de 250 caractères, proposition, réponse et nom de 40) en glyphes les plus larges, d'un seul mot, en mots qui ne tiennent pas deux par ligne et en lignes d'une lettre ; emplacement : un troisième programme de `screen-render` avec les outils de pixels partagés (`ScreenChecks.h`, extraits de `redraw-check.cpp`) ; un débordement réel est nommé en dette et exclu du test, pas corrigé ici.

**Décision (réalisation)** — `tools/screen-render/overflow-check.cpp`, env `screen-overflow-check`, étape du job CI `screen-render`. Pour chaque écran, le même écran est dessiné avec « Oui » puis avec le texte extrême ; tout pixel qui change doit tomber dans la zone du texte (zone moins la marge de 10 px, colonne du nom, boîte du nom d'une marche, colonne de gauche du bandeau du haut). Les cartes de proposition sont jugées sur leurs quatre cadres : la pastille commune suit le texte le plus long. Les zones sont écrites en pixels (`static_assert` et constantes de la spec), pas lues dans le code qui dessine, sinon un décalage de ce code déplacerait la zone jugée avec lui. 333 vérifications, 0 échec ; chaque cas qui déborde est listé `DETTE` avec son nombre de pixels et n'échoue pas. Aucun code de production modifié.

**Constats** — tiennent : titre réaliste en majuscules, « W » d'une lettre séparés par des espaces, 250 « W » d'un seul mot sur le titre de question ; proposition et réponse de 40 caractères (« W », « ¼ », « — », un ou deux mots) dans les cartes, le résultat et leurs versions atténuées ; nom de 40 caractères partout (bandeau du haut, « X a buzzé », classement, podium, coupure). Débordent (dettes DEBTS.md : « Garantie des 250 caractères » complétée, « Titre de 250 caractères en glyphes larges » nouvelle) : mots de 18 « W » et de 14 « ¼ » (pire cas de #131), 250 « ¼ » d'un seul mot, mots de 9 « W », 125 lignes d'une lettre, et 250 « W » d'un seul mot dans la zone de 280 px des écrans de rapidité.

**Points à challenger** — preuve par mutation (g++ 13, local) : ligne décalée de 30 px (68 échecs), bloc de lignes décalé de 25 px (89), ellipse trop large de 100 px (51), colonne du nom du bandeau du haut +80 px (6), texte de carte +80 px (78), colonne du nom du classement +100 px (24), nom du podium +60 px (18), nom de « X a buzzé » +120 px (3), zone du titre de rapidité +80 px (2), réponse atténuée décalée (4). Limites : un texte qui déborde dans la même carte (24 px de marge) n'est pas vu comme un débordement ; l'ordonnée du nom d'une marche n'est jugée que dans la bande du podium (y 124 à 380), pas dans sa boîte de 44 px (un décalage vertical de 30 px survit) ; la colonne du nom du classement est écrite en pixels (566 px, lignes de 76 px à y 128), pas lue dans `RankingLayout` (relecture : un décalage de `nameX` ou de la ligne échouait à vide) ; l'encre du nom du bandeau du haut s'arrête à moins de 10 px du titre (la colonne de US-FW-009 CA-5 va jusqu'à lui), jugé jusqu'au bord du titre ; un texte qui sort de la dalle est rogné par le panneau (la marge de 10 px sert de garde) ; le build PlatformIO n'est pas exécuté dans la session, la CI fait foi. Le hub accepte-t-il ces textes (émojis, sauts de ligne) n'est pas vérifié.

**Fichiers** : `tools/screen-render/{overflow-check.cpp,ScreenChecks.h,redraw-check.cpp,README.md}`, `platformio.ini`, `.github/workflows/ci.yml`, `DEBTS.md`, `docs/specs/US-FW-008-afficher-des-textes-lisibles.md`.

## #223 — test(rendering): add reference images for the screens dimmed by a connection loss

**Date** : 2026-12-16. **Contexte** : les 25 cas de `screen-render` avaient chacun leur référence (#217), mais `DimmedScreen` (US-FW-015 CA-2) a neuf contenus et seuls les propositions et D3/D4 étaient rendus : les sept autres (élimination, titre de rapidité, « Trop tard », réponse SPEED, podium, intro de partie, classement) n'avaient aucune image, et leur géométrie a bougé plusieurs fois (#168, #169, #219). Le brief annonçait trois écrans sans image : le compte réel est sept.

**Choix d'Olivier (2026-12-16, carte)** — les sept contenus atténués ; écartées : les trois seuls les plus risqués, et les sept plus des variantes vivantes (classement sans ligne du buzzer, podium à un ou deux joueurs, résultat MCQ sans proposition).

**Décision (réalisation)** — sept cas `connection-lost-*` dans `tools/screen-render/main.cpp` (bandeau « Tentative 1/3 »), 32 références ; les 25 rendus existants restent identiques au pixel (les modèles du classement, du podium et de l'intro sont partagés avec leurs écrans vivants, sans changement de dessin). Les `DimmedScreen` sont construits à la main comme `RetainingScreen` les remplit, pas par lui (même dette que « données saisies à la main », DEBTS.md). Aucun changement de code de production.

**Points à challenger** — références validées à l'œil sur une planche, rendues par g++ 13 hors PlatformIO (la CI fait foi) ; le podium atténué garde la couronne et les marches en teintes mélangées, lisibles sans être jugées « justes ».

**Fichiers** : `tools/screen-render/{main.cpp,README.md,references/connection-lost-*.png}`, `docs/decisions/DECISIONS.md`.

## #224 — fix(rendering): ellipsize a text that does not fit its zone

**Date** : 2026-12-16. **Contexte** : #222 a mesuré en pixels des débordements que le hub laisse passer : il borne le titre à 250 caractères et les propositions, réponses et noms à 40, mais ni la longueur d'un mot ni les sauts de ligne (`default-question-service.ts` : seuls `title.length > 250` et `SHORT_TEXT_MAX_LENGTH = 40`). Un texte comme 250 « ¼ » d'un seul mot, des mots de 9 « W » ou 125 lignes d'une lettre sortait de sa zone, sans rognage (US-FW-008 CA-7, décision #7). Les dettes « Garantie des 250 caractères » (#131) et « Titre de 250 caractères en glyphes larges » (#222) le nommaient.

**Choix d'Olivier (2026-12-16, carte)** : tronquer avec « … » côté firmware, plutôt que borner côté hub ou accepter le débordement. Cela remplace la décision #7 (pas de troncature).

**Décision (réalisation)** — Quand aucune taille ne contient le texte en hauteur, `TextLayout::Compute` garde la plus petite taille et ses premières lignes (une au moins) ; la dernière finit par « … » (`EllipsizedText::Fit`) et `TextLines::cut` le dit. `ChoiceCardLayout` réduit la pastille tant qu'un texte est coupé (au lieu de mesurer sa hauteur). `ColoredText::Split` retrouve une ligne coupée (cherchée telle quelle d'abord, puis sans « … », qui prend la couleur du dernier morceau) : sans cela, `GfxScreen` perdait la dernière ligne. `overflow-check.cpp` n'exclut plus aucun cas (la machinerie « dette » est retirée) ; nouvelle référence `question-title-cut`.

**Conséquences** — aucune des 25 références existantes ne change ; les deux dettes de débordement sont retirées de `DEBTS.md`, les constats de CA-9 (40 `¼`/`—`) soldés. Reste : le rendu n'est pas vu sur la dalle ; le hub n'est pas modifié.

**Fichiers** : `lib/rendering/{TextLayout.h,ChoiceCardLayout.h,ColoredText.h}`, `tools/screen-render/{overflow-check.cpp,main.cpp,README.md,references/question-title-cut.png}`, tests `test_text_layout`, `test_colored_text`, `test_choice_card_layout`, `test_question_title_layout`, `DEBTS.md`, `docs/specs/US-FW-008`, `US-FW-011`, `US-FW-012`.

## #225 — test(rendering): add reference images for the off phases of the blink

**Date** : 2026-12-16. **Contexte** : les références (#217) ne montraient que `Display`, la phase allumée ; la phase éteinte de `RedrawHighlightedZone` et de `RedrawBanner` n'était prouvée que par `redraw-check` (pixels hors cellule inchangés, phase différente), pas par une image validée à l'œil. Dette nommée à la PR #283.

**Choix d'Olivier (2026-12-16, carte)** — un `-off` pour chacun des six écrans de référence qui clignotent (US-FW-016 CA-5). Écartées : les quatre cas distincts (sans `mcq-answer-received` ni `mcq-result-correct`) et les trois seuls de la dette. Un premier clic avait choisi les quatre cas, refait à la demande d'Olivier.

**Décision (réalisation)** — `ScreenCase::blinkOff` dans `tools/screen-render/main.cpp` : l'écran est affiché, puis la phase éteinte redessinée par-dessus (`RedrawHighlightedZone` ou `RedrawBanner`), exactement ce que fait l'animateur. Six références `*-off` (38 → 44) : la zone en évidence passe à la carte blanche (zone choisie, bonne réponse, avec le cadre rouge de la réponse fausse conservé), le bandeau « À toi ! » ou « Validé » au fond sombre (#4a27d6) avec le texte, et la coche, en blanc au lieu de l'or de la phase allumée. Les 38 rendus existants restent identiques au pixel. Aucun changement de code de production.

**Conséquences** — la dette « phases éteintes sans référence » est supprimée de `DEBTS.md`. Reste : la phase éteinte n'est pas vue sur la dalle (smoke du clignotement #264 reporté).

**Fichiers** : `tools/screen-render/{main.cpp,README.md,references/*-off.png}`, `DEBTS.md`.

## #226 — fix(rendering): color the right player answer in gold

**Date** : 2026-12-16. **Contexte** : à la PR #283, « Votre réponse : A » s'affichait en rose alors que le joueur avait bon : `McqResultText` colorait toujours la lettre du joueur en rose. La maquette `qcm-07-result-right.html` met les deux lettres en or, `qcm-06-result-wrong.html` la lettre fausse en rose ; US-FW-013 CA-2 (#129 S3) ne disait que « celle du joueur en rose ».

**Choix d'Olivier (2026-12-16, carte)** — or si le joueur a bon, rose s'il a faux. Écartées : blanc si juste ; rose toujours (statu quo).

**Décision (réalisation)** — `DisplayState::McqResultText` colore la lettre du joueur en or quand elle égale `correct_answer`, en rose sinon (lettre hors A à D comprise). La règle vaut pour l'en-tête sur une ligne et pour le repli sans propositions. Test : `DisplayStateTest.TheRightPlayerAnswerIsGoldInTheHeaderAndInTheTextWithoutProposals`. Les références `mcq-result-correct` et `mcq-result-correct-off` sont mises à jour (`tools/screen-render/main.cpp` construisait la lettre en rose) et contrôlées à l'œil ; les 42 autres sont identiques au pixel.

**Conséquences** — US-FW-013 CA-2 réécrit. Non constaté sur la dalle.

**Fichiers** : `lib/rendering/DisplayState.h`, `test/test_rendering/test_rendering.cpp`, `tools/screen-render/{main.cpp,references/mcq-result-correct*.png}`, `docs/specs/US-FW-013-resultat-dune-question.md`.

## #227 — docs(method): align CLAUDE.md and the screen-render README with the references

**Date** : 2026-12-16. **Contexte** : points relevés à la PR #283. `CLAUDE.md` et `docs/method/WORKFLOW.md` ne listaient pas le type `test`, déjà utilisé par sept PR (#274, #275, #279 à #281, #283, #284). Le README de `tools/screen-render` comptait « 25 + 7 » références alors que le dossier en contient 44.

**Décision (réalisation)** — compte vérifié dans `tools/screen-render/references/` : 25 + 7 `connection-lost-*` + 1 `question-title-cut` (#282, absent du README) + 5 variantes vivantes + 6 phases éteintes = 44. Le README donne le détail et le total. La limite « Écrans figés » est corrigée : les phases éteintes des six écrans qui clignotent ont une image depuis #284 ; restent sans image la suite du clignotement dans le temps et le redessin du seul bandeau de coupure (`bannerOnly`). Type `test` ajouté à `CLAUDE.md` et à `WORKFLOW.md` : tests ou références de test seuls, aucun code de production touché (un commit qui touche du code de production n'est jamais `test`).

**Conséquences** — la copie de `WORKFLOW.md` des dépôts hub et Angular reste à réaligner (elle est censée être identique dans les trois dépôts).

**Fichiers** : `CLAUDE.md`, `docs/method/WORKFLOW.md`, `tools/screen-render/README.md`, `docs/decisions/DECISIONS.md`.

## #228 — refactor(sound): read the sample sizes from the WAV header reader

**Date** : 2026-12-16. **Contexte** : dette « Décodeur de flux WAV : tailles d'échantillon écrites deux fois ». `WavStreamDecoder` écrivait `bytesPerSample = 2` et `maxChannels = 2`, qui redoublaient `supportedBitsPerSample = 16` et `maxChannels` de `WavHeaderReader` ; un lecteur d'en-tête qui accepterait 3 canaux aurait fait déborder le tampon `frame[4]` sans signal.

**Décision (réalisation, comportement inchangé)** — `WavHeaderReader` publie `supportedBitsPerSample`, `maxChannels`, `bytesPerSample` (dérivé des bits) et `maxFrameSize` ; il les lit lui-même pour son verdict. `WavStreamDecoder::bytesPerSample` disparaît (`JingleDownloader` lit `WavHeaderReader::bytesPerSample`) et le tampon de trame a pour taille `maxFrameSize` : la taille suit la limite acceptée par construction. Preuve : un test né rouge (constante absente, compilation) qui lie `maxChannels` à l'acceptation (`maxChannels` accepté, `maxChannels + 1` refusé). Aucun test de `wav_stream_decoder` ne voit un tampon de trame trop petit (mutant `maxFrameSize = bytesPerSample`, vert y compris sous ASan) : dette nommée. Un débordement par un en-tête à 3 canaux n'est pas atteignable par un test de comportement : le lecteur le refuse, c'est la dérivation qui l'empêche.

**Fichiers** : `lib/sound/WavHeaderReader.h`, `lib/sound/WavStreamDecoder.h`, `lib/sound/JingleDownloader.h`, `test/test_wav_header_reader/test_wav_header_reader.cpp`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #229 — refactor(rendering): separate the region redraws from the screen interface

**Date** : 2026-12-16. **Contexte** : dette « `Screen` porte le redessin de région que ses producteurs n'appellent pas » (décisions #207 et #208) : `RedrawHighlightedZone` et les deux `RedrawBanner` étaient sur `Screen` pour que `RetainingScreen` et `TappableZonesScreen` les relaient, alors que seuls `RetainingScreen::Animate` et `GfxScreen` s'en servent ; `LcdRenderer`, `ScreenLocalFeedback`, `LoginOutcomeDisplay` et `InitScreenDisplay` n'appellent que `Display`.

**Choix d'Olivier** : « Direct vers `GfxScreen` » ; écartée : une interface distincte implémentée aussi par la chaîne de décorateurs (les relais auraient survécu).

**Décision (réalisation, comportement inchangé)** — nouvelle interface `RegionRedrawer` (`lib/rendering/RegionRedrawer.h`) avec les trois redessins ; `Screen` ne garde que `Display` ; `GfxScreen` implémente `Screen` et `RegionRedrawer` ; `RetainingScreen` reçoit un `RegionRedrawer&` en plus du `Screen&` (`main.cpp` lui donne `gfxScreen`) et `Animate` l'appelle. Les trois relais de `RetainingScreen` et de `TappableZonesScreen` sont supprimés, avec leurs tests de relais : le redessin ne touche pas aux zones tactiles, `TappableZonesScreen` n'a plus à le dire (US-FW-016 CA-4 reste tenu : le redessin ne passe plus par lui). Les tests d'animation de `RetainingScreen` passent sur `MockRegionRedrawer`. Test ajouté : `Animate` redessine par le `RegionRedrawer` donné et jamais par le `Screen` (mutation : permuter les deux appels).

**Conséquences** — dette soldée, supprimée de `DEBTS.md`. Les décisions #207 et #208 gardent leur texte d'origine (`Screen::RedrawHighlightedZone`, `Screen::RedrawBanner`) : lire `RegionRedrawer` depuis #229. US-FW-016 CA-8 mis à jour.

**Fichiers** : `lib/rendering/{RegionRedrawer,Screen,RetainingScreen,TappableZonesScreen}.h`, `src/{GfxScreen.h,main.cpp}`, tests `test_retaining_screen`, `test_tappable_zones`, `test_connection`, `test/mocks/ScreenMocks.h`, `DEBTS.md`, US-FW-016.

## #230 — refactor(startup): name the login rule after the login, not the startup

**Date** : 2026-12-17. **Contexte** : dette « `StopsTheStartup` sert aussi la reconnexion » : la règle « `401` ou `400` arrête le login » (`LoginResult.h`) est lue par `TokenAcquisition`, `StartupSequence`, `LoginOutcomeDisplay` et, depuis la décision #211, par `TokenSessionMessageSender` à la reconnexion ; son nom ne disait que le démarrage.

**Décision (réalisation, comportement inchangé)** — `StopsTheStartup` devient `StopsTheLogin` (choix d'Olivier, carte du 2026-12-17, contre `IsRefusedLogin` et `IsDefinitiveLoginFailure`) : seul le mot faux change, le verbe et l'objet « login » sont ceux des quatre lecteurs. Les décisions antérieures (#210, #211) gardent l'ancien nom, qui était celui du code à leur date.

**Conséquences** — la dette est soldée et retirée de `DEBTS.md`. Aucun test ne citait le nom : les tests existants prouvent le comportement inchangé.

**Fichiers** : `lib/startup/LoginResult.h`, `lib/startup/TokenAcquisition.h`, `lib/startup/StartupSequence.h`, `lib/startup/LoginOutcomeDisplay.h`, `lib/session/TokenSessionMessageSender.h`, `docs/specs/US-FW-006-se-reconnecter-ou-etre-elimine.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #231 — docs(specs): configure the buzzer from its own access point

**Date** : 2026-12-17. **Contexte** : US-FW-022 (décision #65) fixait la cible (Wi-Fi, hub et compte reçus à l'exécution, un seul binaire pour les dix buzzers) mais reportait le canal, le stockage, le déclencheur et la sortie, faute d'application mobile. Le réel à `7bbede5` : Wi-Fi et compte compilés depuis `src/secrets.h`, `192.168.1.183:3000` écrit deux fois dans `main.cpp`, aucune occurrence de `Preferences`, `nvs` ou `qrcode` ; partition `nvs` de 20 Kio présente (`partitions-no-ota.csv`). Session de cadrage seul (skill `grill-cadrage`), sans code.

**Choix d'Olivier** (huit cartes, 2026-12-17, les huit recommandations retenues) —
- **Canal : point d'accès du buzzer et page web.** Écartés : le câble USB depuis le PC (il faut le PC à chaque changement de réseau), le BLE avec une application (application à écrire, pile lourde sur le Basic), un nouveau report. Le NFC est abandonné (absent de la carte).
- **Adresse du hub saisie dans la page.** Écartés : la découverte mDNS (une PR hub ; chez des amis le Wi-Fi change aussi, la page est rouverte de toute façon), les deux.
- **Page pré-remplie, mots de passe jamais réaffichés** (champ vide = valeur enregistrée). Écartés : tout en clair, un formulaire vide.
- **Entrée en D6 : aucune configuration valide, bouton rouge tenu à l'allumage, ou Wi-Fi non connecté après un délai.** Écartés : sans délai (attente sans fin sur un réseau absent), sans configuration seulement (reflash pour changer de réseau).
- **Validation : enregistrer puis redémarrer.** Écartés : tester Wi-Fi et login avant d'enregistrer (point d'accès et station simultanés, le téléphone peut décrocher), reprendre sans redémarrer (`setup()` à rendre réentrant).
- **Point d'accès WPA2, mot de passe tiré à chaque entrée et porté par le QR `WIFI:`.** Écartés : ouvert, mot de passe fixe compilé.
- **Portail captif.** Écartés : l'adresse écrite sur D6 (contredit la règle « aucune consigne », décision #33), un second QR.
- **`secrets.h` supprimé.** Écarté : le garder en valeurs par défaut (deux sources de configuration).

**Choix de Claude, à relire en PR** —
- **Délai du Wi-Fi de 30 s** (CA-11), **redémarrage 2 s** après la réponse (CA-16) : non mesurés (constat 4).
- **Bornes des champs** (CA-7) : SSID 1 à 32 octets, Wi-Fi 8 à 63 (WPA2, réseau ouvert non pris en charge, constat 3), hôte 1 à 253 sans espace, port 1 à 65535, nom 1 à 64, mot de passe du compte 12 à 72 (US-002 du hub). Formulaire borné à 1 024 octets (comme la ligne d'en-tête du jingle, #185).
- **Mot de passe vide** (CA-15) : vaut l'enregistré seulement si l'identifiant associé (SSID, nom) est inchangé ; sinon fautif. Évite de garder le mot de passe d'un autre réseau.
- **Configuration invalide = absente** (CA-8, CA-17) : une écriture interrompue ramène D6, jamais un mélange.
- **Nom du point d'accès `BuzzOLive-XXXX`** (4 chiffres hexadécimaux de la MAC), mot de passe de 12 caractères `a-z` `2-9` (aucun échappement `WIFI:`) : QR de 44 octets, version 3, 8 px par module.
- **D6 sans limite de temps** ; port pré-rempli à `3000` sans configuration ; page sans JavaScript, valeurs échappées en HTML.
- **Bouton lu une fois à l'allumage** (CA-10), après l'anti-rebond de 30 ms (#203) : `setup()` reste bloquant (US-FW-005 CA-11 inchangé). Un `401` garde l'écran de refus ; on rallume bouton tenu.
- **Fichier renommé** `US-FW-022-parametrage-par-point-dacces.md` (le titre « NFC ou QR code » était faux) ; CA-1 à CA-6 gardés, CA-4 mis à jour (D6 jamais dans un mode armé), constats réécrits (huit).
- **Découpage en quatre tranches** (une PR chacune) : `chore(config)` configuration et validation, `chore(rendering)` D6, `chore(config)` page et formulaire, `feat(config)` point d'accès, portail, `nvs`, entrées et suppression de `secrets.h`. Tout est jouable sur le Basic.

**Conséquences** — US-FW-022 passe en couche « logique et rendu », 18 CA (0 tenu, CA-4 en partie). US-FW-005 : CA-2 marqué à réécrire par US-FW-022 CA-11, le hors-périmètre et la dette d'adresse renvoient à #231. `README` des specs : ligne d'index, matériel (le module NFC remplacé par le point d'accès), table CDC. `DEBTS.md` : « Paramétrage NFC non spécifié » remplacée par « Configuration à l'exécution : rien d'implémenté, choix non mesurés » ; « Configuration maquettée sans déclencheur, canal ni report » réduite à l'habillage et au bandeau ; « Adresse du hub en dur, en HTTP clair » et « Configuration (écran D6) : preuves manquantes » mises à jour. Hub : aucun changement. Le CDC §2 (module NFC) n'est pas modifié.

**Fichiers** : `docs/specs/US-FW-022-parametrage-par-point-dacces.md` (renommé), `docs/specs/US-FW-005-demarrer-et-sauthentifier.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #232 — chore(config): read and validate the buzzer configuration

**Date** : 2026-12-17. **Contexte** : tranche 1 de US-FW-022 (décision #231, « Découpage proposé », point 1) : la configuration, sa validation et sa lecture par un port de stockage (CA-7, CA-8, CA-17), code dormant en `lib/`, testé en natif. Ni `src/main.cpp`, ni `secrets.h`, ni adaptateur ESP32 touchés : l'adaptateur `nvs` est à la tranche 4.

**Choix d'Olivier** (brief de la session) —
- **Bornes de CA-7 telles quelles** : SSID 1 à 32 octets, mot de passe Wi-Fi 8 à 63 (réseau ouvert non pris en charge), hôte 1 à 253 sans espace, port 1 à 65535, nom du compte 1 à 64, mot de passe du compte 12 à 72. Aucune normalisation.
- **Un seul bloc** : les six champs sérialisés en une seule valeur JSON (ArduinoJson 7, déjà dans `[env]`) sous une seule clé. Port de stockage minimal : lire une chaîne (absente possible), écrire une chaîne. L'écriture d'une clé `nvs` est atomique : aucun mélange d'ancienne et de nouvelle valeur par construction. Un bloc illisible, incomplet (champ manquant ou de mauvais type) ou invalide (CA-7) est **absent** (CA-8, CA-17), sans message d'erreur ; CA-17 se prouve par un bloc tronqué.
- **La validation rend la liste des champs fautifs** (vide = valide), pour que la tranche 3 affiche un message sous chacun (CA-15).
- **Constat reporté** (US-FW-022 constat 9) : « sans espace » veut dire aucun octet 0x20 ; tabulation et caractères de contrôle ne sont pas refusés.

**Choix de Claude, à relire en PR** —
- Dossier `lib/config/` : `BuzzerConfiguration` (struct de six champs, port en `int`), `InvalidFields` et l'énumération `ConfigurationField` (`ConfigurationValidation.h`, ordre de la page), le port `ConfigurationStorage` (`Read`, `Write`), `ConfigurationStore` (`Load`, `Save`). Pas de Value Object par champ.
- Bloc JSON : un objet aux clés `wifiSsid`, `wifiPassword`, `hubHost`, `hubPort` (nombre), `accountName`, `accountPassword` (structure privée `ConfigurationStore::Keys` depuis l'itération de revue). Au plus ~600 octets avant échappement.
- Un champ manquant ou d'un autre type est lu vide (`0` pour le port) puis refusé par la validation, toutes les bornes basses étant d'au moins 1 : pas de contrôle de type séparé. Une erreur d'ArduinoJson rend le bloc absent : sans elle, un bloc privé de son seul `}` final passait (ArduinoJson garde le document lu en partie).
- `Save` sérialise sans valider : la tranche 3 n'enregistre qu'une configuration valide (CA-16).

**Conséquences** — US-FW-022 : CA-7 tenu, CA-8 et CA-17 en partie (adaptateur `nvs`, câblage et smoke du flash à la tranche 4), constat 9 ajouté. `DEBTS.md` : « Configuration à l'exécution : rien d'implémenté » devient « lue et validée, rien de câblé ». Le build `esp32` ne compile pas `lib/config/` (aucun `#include` depuis `src/`).

**Itération de revue** (revue de la PR #294) —
- **Corrigé** : `Load` relisait chaque texte par `| ""` (un `const char*`), coupé au premier octet 0x00 : un hôte `"hub\0x"` revenait `"hub"`, une normalisation contraire à CA-7. Les textes sont relus par `| std::string`, qu'ArduinoJson 7.4.3 remplit avec leur longueur ; la sérialisation garde l'octet (`TextFormatter` écrit `\u0000`) et la lecture le décode. Prouvé sur les cinq champs texte (`NullByteInTextFieldTest`).
- **Corrigé** : les blocs inutilisables des tests dérivent du bloc valide, un seul défaut chacun ; `hubPort` est initialisé à 0 ; les clés (`ConfigurationStore::Keys`) et la borne de longueur (lambda local de `InvalidFields`) sortent de l'interface publique. Le test écrit les clés en clair : elles figent le format du bloc enregistré.
- **Constat** (US-FW-022 constat 10) : un contenu après le bloc (`{...}garbage`) est ignoré, la configuration est présente. Risque faible grâce à l'écriture atomique ; à rouvrir avec l'adaptateur `nvs` (tranche 4).
- **Dette** (`DEBTS.md`, « Configuration à l'exécution ») : `Save` ne valide pas ; la tranche 3 valide avant d'appeler `Save`.

**Fichiers** : `lib/config/{BuzzerConfiguration,ConfigurationValidation,ConfigurationStorage,ConfigurationStore}.h`, tests `test_configuration_validation`, `test_configuration_store`, `test/mocks/ConfigurationFakes.h`, `docs/specs/US-FW-022-parametrage-par-point-dacces.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #233 — chore(rendering): show the configuration screen with its QR code

**Date** : 2026-12-17. **Contexte** : tranche 2 de US-FW-022 (décision #231, « Découpage proposé », point 2) : l'écran D6 (CA-1 à CA-6), code dormant, avec le rendu PC (`screen-render`) et ses images de référence. `ScreenModel` n'avait aucune variante pour D6 ; `LGFXBase::qrcode` de LovyanGFX 1.3.0 (`dd228d1`) relue : il cherche la version de 1 à 40 au niveau de correction bas, prend un module de ⌊largeur ÷ côté⌋ px et centre le QR dans le carré, le reste peint en blanc : ce que dit CA-6.

**Choix d'Olivier** (cartes du 2026-12-17) —
- **Type `chore`** : D6 est du code dormant, aucun code de `src/main.cpp` ne l'appelle. Pas de smoke test : la lecture au téléphone est au smoke de la tranche 4.
- **Trois références de plus** (44 → 47) dans `tools/screen-render`, sous le bandeau d'init : `configuration`, la chaîne `WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;` de CA-12 (44 octets, version 3, modules de 8 px, valeurs plausibles fixes) ; c'est le QR de production, donc aussi celui que le smoke de la tranche 4 fera lire à un téléphone Android et à un iPhone (CA-6 citait les QR de 26 et de 140 caractères, écrits le 2026-11-22 avant que CA-12 fixe la chaîne) ; `configuration-321-bytes` (321 octets, version 11, modules de 4 px) ; `configuration-without-card`, le repli de CA-2.
- **Le QR relu sur PC** : `scripts/read-qr-codes.py` (unittest, zxing-cpp 3.2.2 épinglé dans `scripts/requirements-read-qr-codes.txt`, qui inclut le Pillow de `compare-screens.py`, installé `--only-binary :all:`) décode les rendus de la CI et exige la chaîne octet pour octet et la version de la table de la spec. La table « écran → chaîne attendue » est écrite dans le script, pas relue dans le code qui dessine (même principe que `overflow-check`, décision #222). Le job `screen-render` le lance ; ses tests (`test_read_qr_codes.py`) tournent dans `native-tests` avec les autres scripts Python.

**Choix de Claude, à relire en PR** —
- **`ConfigurationScreen { title, std::optional<std::string> qrText }`** dans `ScreenModel` ; `std::nullopt` est le repli sans carte (CA-2) plutôt qu'une chaîne vide, pour que « vide » ne veuille pas dire deux choses. Le titre vient de `DisplayState::ConfigurationTitle`.
- **`ScreenPresenter::ScreenForConfiguration`** garde la chaîne de 1 à 321 octets sans octet nul (`MaxQrTextBytes`, privé), sinon le titre seul.
- **`ConfigurationScreenDisplay` (`lib/startup/`)** plutôt qu'une méthode de `LcdRenderer` (que le brief proposait, et que la colonne « Preuve » de CA-1 citait) : D6 est un écran de démarrage, montré hors de tout message du hub, comme l'init (`InitScreenDisplay`) et le refus (`LoginOutcomeDisplay`) ; il ne reçoit qu'un `Screen&`, donc ni le mode ni le hub (CA-4 par construction). La tranche 4 le branchera sur `tappableZonesScreen`, comme les deux autres (CA-3 prouvé par ce chemin).
- **`RetainingScreen`** transmet D6 tel quel par `Forward`, comme le refus du login : rien d'atténué n'est retenu pour lui (D6 n'arrive jamais pendant une coupure), et `Forward` arrête le clignotement de l'écran d'avant (CA-1, statique). `TappableZonesScreen` n'est pas touché : son repli générique masque déjà les zones.
- **`ConfigurationLayout` (`lib/rendering/`)** porte la géométrie, écrite une fois et testée en natif avec les polices réelles : titre mesuré en Oswald 48 (235 px), écart de 48 px, carte de 288 px, ligne centrée (titre à x 114, carte de x 397 à 685, y 126 à 414, carré du QR à x 417, y 146, 248 px). `GfxScreen::ShowConfiguration` ne fait que dessiner : titre en `middle_left` à son x, carte `fillSmoothRoundRect` de coins de 20 px, `lcd.qrcode(chaîne, 417, 146, 248, 1)` ; sans chaîne, `Show` (le titre centré dans 780 × 400 px, comme un écran de texte).
- **Fond violet** (`Palette::Background`, `#5228d4`) : CA-5, rédigé le 2026-11-22, disait « fond noir », comme les CA d'écran écrits avant le jalon des maquettes (#128, #130) ; tous les écrans sont violets et la maquette `start-06-config` aussi. Le constat 11 qui le reportait est retiré à l'itération de revue : CA-5 dit désormais « fond violet `#5228d4` (décision #128) », comme US-FW-013 CA-13. Réversible (une ligne de `GfxScreen::ShowConfiguration`) si Olivier veut D6 sur fond noir.
- **La chaîne de 321 octets** est en minuscules et chiffres (mode octet, celui des capacités de la table) ; elle est écrite deux fois exprès, dans `main.cpp` et dans le script.

**Preuves** — tests natifs (googletest 1.14.0 et g++ 13 hors PlatformIO, le registre étant bloqué ici) : 60 suites, 2 172 tests verts (+14). Rendu (LovyanGFX 1.3.0, g++ 13, `-DLGFX_LINUX_FB`) : 47 rendus identiques au pixel aux références ; les 44 anciennes inchangées ; `read-qr-codes.py` relit la version 3 et la version 11 ; `redraw-check` 49 vérifications, `overflow-check` 362, aucun échec. Mutants tués : bornes (`<` au lieu de `<=`, 322, vide, octet nul), égalité du modèle (titre, chaîne), bandeau sans liaison coupée, cas `ConfigurationScreen` qui ne vide pas les zones, D6 sans `Forward` (le clignotement continue), D6 non transmis, mise en page en constantes (x 114, x 397), titre mesuré en 38 px, centre du titre sur le haut de la carte, QR sans son remplissage haut ; au rendu, le QR du titre au lieu de la chaîne (relu faux) et un carré de 240 px (pixels différents). Build `esp32` non exécuté ici : la CI fait foi.

**Conséquences** — US-FW-022 : CA-1 à CA-3 tenus, CA-5 et CA-6 implémentés (rendu PC, jamais vus sur la dalle ni lus par un téléphone), CA-4 toujours en partie ; CA-5 dit « fond violet `#5228d4` (décision #128) » ; la preuve de CA-6 cite le QR de 44 octets. `DEBTS.md` : « Configuration (écran D6) : preuves manquantes » devient « jamais vue sur la dalle ni lue par un téléphone » (smoke de la tranche 4) ; « Configuration à l'exécution » et « habillage et bandeau » mis à jour. `tools/screen-render/README.md` : 47 références, section de relecture des QR.

**Fichiers** : `lib/rendering/{ScreenModel,ScreenPresenter,DisplayState,RetainingScreen,ConfigurationLayout}.h`, `lib/startup/ConfigurationScreenDisplay.h`, `src/GfxScreen.h`, `tools/screen-render/{main.cpp,README.md,references/configuration*.png}`, `scripts/{read-qr-codes.py,test_read_qr_codes.py,requirements-read-qr-codes.txt}`, `.github/workflows/ci.yml`, tests `test_screen_presenter`, `test_screen_model`, `test_startup`, `test_retaining_screen`, `test_configuration_layout`, `docs/specs/US-FW-022-parametrage-par-point-dacces.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #234 — chore(config): render the configuration page and save its form

**Date** : 2026-12-17. **Contexte** : tranche 3 de US-FW-022 (décision #231, « Découpage proposé », point 3) : la page de configuration, son rendu et le traitement du formulaire (CA-14 à CA-16), code dormant en `lib/config/`, testé en natif. Ni serveur HTTP, ni point d'accès, ni DNS, ni adaptateur `nvs`, ni `ESP.restart()` : tranche 4. CA-14 dit « avec une configuration enregistrée, même invalide », alors que `ConfigurationStore::Load` rend une configuration invalide absente (CA-8).

**Choix confirmés par Olivier** (carte du 2026-12-17) —
- **Mot de passe vide** (CA-15) : vaut l'enregistré seulement si une configuration est enregistrée **et** que son identifiant (SSID pour le Wi-Fi, nom pour le compte) est inchangé ; sinon fautif.
- **Redémarrage 2 s après la réponse** (CA-16) : `ConfigurationPage::RestartDelayMilliseconds`, écrit une fois.
- **30 s d'attente du Wi-Fi** (CA-11, inchangé) : gardé pour la tranche 4. Les deux délais restent à remesurer au smoke de la tranche 4 (US-FW-022 constat 4).

**Choix de Claude, à relire en PR** —
- **« Même invalide »** : `ConfigurationStore::LoadAsSaved` lit le bloc sans la validation de CA-7 ; `Load` la garde en validant ce que rend `LoadAsSaved` (comportement de CA-8 inchangé, `test_configuration_store` vert sans modification de ses assertions). Bloc illisible = sans configuration ; champ manquant pré-rempli vide, port `0` (US-FW-022 constat 15). La même lecture sert au mot de passe vide de CA-15.
- **Trois unités** : `ConfigurationForm.h` (les six champs saisis en texte, la table `FormFields` — nom, libellé, type, valeur, dans l'ordre de la page — et `DecodedForm`, lecture du corps `application/x-www-form-urlencoded`) ; `ConfigurationPageHtml.h` (espace de noms : la page, l'échappement HTML de `& < > " '`, les messages) ; `ConfigurationPage.h` (`Get`, `Post`, `Poll` : lit, valide avec `InvalidFields` avant tout `Save`, enregistre une fois, demande le redémarrage). Port `Restarter` (`Restart()`), horloge `Clock` existante.
- **Taille avant lecture** : `Post(contentLength, readBody)` : au-delà de 1 024 octets annoncés, `413` sans appeler `readBody` ; un corps lu de plus de 1 024 octets, quelle que soit la taille annoncée, reçoit le même `413`, rien n'est enregistré (itération de revue ; constat 16 : le `WebServer` d'Arduino lit lui-même les formulaires, à vérifier à la tranche 4). Le port pré-rempli sans configuration est nommé une fois (`ConfigurationPage::DefaultHubPort`).
- **Redémarrage piloté par l'horloge** : `Post` note l'instant de l'enregistrement, `Poll` (appelé par la boucle) appelle `Restarter::Restart` quand 2 s sont écoulées ; aucun `delay()`. La réponse est rendue avant, rien n'est demandé pendant le `POST`.
- **Bornes de CA-7 nommées une fois** (`ConfigurationBounds` dans `ConfigurationValidation.h`) : la validation et les messages de la page les lisent (pas de nombre écrit deux fois).
- **Trous du CDC tranchés d'office** (hors partie jouée ; US-FW-022 constats 11 à 16) : textes de la page et des messages, `200` pour un formulaire refusé, `413` pour un trop long (11) ; `+`, `%XX`, `%` mal formé gardé tel quel, noms non décodés, champ en double : le dernier, champ absent : vide (12) ; port fait de chiffres seuls, zéros de tête acceptés (13) ; page UTF-8, octets gardés sans contrôle (14) ; « enregistrée, même invalide » = bloc lisible (15) ; borne sur la taille annoncée, délai compté depuis le `POST` (16). Note sur les mots de passe vides montrée seulement s'il y a une configuration enregistrée (sans elle, un mot de passe vide est fautif).

**Preuves** — tests natifs (googletest 1.17.0, ArduinoJson 7.4.3 et g++ 13.3 hors PlatformIO) : 62 suites, 2 243 tests verts (+71 : `test_configuration_page` 55, `test_configuration_form` 16) ; couverture de `lib/config/` mesurée hors CI par gcovr : 97 % des lignes (les lignes manquantes sont des accolades et le `return ""` après un `switch` exhaustif). Mutants tués à la main (détail dans chaque commit) : note toujours montrée ; `>` au lieu de `>=` sur le délai ; redémarrage sans enregistrement ; identifiant du compte pour le mot de passe Wi-Fi ; port sans garde au-delà de 65535, chiffres bornés à `8` ou à partir de `1` ; `>=` au lieu de `>` sur 1 024 ; `%` sans contrôle du premier ou du second chiffre ; première valeur gardée, coupe au dernier `=`, champ sans `=` pris pour sa valeur, noms décodés ; erreur d'ArduinoJson ignorée, port manquant lu 3000 ; `-Werror=switch` mord sur `ErrorMessage`. Build `esp32` non exécuté ici (et `lib/config/` n'est inclus par aucun code de `src/`) : la CI fait foi. Itération de revue : trois tests nés verts (mot de passe vide sans configuration enregistrée : fautif, rien d'enregistré ; formulaire refusé sans configuration : pas de note ; mot de passe enregistré hors bornes gardé : fautif) et un cycle rouge-vert (corps lu de plus de 1 024 octets) : 62 suites, 2 249 tests verts (+6, `test_configuration_page` 61). Mutants : note forcée à vrai sur le formulaire refusé ; mot de passe gardé exempté de validation ; `>=` au lieu de `>` sur la taille lue. Le mutant « retirer `saved &&` » de `PasswordToSave` lit un `optional` vide (comportement indéfini) : tué seulement sous `-D_GLIBCXX_ASSERTIONS` (assertion de `optional`), il survit en silence dans le build des tests sans ce drapeau.

**Conséquences** — US-FW-022 : CA-14 à CA-16 tenus en logique, constats 11 à 16. `DEBTS.md` : « Configuration à l'exécution » devient « page et formulaire en logique, rien de câblé » ; la mention « `Save` ne valide pas » est soldée (la page valide avant d'appeler `Save`). `README` des specs : ligne d'index.

**Fichiers** : `lib/config/{ConfigurationForm,ConfigurationPage,ConfigurationPageHtml,Restarter,ConfigurationStore,ConfigurationValidation}.h`, tests `test_configuration_page`, `test_configuration_form`, `test_configuration_store` (égalité déplacée dans les doublures), `test/mocks/ConfigurationFakes.h`, `docs/specs/US-FW-022-parametrage-par-point-dacces.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #235 — feat(config): configure the buzzer from a phone through its access point

**Date** : 2026-12-18. **Contexte** : tranche 4 de US-FW-022 (décision #231, « Découpage proposé », point 4) : le point d'accès, le portail captif, le stockage `nvs`, les trois entrées (CA-9 à CA-13) et la suppression de `secrets.h` (CA-18), plus ce que les tranches 1 à 3 laissaient au câblage (CA-4, CA-8, CA-15 constat 16, CA-16, CA-17). Le réel à `b064099` : Wi-Fi et compte compilés depuis `src/secrets.h`, `192.168.1.183` et `3000` écrits deux fois dans `src/main.cpp`, `lib/config/` et `ConfigurationScreenDisplay` appelés par aucun code de `src/`.

**Choix d'Olivier** (brief de la session, à ne pas rouvrir) —
- **30 s d'attente du Wi-Fi** après `WiFi.begin`, puis D6 (CA-11) ; redémarrage 2 s après l'enregistrement et mot de passe vide gardé seulement si l'identifiant est inchangé (déjà codés, décision #234).
- **Une seule PR** pour toute la tranche 4.
- **Corps du formulaire par le `WebServer` d'Arduino 2.0.17** avec un gestionnaire maison dont `canRaw()` rend vrai : le serveur lit toujours tout le corps jusqu'à `Content-Length` (`Parsing.cpp`, lu à la balise), le gestionnaire n'en garde que 1 025 octets au plus ; sans gestionnaire `raw`, le serveur alloue tout le corps d'un bloc : écarté. `ConfigurationPage::Post` (taille annoncée, fonction qui rend le corps) reste la logique ; US-FW-022 constat 16 réécrit (« sans que le corps soit gardé », et non « sans lecture »).
- **Plus de smoke test à la main ni de script PowerShell** : ce qui ne se prouve que sur le Basic (point d'accès, QR lu par un Android et un iPhone, portail captif, enregistrement puis redémarrage, rallumage bouton tenu, box coupée 30 s, flash qui garde la configuration) est une section « Contrôle à la main sur le Basic » du corps de la PR #297, gestes numérotés avec leur résultat attendu et leur CA. La fusion attend ce contrôle (recommandation).

**Choix de Claude, à relire en PR** —
- **Décisions d'entrée en `lib/startup/`**, testées en natif (`test_configuration_entry`) : `PowerOnButton` (le bouton lu, 30 ms d'attente par `Sleeper` et `ButtonDebounce::WindowMilliseconds`, relu ; relâché à la première lecture, aucune attente), `StationConnection` (port `WifiStation`, horloge et `Sleeper` : `WiFi.status()` relu toutes les 100 ms, abandon à 30 000 ms depuis l'appel de `WiFi.begin`), `StartupModeSelector::ConfigurationToPlay` (configuration lue d'abord : absente, ni bouton ni Wi-Fi ; puis bouton ; puis Wi-Fi ; sans valeur = mode configuration). `ConfigurationModeEntry` (ports `AccessPoint` et `RandomSource`, `ConfigurationScreenDisplay`) ouvre le point d'accès et montre D6 avec le même mot de passe, tiré une fois.
- **Nom, mot de passe et chaîne du QR en `lib/config/AccessPointCredentials.h`** (`AccessPointName`, `AccessPointPassword`, `AccessPointQrText`, `MacAddress`) ; la source aléatoire est injectée. La MAC est celle du **point d'accès** (`WiFi.softAPmacAddress`) ; `WiFi.mode(WIFI_AP)` (station coupée, radio allumée) précède le tirage, `esp_random` n'étant vraiment aléatoire que radio allumée (US-FW-022 constats 17, 18).
- **`FormBodyBuffer` (`lib/config/`)** : `Start(taille annoncée)`, `Append(morceau)`, `Take()` ; rien gardé au-delà de 1 024 octets annoncés, 1 025 au plus sinon ; `Take` vide le tampon et le ferme jusqu'au prochain `Start`, pour qu'aucun corps ne reste à la requête suivante (formulaire `multipart`, que le serveur ne passe pas par morceaux ; requête interrompue). `ConfigurationPage::MaxFormBytes` devient public pour que la borne soit écrite une fois.
- **`ConfigurationRequests` (`lib/config/`, itération de revue)** : la logique du portail, testée en natif (`ConfigurationRequestsTest`) : `BodyStarted`, `BodyReceived`, `BodyAborted`, `Respond(isPost, taille annoncée)` ; le corps (`FormBodyBuffer`) est pris à chaque réponse et à l'abandon. L'adaptateur ne fait que transmettre.
- **Un gestionnaire HTTP unique** (`src/ConfigurationPortal`) pour toute URL et toute méthode, qui transmet à `ConfigurationRequests` : `POST` → `Post`, toute autre méthode → `Get`, réponse `text/html; charset=utf-8` envoyée avec sa longueur ; le DNS (port 53, `*`) répond l'adresse lue sur le point d'accès (`WiFi.softAPIP()`), écrite une seule fois, dans `src/WiFiAccessPoint.cpp` (US-FW-022 constat 19).
- **Une seule copie de la configuration** : `BuzzerConfiguration buzzerConfiguration` (global de `main.cpp`) remplie par `setup()` ; `HttpTokenFetcher` (constructeur changé : poster et configuration) et `WebSocketConnectionOpener` la lisent par référence au moment du login et de l'ouverture : l'hôte et le port ne sont écrits nulle part. Le test `PostsTheSerializedCredentialsToTheLoginRoute`, couvert par le nouveau, est retiré.
- **Adaptateur `nvs`** : `Preferences`, espace de noms `buzzer`, clé `configuration`, `putString` et `getString` ; un espace de noms absent (lecture seule) ou une clé absente : aucune configuration. Constat 10 vérifié et clos : `getString` s'arrête au premier octet nul, que le bloc JSON ne contient pas ; aucune lecture ne peut laisser d'octet après le bloc. Un `putString` en échec n'est pas signalé (constat 21).
- **`WiFi.persistent(false)` au début de `setup()`** (itération de revue) : `_persistent` vaut `true` par défaut en 2.0.17 (`WiFiGeneric.cpp`), et `softAP` comme `begin` écrivaient alors leur réglage dans l'espace du pilote de la partition `nvs` ; avec `false`, chaque initialisation du pilote pose `esp_wifi_set_storage(WIFI_STORAGE_RAM)` : le mot de passe du point d'accès n'est jamais enregistré (CA-12, constat 18). La MAC du point d'accès est écrite sur le port série à l'entrée en mode configuration (contrôle à la main du nom), jamais le mot de passe.
- **`loop()` en mode configuration** : portail (`DNSServer::processNextRequest`, `WebServer::handleClient`) puis `ConfigurationPage::Poll`, rien d'autre (CA-4 au câblage). `EspRestarter` derrière `Restarter`.
- **Garde CI de CA-18** dans le job `esp32-build`, à la place de la copie de `secrets.h.example` : aucune occurrence de `secrets.h`, `WIFI_SSID`, `WIFI_PASSWORD`, `HUB_USERNAME`, `HUB_PASSWORD`, `192.168.1.` dans `src/` et `lib/` (`192.168.4.1` reste permis). `src/secrets.h` reste dans `.gitignore`, pour qu'une ancienne copie locale ne soit pas versionnée. Le port `3000` pré-rempli par la page (CA-14) reste : une valeur proposée, pas un port de connexion compilé.

**Preuves** — tests natifs hors PlatformIO (googletest 1.14.0 du paquet Ubuntu, ArduinoJson 7.4.3, g++ 13, `-Wall -Wextra -Werror -Werror=switch -D_GLIBCXX_ASSERTIONS`) : 64 suites, 2 278 tests verts (+31 : `test_access_point` 6, `test_configuration_entry` 12, `FormBodyBufferTest` 7, `ConfigurationRequestsTest` 4 ; `test_http_token_fetcher` +1 −1 ; avant l'itération de revue : 2 273, `test_configuration_entry` 11, et non 12 et 8 comme écrit d'abord) ; la CI de la PR #297 (googletest 1.17.0) fait foi, son décompte est dans le corps de la PR. Mutants tués à la main (détail dans chaque commit `spec:`) : chiffre haut d'un octet omis sous 0x10 ; alphabet avec 0 et 1 ; nombre borné à 33 au lieu du reste ; mot de passe du QR tiré à part (survivait avec douze nombres dans la source simulée, tué avec treize) ; borne d'un morceau sans compter les octets gardés ; `>=` au lieu de `>` sur la taille annoncée ; corps précédent non vidé au `Start` ; à la revue : `powerOnButton.IsHeld() || !configuration` (le bouton lu avant la configuration, `StartupModeSelectorTest.DoesNotReadTheButtonWhenNoConfigurationIsSaved`). **Cycle, tel qu'il est** (aucune réécriture d'historique) : les `green:` `e272566`, `5d8787b` et le `spec:` `7ea4586` ne compilent pas avec `-Wextra -Werror` (paramètre `announcedLength` inutilisé, `lib/config/FormBodyBuffer.h:13`) ; huit `red:` échouent à la compilation et non sur l'assertion (`a95876a`, `9a824e9`, `13b62e7`, `8c26d26`, `ec0c057`, `9d80d1e`, `700cc4c`, `491629b`) ; les commits de `d0803be` à `64cd4de` ne construisent pas `esp32`. Les commits de l'itération de revue compilent avec ces drapeaux, leurs `red:` échouent sur l'assertion. La garde CI de CA-18 mord (sonde locale hors dépôt : `#include "secrets.h"`, `WIFI_SSID`, `HUB_PASSWORD`, `"192.168.1.183"` la font échouer, `"192.168.4.1"` non). Build `esp32` (CI, run 50188423542) : flash 74,9 % (1 521 933 octets sur 2 031 616, contre 1 468 173, +53 760) ; `esp32-advance` : 1 522 169 octets (contre 1 468 429, +53 740). Adaptateurs de `src/` sans test natif : compilés par la CI, rien n'est constaté sur le Basic.

**Conséquences** — US-FW-022 : CA-9 à CA-11, CA-15, CA-18 tenus ; CA-4, CA-8, CA-12, CA-13, CA-16, CA-17 implémentés ; CA-5, CA-6 attendent la dalle et un téléphone ; constats 4, 10, 14, 16 mis à jour, 17 à 21 ajoutés (17 confirmé et 21 laissé en dette par Olivier le 2026-12-18, deux cartes). US-FW-005 : CA-2 réécrit (30 s puis le mode configuration), preuve de CA-3 renommée. `DEBTS.md` : « Adresse du hub en dur, en HTTP clair » réduite à « Login et page de configuration en HTTP clair » ; « Configuration à l'exécution » réduite aux adaptateurs non constatés et aux délais ; « D6 jamais vue sur la dalle » renvoie au contrôle à la main de la PR #297 ; `secrets.h` retiré de la dette Sonar et de « README vide ». `README` des specs : ligne d'index.

**Fichiers** : `lib/config/{AccessPointCredentials,RandomSource,FormBodyBuffer,ConfigurationRequests,ConfigurationPage}.h`, `lib/startup/{PowerOnButton,WifiStation,StationConnection,StartupModeSelector,AccessPoint,ConfigurationModeEntry,HttpTokenFetcher}.h`, `src/{PreferencesConfigurationStorage,ArduinoWifiStation,WiFiAccessPoint,EspRandomSource,EspRestarter,ConfigurationPortal,WebSocketConnectionOpener}.{h,cpp}`, `src/main.cpp`, `src/secrets.h.example` (supprimé), `.github/workflows/ci.yml`, `.gitignore`, tests `test_access_point`, `test_configuration_entry`, `test_configuration_page`, `test_http_token_fetcher`, `test/mocks/ConfigurationFakes.h`, `docs/specs/{US-FW-022-parametrage-par-point-dacces,US-FW-005-demarrer-et-sauthentifier,README}.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #236 — fix(session): render the opening auth_success when a renewal left first

**Date** : 2026-12-18. **Contexte** : la règle « le hub répond dans l'ordre d'envoi, une nouvelle connexion abandonne les attentes » était écrite deux fois, dans `AcceptedTokenTracker` (file des jetons en attente, décision #180) et dans le compteur `pendingAuthRefreshReplies` de `ConnectionEventHandler` (US-FW-007 CA-6). Dette « Jeton accepté : règle d'ordre écrite deux fois » (`DEBTS.md`), cible 1 de la priorisation du 2026-12-18.

**Choix d'Olivier** (carte du 2026-12-18) — option A : le suivi décide, le gestionnaire demande. Écartés : B (le gestionnaire garde la règle et le suivi la lit chez lui : le gestionnaire grossit, déjà à 8 dépendances), C (garder la dette).

**Choix de Claude, à relire en PR** —
- **`TokenKind { Auth, Refresh }`** dans `TokenSentListener.h` : `OnTokenSent(token, kind)`. Le sender dit le genre qu'il envoie ; le suivi range `{jeton, genre}` dans sa file.
- **`AcceptedTokenListener::OnAuthSuccess()` rend un booléen** : vrai quand l'`auth_success` répond à un `auth_refresh`. Le gestionnaire n'a plus de compteur : `answersAnAuthRefresh = isAuthSuccess && OnAuthSuccess()`. `PollSession` n'appelle plus que `PollLogin()`.
- **Deux écarts de comportement, d'où `fix` et non `refactor` (revue indépendante)** : (1) un `auth_refresh` parti **avant** la réponse à l'`auth` de la même connexion : avant, le compteur à 1 rendait muette la réponse à l'`auth` (ni D4 ni liaison établie) ; maintenant elle est rendue et la suivante est muette ; tests `AnAuthRefreshSentBeforeTheReplyToTheAuthDoesNotTakeTheReplyToTheAuth` (suivi) et `AcceptedTokenFlowTest.TheAuthSuccessAnsweringTheAuthIsRenderedEvenWhenAnAuthRefreshLeftBeforeIt` (de bout en bout) ; (2) un `auth` resté sans `auth_success` sur une connexion qui reste ouverte, puis un `auth_refresh` : la file sert d'abord l'`auth`, donc la réponse au refresh est rendue (D4, liaison établie) là où elle était muette. Les deux supposent un hub qui ne répond pas à l'`auth` ou en retard, non conforme (US-009 CA-6) ; non atteignables avec le hub actuel.
- **Tests** : les quatre tests d'ordre du gestionnaire (rafale, réponse jamais venue, après une ouverture) passent au suivi (`AcceptedTokenTrackerTest`, six tests) et de bout en bout à `AcceptedTokenFlowTest` (quatre tests avec le vrai suivi) ; le gestionnaire garde ses tests de « vrai : silence, faux : rendu » avec le port doublé. `ConnectionEventHandlerRenewalSessionTest` prend le vrai suivi.

**Preuves** — tests natifs hors PlatformIO (googletest 1.14.0, ArduinoJson, g++ 13, `-Wall -Wextra -Werror -Werror=switch`) : 64 suites, 2 285 tests verts (+7). Mutations tuées : suivi qui répond toujours faux, toujours vrai, file non vidée à l'ouverture, file vide qui répond vrai ; gestionnaire qui ignore la réponse du suivi ou n'en tient pas compte pour remettre le compteur d'élimination à 0. Build `esp32` : la CI seule (pio inaccessible depuis la session) ; `src/` inchangé.

**Conséquences** — `DEBTS.md` : dette de l'ordre soldée (supprimée), la mention du compteur dans « `auth_refresh` sur `token_expiring_soon` : chemin mort » lit la file du suivi, nouvelle dette `PollLogin` : son booléen n'a plus de lecteur. US-FW-007 CA-6 et US-FW-021 CA-12 : preuves recitées.

**Fichiers** : `lib/session/{TokenSentListener,AcceptedTokenListener,AcceptedTokenTracker,TokenSessionMessageSender}.h`, `lib/connection/ConnectionEventHandler.h`, `test/mocks/SessionMocks.h`, tests `test_session`, `test_connection`, `test_jingle_download`.

## #237 — chore(build): write the C++ standard flag once

**Contexte** — `-std=gnu++17` était écrit trois fois dans `platformio.ini` (`[env:native]`, `[env:esp32]`, `[env:screen-render]` ; `esp32-advance` et les deux envs de contrôle en héritent). Le troisième exemplaire rouvre la dette « Standard C++ de `native` » dans l'esprit de sa condition de réouverture (un oubli de plus ; décision #98 : « fusionner le drapeau dans `[env]` » si `esp32` change de standard), sans en remplir la lettre.

**Décision** (périmètre validé par Olivier, 2026-12-18) —
- `-std=gnu++17` passe dans `build_flags` de `[env]` ; il est retiré des trois envs. Le commentaire de #98 suit le drapeau.
- **Garde-fou non ajouté** (choix d'Olivier : « drapeau dans [env] seul ») : pas de `static_assert(__cplusplus >= 201703L)`. La dette reste, resserrée.
- `build_unflags = -std=gnu++11` de `esp32` reste : il retire le standard du framework, le drapeau de `[env]` le remplace.

**Preuves** — `pio project config` (PlatformIO installé hors dépôt) : les 7 envs résolvent `-std=gnu++17` une seule fois, dans le même ordre relatif des autres drapeaux ; `esp32` et `esp32-advance` gardent `-DBOARD_HAS_PSRAM` (et `-DBOARD_CROWPANEL_ADVANCE`). **Non exécuté** : `pio run -e esp32` et `pio test -e native` (toolchains inaccessibles) : la CI de la PR fait foi (jobs `native-tests`, `esp32-build`, `screen-render`).

**À challenger** — #98 écartait `[env]` pour ne pas toucher la ligne de build `esp32` sans pouvoir la constater ; ici la ligne résolue est identique (même drapeau, ordre différent), constatée par `pio project config`, et le build `esp32` de la CI la prouve.

## #238 — docs(design): write the visual charter of the buzzer screens

**Contexte** — étude d'ergonomie du 2026-12-18 : l'or voulait dire six choses (« mon choix », juste, vainqueur…), le rouge trois, les moments forts étaient écrits à la taille du reste, le bandeau affichait « Buzz’O’Live » en partie au lieu de l'avancement, et les maquettes étaient en Barlow Semi Condensed alors que le firmware est en Oswald.

**Choix d'Olivier** (2026-12-18) —
- **« Mon choix »** : cadre et étiquette « Ton choix » dans la couleur du buzzer (`--buzzer-N` d'Angular, déduite de `quiz_buzzer_NN`) ; **l'or est réservé au juste**.
- **Centre du bandeau en partie** : « Question 3/12 » ; « Buzz’O’Live » seulement au démarrage et en attente.
- **Oswald partout à l'écran** : les maquettes passent de Barlow à Oswald ; le logo du boîtier reste en Barlow (`.brand.box`).

**Décision** — la charte est écrite dans `docs/design/CHARTE-GRAPHIQUE.md` ; `docs/mockups/mockup.css` et les maquettes sont alignées sur les trois choix ci-dessus (Oswald 400/600 ; Barlow 800 gardé pour le logo du boîtier seul ; fichiers Barlow 600 et 700 retirés).

**Choix de Claude, à relire en PR** — graisse : Oswald Regular partout (comme le firmware), SemiBold seulement pour la taille événement (« À toi ! », « Trop tard ») ; « Buzz » du logo de démarrage recalculé à × 1,448 pour Oswald (mesuré dans Chrome) ; classe `chosen` (et non `mine`, déjà prise par la ligne du joueur du classement) ; couleur du joueur de toutes les maquettes = `--buzzer-2` ; numéro de la question des maquettes hors QCM : repris du titre sinon 3, et 12 pour le classement final.

**Conséquences** — aucune ligne de production changée. Les écrans du firmware s'alignent dans des sessions suivantes (couleur du joueur, choix en couleur du joueur, verdict du QCM) ; les références de `tools/screen-render/references` ne changent pas ici. Dette ajoutée dans `DEBTS.md`.

## #239 — docs(specs): configure the buzzers from Angular over Bluetooth

**Contexte** — le 2026-12-18, Olivier a essayé la configuration par point d'accès (US-FW-022, décision #235) sur Android : le portail captif ne s'ouvre pas toujours seul, et la saisie de six champs (Wi-Fi, adresse et port du hub, compte et mot de passe de 12 caractères ou plus) est trop fastidieuse, « même pour un développeur aguerri », et serait à refaire pour chacun des dix buzzers sur chaque nouveau Wi-Fi.

**Choix d'Olivier** (2026-12-18 et 2026-12-19, cartes du thread) —
- **Cible** : quelqu'un qui **emprunte les buzzers** doit les mettre en route sans aide ; le hub tourne sur **son PC**, dont l'adresse n'est connue de personne.
- **Découverte du hub par annonce UDP** (le buzzer demande, le hub répond) : US-FW-023. Écartés : mDNS (bibliothèque, flash du Basic à 75 %), adresse saisie. Rouvre « mDNS écarté, adresse saisie » de #231 pour une raison nouvelle : personne ne connaît l'adresse du PC de l'emprunteur.
- Un **routeur de voyage** apporté avec les buzzers a d'abord été retenu (18/12), puis **écarté** (19/12) : le PC du hub et d'Angular doit **rester sur le Wi-Fi de la maison**. La PR #303 qui l'écrivait est fermée sans fusion.
- **Bluetooth depuis Angular** (Web Bluetooth) pour apprendre le Wi-Fi de la box aux buzzers : US-FW-024. Écartés : appli EspTouch d'Espressif, WPS de la box avec partage entre buzzers, page au téléphone avec partage. Rouvre le « ni BLE » de #231 pour une raison nouvelle : Angular, déjà utilisé par l'emprunteur, devient le seul outil, et le Wi-Fi s'y tape une fois pour dix buzzers.
- Angular transmet le **Wi-Fi seul** ; un volet **« Compte » facultatif** sert au propriétaire pour un buzzer neuf (raison : la page disparaît).
- Buzzer **visible en Bluetooth tant qu'il n'a pas de hub**, éteint au premier `auth_success`.
- **Aucun code d'appairage**.
- **Page au téléphone supprimée** (point d'accès, portail, QR, bouton tenu) **si la pile Bluetooth tient** dans la flash : essai d'abord.
- **Wi-Fi absent** : réessai **sans fin**, plus de mode configuration après 30 s ; annule cette entrée de #231.
- Proposition d'Olivier examinée et écartée : qu'Angular trouve les buzzers par leurs adresses MAC (un navigateur ne voit ni MAC ni UDP).

**Décision** — US-FW-023 (découverte du hub, CA-1 à CA-7, contrat UDP attendu du hub) et US-FW-024 (appairage Bluetooth, CA-1 à CA-10, contrat Bluetooth) rédigées ; US-FW-022 en partie remplacée (section « Recadrage du 2026-12-19 » : sort de chaque CA ; CA-7, CA-8, CA-9, CA-11 réécrits ; éléments caducs annotés sur place ; constats 22 et 23 ajoutés) ; US-FW-005 CA-2, CA-3, US-FW-010 CA-2 et périmètres annotés ; revue indépendante, une itération (13 défauts : écran d'appairage face à US-FW-010, traitement des écritures pendant `setup()` (CA-11 de US-FW-024), annonce de 31 octets, glyphe « › », restes de l'ancien texte) ; index `docs/specs/README.md` mis à jour.

**Choix de Claude, à relire en PR** (démarrage, hors partie jouée : constats reportés d'office) — UDP : port **47 000**, demande `BUZZOLIVE?HUB` en diffusion, réponse `{"service":"buzzolive-hub","port":N}` de 128 octets au plus, adresse = source, une demande par seconde, première réponse retenue, adresse gardée jusqu'au redémarrage. Bluetooth : nom `BuzzOLive-XXXX` (MAC Bluetooth), un service, trois caractéristiques (`identity`, `configuration` en JSON de 512 octets au plus, `result` notifié), ordre des champs fautifs, 2 s avant le redémarrage repris de #234, **écran d'appairage** (titre, nom, consigne « Buzzers › Ajouter ») sans configuration valide ou après 30 s sans Wi-Fi ; bouton tenu à l'allumage retiré ; bloc `nvs` à six clés lu en ignorant `hubHost` et `hubPort`.

**Conséquences** — aucune ligne de production changée. Le code de `main` diverge des CA « à reprendre » et « à retirer » jusqu'au lot de US-FW-024 : essai de flash NimBLE, réponse UDP du hub, logique dormante, écran Angular, câblage (corps de la PR, « Lot » et « À reporter »). Dettes ajoutées dans `DEBTS.md`.

## #240 — feat(rendering): show the colour of the player

**Date** : 2026-12-18. **Contexte** — la charte (`docs/design/CHARTE-GRAPHIQUE.md` § 3, décision #238) donne à chaque buzzer la couleur de son compte, en pastille devant le prénom du bandeau du haut ; première des trois sessions d'alignement du firmware (§ 9). Nouveau CA-9 de US-FW-009.

**Périmètre accordé par Olivier** (2026-12-18) —
- Les dix couleurs du joueur dans `Palette.h`, valeurs exactes de la charte § 3 (1 `#4dd4e8` … 10 `#7c5cf5`).
- Le buzzer déduit **seul** sa couleur de son compte, à l'`auth_success` (`username`) : `quiz_buzzer_NN`, NN de 01 à 10 → couleur N ; aucun message du hub ajouté. La couleur vient du compte, pas du nom affiché (un futur nom de participant, US-FW-009 CA-2, ne la changera pas).
- Pastille pleine de Ø 18 px (2,2 u), 12 px (1,5 u) avant le nom, centrée en hauteur comme le nom, sur chaque écran qui porte le bandeau avec ce nom ; la colonne du nom (CA-5) perd la pastille et l'écart.
- **Constat reporté d'office** : compte hors `quiz_buzzer_01..10` (autre format, 00, 11+, username absent ou vide, bandeau de l'init et du refus) → pas de pastille, nom à sa place habituelle. Raison : le hub ne crée que ces dix comptes (quiz-live-server src/users/seed-users.ts, aucune route de création), un autre compte n'arrive jamais en partie.
- Écran de coupure : la pastille suit le même traitement que le nom (atténuée si le nom l'est). Le nom n'y est pas atténué (`GfxScreen::DrawTopBar`, blanc ; la maquette `qcm-02d` n'atténue pas non plus le bandeau) : la pastille garde sa couleur pleine. Choix d'implémentation dérivé du comportement existant, à challenger en PR.

**Choix d'Olivier** —
- **La couleur du compte fait foi.** Angular, qui colore aujourd'hui le participant d'ordre N en `--buzzer-N` (US-ANG-008 CA-70, ordre de connexion du hub US-010 CA-65), devra s'aligner : colorer chaque participant par le compte de son buzzer (`buzzer_username`), pour que l'appli et l'écran du buzzer montrent la même couleur. Rien n'est touché dans `quiz-live-angular` ici (report dans le corps de la PR).
- **Pour la session suivante** (`fix(rendering)` choix en couleur du joueur), sans code ici : l'encre de l'étiquette « Ton choix » est la plus contrastée des deux (encre `#1b1058` ou blanc) pour chaque couleur, soit **blanc sur la couleur 10** (4,5 contre 3,7).

**Choix de Claude, à relire en PR** —
- **`PlayerColor::ForAccount`** (`lib/rendering/PlayerColor.h`) lit une `std::string_view` et rend un `std::optional<uint32_t>` : préfixe `quiz_buzzer_`, exactement deux caractères ensuite, unités chiffres, nombre de 1 à 10. La dizaine n'est pas testée comme chiffre : un caractère non chiffre y donne un nombre négatif ou d'au moins 100, que la borne écarte (commenté ; mutants listés dans la PR).
- **`TopBar::playerColor`** (`std::optional<uint32_t>`, aucune par défaut), posé par `WithPlayerColor` ; `WithLinkCut` copie le bandeau au lieu de le reconstruire (la coupure et « Hors jeu » gardent la pastille) ; `operator==` compare la couleur.
- **`TopBar::ForAccount(account)`** écrit une seule fois le bandeau d'un compte (nom = le compte, liaison « liée », couleur du compte) ; `ScreenPresenter::TopBarFor` le crée à l'`auth_success`, tout autre message garde le bandeau visible tel quel.
- **`TopBarName`** porte la géométrie : `DotDiameter` (18), `DotGap` (12), `NameLeft(topBar)` (40 avec pastille, 10 sans), `ColumnWidth` et `Fit` prennent le bandeau (les versions par nom seul, sans lecteur, sont retirées). Colonne : 300 px avec pastille.
- **Dessin** : `fillSmoothRoundRect` carré de 18 px aux coins de 9 px (comme le cercle de rang du classement : un `fillSmoothCircle` de rayon r couvre 2r + 1 px), x 10 à 27, y 20 à 37 ; nom dessiné à `NameLeft`.
- **Tests de bout en bout** : ceux de `test_connection` et `test_lcd_renderer` qui attendaient `TopBar::ForPlayer("quiz_buzzer_NN")` attendent `TopBar::ForAccount("quiz_buzzer_NN")`, comme `tools/screen-render/main.cpp` ; les couleurs restent écrites en dur dans `test_player_color`.
- **Références** : trois nouvelles (`mcq-choices-player-colour` : compte 2 ; `waiting-game-master-player-colour-10` : compte 10 ; `connection-lost-choices-player-colour` : compte 2 sous la coupure) ; les 47 existantes sont inchangées (« Léa » n'est pas un compte du hub, donc sans pastille par le constat). `screen-overflow-check` juge aussi le nom extrême avec pastille (entre la pastille et le titre).

**Preuves** — tests natifs hors PlatformIO (registre bloqué : googletest 1.17.0, ArduinoJson 7.4.3, g++ 13.3, `-Wall -Wextra -Werror -Werror=switch`) : 65 suites, 2 318 tests verts. `screen-render`, `screen-overflow-check` (374 vérifications) et `screen-redraw-check` (49) compilés hors PlatformIO contre LovyanGFX 1.3.0 (`LGFX_LINUX_FB`) : 50 rendus identiques aux références, 0 échec. Build `esp32`, occupation de la flash et couverture : la CI seule.

**Conséquences** — US-FW-009 : CA-9 ajouté, statut et constat reporté. Charte § 3 et § 9 : le compte hors des dix est tranché, la pastille est implémentée. `DEBTS.md` : « Écrans du firmware non alignés sur la charte » perd la pastille ; nouvelle dette « Pastille de la couleur du joueur : jamais vue sur la dalle ».

**Fichiers** : `lib/rendering/{Palette,PlayerColor,TopBar,TopBarName,ScreenPresenter}.h`, `src/GfxScreen.h`, `tools/screen-render/{main,overflow-check}.cpp`, `tools/screen-render/references/*-player-colour*.png`, tests `test_palette`, `test_player_color` (nouvelle suite), `test_screen_presenter`, `test_text_layout`, `test_lcd_renderer`, `test_connection`.

## #241 — fix(rendering): show the choice of the player in its colour

**Date** : 2026-12-19. **Contexte** — deuxième des trois sessions d'alignement du firmware sur la charte (§ 3 et § 9, décisions #238 et #240) : le choix du joueur n'est plus en or mais en sa couleur. Réécrit US-FW-011 CA-10 à CA-12, US-FW-013 CA-3, CA-4 et CA-13, US-FW-016 CA-5, CA-8 et CA-9 ; US-FW-009 CA-9 (marque blanche hors des dix comptes).

**Périmètre accordé par Olivier** (2026-12-19) —
- **Vote** (appui local, puis « Réponse enregistrée ») : la zone touchée reste une carte **blanche**, avec un cadre épais de 6 px à l'intérieur de la carte et l'étiquette « Ton choix » en pilule, dans la couleur du joueur ; les trois autres cartes ne sont plus estompées.
- **Résultat** : la bonne réponse reste en or plein ; la zone du joueur, quand il a répondu, porte le même cadre et la même étiquette, à la place du cadre rouge (supprimé), sur la carte or s'il a juste ; sans réponse : rien.
- **Clignotement** : phase allumée = cadre et étiquette ; phase éteinte = carte blanche sans cadre ni étiquette, comme si rien n'était choisi (aucun code de clignotement nouveau, la règle « éteinte = comme si aucune zone ne l'était » existe).
- **Encre de l'étiquette** : celle des deux, `#1b1058` ou blanc, qui contraste le plus avec la couleur du joueur (blanc sur la couleur 10).
- **Compte hors `quiz_buzzer_01..10`** : cadre et étiquette blancs, constat reporté d'office (à challenger).

**Choix d'Olivier** (2026-12-19) —
- Les écrans qui reçoivent la marque sont le **vote et le résultat**.
- L'étiquette est **dans le coin haut droit**, puis, après la mesure d'un premier agent (dans le coin elle recouvre le texte des propositions de 24 à 28 caractères en 48 px), **à cheval sur le bord haut de la carte**, côté droit, comme la maquette (`mockup.css` `.card .tag`, `.card.chosen`) : elle déborde sur l'en-tête (cartes du haut) ou sur le bas de la carte du dessus (cartes du bas). Les cartes et leur mise en page de texte ne changent pas ; même géométrie de pilule pour les quatre cartes.

**Choix de Claude, à relire en PR** —
- **Géométrie de la pilule** (`ZoneGrid::ChoiceTagAt`) : 36 px de haut, centrée sur le bord haut de la carte (18 px au-dessus), à 16 px du bord droit de la carte (2 u), 11 px de marge de chaque côté du libellé, libellé en Oswald 30 px (la plus petite police embarquée ; la maquette est à 26 px). Une pilule de 40 px (« environ 20 px ») recouvrait 80 px d'encre de l'en-tête « Bonne réponse : A · Votre réponse : A » ; à 36 px, 82 px comptés en anti-crénelage sur la carte A, le pied de « Votre ». Mesuré par `screen-overflow-check`.
- **`Contrast`** (`lib/rendering/Contrast.h`) : rapport de contraste WCAG 2, testé sur les dix couleurs ; **`ChoiceMark`** : couleur du cadre et de l'étiquette (blanc si pas de couleur de joueur), encre choisie par le meilleur contraste. Encre sur la couleur 3 : 4,74 ; sur la 10, le blanc : 4,46 contre 3,73 pour l'encre (la décision #240 écrivait 4,5 ; le texte de l'étiquette est assez grand pour le seuil de 3 de WCAG).
- **`ZoneStyle::For(zone, ZoneMarks, dimmedScreen, phase)`** remplace `wrongFrame` : `ZoneMarks` dit la zone en évidence, si c'est le choix d'un vote (`highlightedIsChoice`) ou la bonne réponse, la zone du joueur et sa marque. `ZoneStyle::choiceMark` (optionnel) porte le cadre et l'étiquette de la carte. `ZoneGrid::WrongFrameAt` et `WrongFrameStroke` deviennent `ChoiceFrameAt` et `ChoiceFrameStroke`, `GfxScreen::DrawWrongFrame` devient `DrawChoiceFrame`.
- **La couleur du joueur voyage dans le modèle** : `MarkedZonesScreen::playerColor`, remplie une fois par `RetainingScreen::Display` depuis `topBar.playerColor` (`TopBar::ForAccount` reste la fabrique unique), parce que `RegionRedrawer::RedrawHighlightedZone(model, phase)` ne reçoit pas le bandeau du haut. `MarkedZonesScreen::highlightedIsChoice` est posé par l'appui local (`ScreenPresenter::ScreenForTappedAnswer`) et retenu avec la zone par `RetainingScreen` (l'accusé le garde) ; un résultat le remet à faux.
- **`DisplayState::PlayerZoneFor`** rend la zone du joueur même s'il a juste (avant : aucune si `player_answer` égal à `correct_answer`).
- **Dessin** : les étiquettes sont dessinées **après les quatre cartes** (celle d'une carte du bas passe devant la carte du dessus). Le redessin d'une cellule au clignotement (`GfxScreen::RedrawHighlightedZone`) couvre la cellule et la bande de 18 px au-dessus ; la région est repeinte du fond puis de son contenu dans l'ordre de l'écran complet (en-tête, cartes qui la touchent, étiquettes, dont celle d'une voisine qui déborde dans la cellule), sous `setClipRect` : rien n'est dessiné hors d'elle, la phase allumée redonne l'écran exact.
- **Écran de coupure** : `DimmedScreen` ne retient qu'une zone, peinte en **or estompé**, y compris pour un vote : comportement gardé tel quel (le périmètre n'en dit rien, US-FW-015 CA-2 non plus) ; la marque n'est pas redessinée sous la coupure. Dette « Écran de coupure : le choix du vote en or estompé ».
- **`ChoiceMark::TagLabel`** : « Ton choix ».
- **À soumettre à Olivier : phase éteinte de la bonne réponse du joueur** (résultat où il a juste) : la carte devient blanche mais **garde cadre et étiquette** (la marque du joueur est fixe, seule la bonne réponse clignote, US-FW-013 CA-4, US-FW-016 CA-9). Le périmètre dit « éteinte = comme si rien n'était choisi » pour le vote seulement ; ici, le choix reste visible à la phase éteinte. À trancher en revue : garder la marque, ou la retirer à la phase éteinte comme au vote.
- **Écart à la maquette écarté** : la maquette décale l'étiquette de la carte or à droite de 9 u (`.card.hit.chosen .tag { right: 9u }`, `docs/mockups/mockup.css:207`) pour laisser la place au ✓. Le ✓ n'est pas dans le périmètre : le firmware garde 16 px (2 u) pour toutes les cartes. Repris avec la session du ✓ ; dette « Étiquette « Ton choix » : non décalée sur la carte or du joueur ».

**Collision constatée, non bloquante** — l'étiquette de la carte A recouvre le pied (1 à 2 px de la ligne de base et des jambages) de l'en-tête des résultats « Bonne réponse : X · Votre réponse : Y » (82 px d'encre comptés) et de « Réponse enregistrée » (36 px), jamais une proposition vraisemblable (`screen-overflow-check`). Un mot de 40 « W » qui remplit la carte est recouvert à son bord haut. À challenger en revue ; dette « Étiquette « Ton choix » : recouvre le pied de l'en-tête ».

**Preuves** — tests natifs hors PlatformIO (googletest 1.17.0, ArduinoJson 7.4.3, g++ 13.3, `-Wall -Wextra -Werror -Werror=switch`) : 66 suites, 2 338 tests verts. `screen-render` (54 rendus identiques aux références, dont 9 changés et 4 nouveaux), `screen-redraw-check` (133 vérifications) et `screen-overflow-check` (474) compilés hors PlatformIO contre LovyanGFX 1.3.0. Mutants tués (liste dans la PR). Build `esp32`, occupation de la flash et couverture : la CI seule.

**Conséquences** — specs : US-FW-011 CA-10 à CA-12, US-FW-013 CA-3, CA-4, CA-13, US-FW-016 CA-5, CA-8, CA-9, US-FW-009 CA-9. Charte § 3 (contraste de la couleur 10 traité) et § 9. `DEBTS.md` : « Écrans du firmware non alignés sur la charte » perd « Ton choix » ; nouvelles dettes : contraste et voisinage à constater sur la dalle, écran de coupure du vote en or estompé, étiquette qui recouvre le pied de l'en-tête, marque blanche invisible sur carte blanche, étiquette non décalée sur la carte or.

**Fichiers** : `lib/rendering/{ChoiceMark,Contrast,ZoneStyle,ZoneGrid,ScreenModel,RetainingScreen,DisplayState,ScreenPresenter}.h`, `src/GfxScreen.h`, `tools/screen-render/{main,redraw-check,overflow-check}.cpp`, `tools/screen-render/references/mcq-*.png`, tests `test_choice_mark` (nouvelle suite), `test_zone_style`, `test_zone_grid`, `test_screen_model`, `test_screen_presenter`, `test_rendering`, `test_retaining_screen`, `test_local_feedback`, `test_lcd_renderer`, `test_connection`.

## #242 — chore(build): try NimBLE 1.4.x in the flash budget

**Date** : 2026-12-20. **Contexte** — tranche 1 de US-FW-024 (décision #239) : la page au téléphone n'est supprimée que si la pile Bluetooth tient dans l'application de 2 Mo du Basic, déjà à 75,2 %.

**Choix d'Olivier** (2026-12-20, cartes du thread) —
- **Env d'essai séparé, gardé** : `[env:esp32-nimble-trial]` (`extends = env:esp32`, NimBLE-Arduino **1.4.3** épinglé), construit par le job CI `esp32-build` jusqu'à la tranche 5 ; l'env `esp32` ne change pas (1 528 785 octets, comme `main`).
- **Flash sans `WebServer` ni `DNSServer` lue par les symboles de l'ELF** (`xtensa-esp32s3-elf-nm --size-sort -S -C`, étape CI « Measure the symbols of the configuration page ») : **aucun drapeau** dans le code de production.
- **Contrôle à la main** du firmware d'essai sur le Basic avec Chrome (script PowerShell 7 et page de test, hors dépôt).

**Contrat d'essai, provisoire** (fixé pour le contrôle à la main, `tools/nimble-trial/README.md`) — au démarrage, sur le port série à 115 200 bauds : `NIMBLE-TRIAL BT-MAC AA:BB:CC:DD:EE:FF` (`esp_read_mac(…, ESP_MAC_BT)`) puis `NIMBLE-TRIAL ADVERTISING BuzzOLive-XXXX` ; annonce permanente, drapeaux et UUID 128 bits du service dans l'annonce, nom dans la réponse au scan ; service `17ace2bd-4c65-40e8-a56d-1dd6de2d238e` ; `configuration` `7417d50b-571b-4fe2-bf14-79ebb731c87c` (écriture avec réponse, 512 octets, écriture longue acceptée) ; `result` `197ff8e6-fb4e-408b-b87c-1b15e1fa4266` (lecture, notification) qui vaut `{"received":N}` après chaque écriture, notifié, avec la ligne `NIMBLE-TRIAL RECEIVED N`. Le reste du firmware tourne normalement.

**Choix de Claude, à relire en PR** —
- Démarrage par le **crochet faible `initVariant()`** du framework 2.0.17 (`cores/esp32/esp32-hal-misc.c` : déclaré faible et vide, appelé par `initArduino()` après `nvs_flash_init`, avant `setup()` ; la variante `esp32s3` n'a pas de `variant.cpp`) : aucune ligne de `src/main.cpp`. Sur l'ESP32-S3, `btInUse()` vient de `esp32-hal-bt.c` (vrai) : la mémoire du contrôleur n'est pas libérée avant le crochet.
- Les deux lignes de démarrage sont écrites par une tâche qui attend `Serial.availableForWrite() > 0` (l'UART n'existe qu'après le `Serial.begin` de `setup()`) ; `NIMBLE-TRIAL ADVERTISING FAILED` si l'annonce n'a pas démarré (ligne de diagnostic hors contrat).
- **Rôles central et observateur retirés** (`-DCONFIG_BT_NIMBLE_ROLE_CENTRAL_DISABLED`, `-DCONFIG_BT_NIMBLE_ROLE_OBSERVER_DISABLED`) : le buzzer n'est que périphérique ; mesure faite dans la configuration que la tranche 5 prendrait. Le reste de `nimconfig.h` par défaut (MTU préféré 255, 12 tampons `msys_1`).
- Filtre des symboles : groupe « bibliothèques » (`WebServer`, `RequestHandler`, `mime::`, `HTTPUpload`, `HTTPRaw`, `DNSServer`) et groupe « page » (`ConfigurationPortal`, `ConfigurationRequests`, `ConfigurationPage`, `FormBodyBuffer`, `ConfigurationForm`, `FormField`, `WiFiAccessPoint`, `WiFiAPClass`), sur le nom qualifié sans paramètres, chaque adresse comptée une fois, RAM non initialisée exclue ; `ConfigurationValidation` et `ConfigurationStore` exclus (repris par le Bluetooth).

**Mesures** (PR #306, job `esp32-build` 156229619006) — `esp32` : flash 1 528 785 / 2 031 616 (75,2 %), RAM 50 944 ; `esp32-nimble-trial` : flash 1 690 137 (83,2 %), RAM 57 164 ; différence +161 352 octets de flash (+7,9 points), +6 220 de RAM statique ; symboles `WebServer` et `DNSServer` 15 038 octets, code de la page 5 389, soit 20 427 ; NimBLE sans la page ≈ 1 669 710 octets (82,2 %), estimation par défaut (chaînes, tables anonymes et code partagé non comptés).

**Décision** — **la pile tient**, pour la pile seule : l'économie de CA-10 (≈ 20 427 octets) est une borne basse (D6, la bibliothèque du QR et les chaînes HTML ne sont pas comptés), et la tranche 5 ajoutera l'écran d'appairage et la logique de configuration, non mesurés ici. La suite du lot de US-FW-024 continue (tranches 2 à 5), la page au téléphone sera supprimée à la tranche 5 (CA-10). Les UUID de l'essai sont provisoires.

**Conséquences** — aucune ligne de production changée (`src/`, `lib/` intacts ; `esp32` identique au binaire de `main`). Reste à constater à la main : annonce, MAC Bluetooth, écriture longue depuis Chrome (dette « Appairage Bluetooth et découverte du hub : rien de constaté sur la carte ») ; nouvelle dette « NimBLE : tampons `msys_1` par défaut et tas non mesuré ». L'env d'essai et l'étape de mesure sont retirés à la tranche 5.

**Résultat du contrôle à la main** (Olivier, 2026-12-20, 15 h 17 à 15 h 31, CrowPanel Basic, Chrome 158 sous Windows, branche à `765e465`, firmware normal de `main` `8bde0eb` remis ensuite) — **11 PASS, 1 FAIL, 0 SKIP sur 12 assertions** ; tableau dans la section « Tranche 1 » de US-FW-024.
- **Constatés** : lignes série `BT-MAC 3C:DC:75:60:6A:C1` et `ADVERTISING BuzzOLive-6AC1`, nom = 4 derniers chiffres hexadécimaux de la MAC Bluetooth ; liste de Chrome filtrée sur l'UUID du service (annonce) ; nom `BuzzOLive-6AC1` dans la liste (réponse au scan, O2 = oui) ; écriture de 512 octets avec réponse sans erreur, notification `{"received":512}`, ligne `RECEIVED 512`. L'écriture de 512 octets passe donc avec les 12 blocs `msys_1` par défaut (MTU négocié par Chrome) : la dette `msys_1` est réduite à ce qui reste.
- **A06 en échec, erreur de la spec** : MAC de base (esptool) `3C:DC:75:60:6A:C0`, Bluetooth `…:C1` = base + 1, pas + 2. ESP-IDF v4.4.7, `components/esp_hw_support/port/esp32s3/Kconfig.mac` : à deux adresses universelles (`ESP32S3_UNIVERSAL_MAC_ADDRESSES_TWO`), station = base + 0, Bluetooth = base + 1 ; « + 2 » est la règle à quatre adresses (défaut de l'ESP32 classique). Le framework Arduino 2.0.17 du buzzer est donc à deux adresses. Le code (`esp_read_mac(…, ESP_MAC_BT)`) est juste ; le contrat Bluetooth de US-FW-024 est corrigé (« base + 1 sur ce buzzer »). Constat reporté d'office (démarrage, hors partie jouée). Le commentaire « base + 2 » de `tools/nimble-trial/NimbleTrial.cpp` n'est pas touché (session docs seulement) ; l'essai est retiré à la tranche 5.
- **O1 = non** : artefacts sur la dalle avant l'écran habituel au démarrage, avec l'essai seulement (absents avec le firmware normal, confirmé par Olivier) ; cause non cherchée, nouvelle dette.
- **Non vérifié** : taille de l'annonce et de la réponse au scan, partie jouée (coexistence Wi-Fi et Bluetooth), écriture au-delà de 512 octets et JSON réels, autres navigateurs que Chrome.

**Fichiers** : `platformio.ini`, `tools/nimble-trial/{NimbleTrial.cpp,README.md}`, `.github/workflows/ci.yml`, `docs/specs/US-FW-024-appairage-bluetooth-depuis-angular.md`, `docs/specs/README.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

## #243 — chore(config): configure the buzzer over Bluetooth

**Date** : 2026-12-20. **Contexte** — tranche 3 de US-FW-024 (décision #239) : la tranche 1 a montré que la pile Bluetooth tient (décision #242) ; la logique de la fenêtre, de l'identité et de l'écriture (CA-2 à CA-7) s'écrit en `lib/`, dormante, testée en natif, avant l'écran Angular (tranche 4) et le câblage (tranche 5).

**Choix d'Olivier** (2026-12-20, cartes du thread) —
- **UUID** : ceux de l'essai deviennent définitifs (service `17ace2bd-4c65-40e8-a56d-1dd6de2d238e`, `configuration` `7417d50b-571b-4fe2-bf14-79ebb731c87c`, `result` `197ff8e6-fb4e-408b-b87c-1b15e1fa4266`) ; `identity` = `32978cd4-0cb9-4943-a2ae-befb29ef4546` (nouveau). Écrits dans le contrat de US-FW-024 ; aucun dans le code (aucun test ni usage ne les lit avant l'adaptateur de la tranche 5).
- **La boîte aux lettres de CA-11 dans cette tranche**, sa logique seule en `lib/` : le rappel Bluetooth dépose, la tâche principale traite par un `Poll`. Les appels de `Poll` dans `setup()` et `loop()` restent pour la tranche 5.

**Décision** — code dormant en `lib/config/`, rien d'appelé depuis `src/` :
- `BluetoothWindow` + port `BluetoothRadio` (CA-2) : le premier `OnAuthSuccess` appelle `TurnOff()`, jamais plus ; aucune autre entrée.
- `BluetoothIdentity(saved)` (CA-3) : `{"account":"<nom>"}` ou `{"account":null}`, JSON écrit par ArduinoJson.
- `ConfigurationWrite::Read(written, saved)` (CA-4 à CA-6) : la configuration à enregistrer ou les champs fautifs (`std::variant`), partant de la configuration **telle qu'enregistrée** (`LoadAsSaved`) : Wi-Fi remplacé, compte remplacé s'il est écrit en entier, hôte et port du hub gardés (bloc à six clés, #239).
- `BluetoothConfiguration` + port `BluetoothResultNotifier` (CA-4 à CA-7, CA-11) : `Poll()` prend l'écriture déposée, enregistre en un bloc, notifie `result`, programme le redémarrage, puis redémarre quand le délai est écoulé.
- `ConfigurationMailbox` + port `TaskLock` (CA-11) : `Deposit` et `Take` sous le verrou, une écriture à la fois, la dernière gagne.
- `DelayedRestart` : le délai de 2 s écrit une fois, partagé avec `ConfigurationPage` (son constructeur ne change pas : `src/main.cpp` intact).
- `HasLengthWithin`, `HasValidAccount` et `FieldKey` (`ConfigurationValidation.h`) : la règle de longueur, le « compte valide enregistré » (identité et CA-5) et le nom JSON de chaque champ (bloc enregistré et contrat Bluetooth) écrits une fois ; `ConfigurationStore::Keys` disparaît.

**Choix de Claude, à relire en PR** (démarrage et configuration, hors partie jouée : constats reportés d'office, US-FW-024 constats 8 à 12) —
- `identity` vaut `null` quand le compte enregistré est **hors bornes** (pas seulement absent) : même règle que « aucun compte valide enregistré » de CA-5.
- Un JSON lisible qui **n'est pas un objet** est illisible (les quatre champs) ; un champ d'un **autre type** qu'un texte est lu vide, donc fautif ; un champ du compte à **`null`** n'est pas écrit.
- Une **écriture invalide pendant les 2 s** n'enregistre rien et laisse le redémarrage déjà prévu (CA-7 ne le dit que pour l'écriture valide) : il applique la dernière écriture valide.
- Hôte et port du hub **gardés** tant que la configuration a six champs ; US-FW-022 constat 23 (« réécrits sans eux ») attend la tranche 5. Conséquence (revue) : sur un buzzer neuf, sans bloc, l'écriture enregistre `hubHost` vide et `hubPort` `0`, bloc que `ConfigurationStore::Load()` (six champs validés) rejetterait : à traiter par la tranche 5 (configuration à quatre champs).
- Un **JSON suivi de déchets** (`{…}xyz`) est accepté : `deserializeJson` s'arrête au premier objet (constat 12 de US-FW-024, trouvé en revue) ; comportement gardé, non figé par test.
- `TaskLock::lock()`/`unlock()` en minuscules : l'exigence « BasicLockable » de la bibliothèque standard, pour `std::lock_guard`. Le verrou est un mutex FreeRTOS à la tranche 5 (pas une section critique : `std::string` alloue).
- Découpage : `ConfigurationWrite` (lire et valider) séparé de `BluetoothConfiguration` (orchestrer) ; une classe par port.

**Preuves** — tests natifs hors PlatformIO (googletest 1.17.0 et ArduinoJson 7.4.3 clonés de GitHub, g++ 13.3, `-std=gnu++17 -Wall -Wextra -Werror -Werror=switch`) : 70 suites, 2 417 tests verts (66 suites et 2 338 tests avant ; 4 suites nouvelles, 79 tests). Couverture hors CI (gcovr) des en-têtes touchés de `lib/config/` : 98 % des lignes. Mutants à la main listés dans la PR. Build `esp32`, couverture de la CI et Sonar : la CI seule.

**Itération de revue** — mutants survivants trouvés par une revue indépendante, tués par trois tests nés verts : compte valide enregistré jamais remplacé (`ConfigurationWrite::Read`, test `ReplacesAValidSavedAccountWithTheWrittenOne`) ; affectation de `Deposit` avant le verrou et prise de `Take` avant un verrou vide (`FakeTaskLock::beforeLock` simule l'autre tâche qui tenait le verrou ; tests `DepositsOnlyOnceTheLockIsHeld`, `TakesOnlyOnceTheLockIsHeld`). 70 suites, 2 420 tests verts. Écriture invalide pendant les 2 s (constat 10) : **confirmée par Olivier** le 2026-12-20 (carte du thread : le redémarrage reste prévu), comportement inchangé.

**Conséquences** — aucune ligne de `src/` changée. US-FW-024 : statut, contrat (UUID, `identity`, écriture), section « Tranche 3 », constats 8 à 12 ; US-FW-022 constat 4 (nom du délai) ; index des specs. `DEBTS.md` : « Configuration : code en retard sur le recadrage » mise à jour ; nouvelles dettes « Bluetooth : logique dormante, verrou joué dans une seule tâche », « Bluetooth : `identity` non relue après un enregistrement » et « Configuration : `FieldKey` partagé par le bloc `nvs` et le contrat Bluetooth ».

**Fichiers** : `lib/config/{BluetoothConfiguration,BluetoothIdentity,BluetoothRadio,BluetoothResultNotifier,BluetoothWindow,ConfigurationMailbox,ConfigurationWrite,DelayedRestart,TaskLock}.h` (nouveaux), `lib/config/{ConfigurationPage,ConfigurationStore,ConfigurationValidation}.h`, `test/mocks/ConfigurationFakes.h`, suites `test_bluetooth_configuration`, `test_bluetooth_identity`, `test_bluetooth_window`, `test_configuration_mailbox` (nouvelles), `docs/specs/US-FW-024-appairage-bluetooth-depuis-angular.md`, `docs/specs/US-FW-022-parametrage-par-point-dacces.md`, `docs/specs/README.md`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

## #244 — chore(rendering): measure the tearing of the blink on the panel

**Date** : 2026-12-20. **Contexte** — la PR #308 (fermée sans fusion) préparait la région du clignotement dans un sprite de 800 × 480 en PSRAM puis l'envoyait à la dalle : sur le Basic, à chaque phase, tout l'écran, bandeau du haut compris, se décale ou se dédouble 1 à 3 images puis revient (vidéos d'Olivier au smoke de #308, 2026-12-20) ; l'envoi par bandes de 40 lignes avec 1 ms de pause n'y change rien. Lecture de LovyanGFX 1.3.0 (`dd228d1`, hors dépôt) : le tampon d'image de la dalle est alloué en PSRAM (`heap_alloc_psram(fb_len)`, `Bus_RGB.inl:232`) et le DMA le relit à 15 MHz, relancé à chaque fin de VSYNC (`Bus_RGB.inl:91-103`, d'où un défaut limité à quelques trames). L'hypothèse d'un débit de PSRAM insuffisant n'est pas prouvée : on mesure avant de corriger.

**Choix d'Olivier** (2026-12-20, cartes du thread) —
- **Une sonde firmware, dans le dépôt, env à part** : `[env:esp32-tearing-probe]` (`extends = env:esp32`), sources dans `tools/tearing-probe/`, `src/` intact, l'env `esp32` inchangé ; construite par le job CI `esp32-build` ; retirée avec le correctif du déchirement.
- **Scénarios et fréquence de pixel** : S1 vrai clignotement (`GfxScreen::RedrawHighlightedZone`, phases alternées), S2 écriture d'une image entière en PSRAM hors du tampon d'image, S3 envoi plein écran d'un sprite en PSRAM (comme #308) ; chacun 10 s, une action toutes les 500 ms ; à 15, 12 puis 10 MHz, la sonde redémarrant d'elle-même entre deux.
- **Constat au smoke** : vidéo et réponse O/N par scénario, au script qui lit le port série. Périmètre validé tel quel.
- **Dette du déchirement** écrite dans cette PR.

**Choix de Claude, à relire en PR** —
- `TearingProbe.cpp` **remplace** `src/main.cpp` (`build_src_filter = -<*> +<../tools/tearing-probe/TearingProbe.cpp>`, comme `screen-render`) et inclut `src/Lgfx.h` et `src/GfxScreen.h` tels quels. La fréquence est changée **sans copier `LGFX`** : `_bus_instance` est public, sa configuration est relue, `freq_write` changé, puis rendue avant `lcd.init()` (LovyanGFX 1.3.0, `Bus_RGB::config(const config_t&)` ne fait que copier ; la fréquence est lue par `init()`).
- **Indice de fréquence en mémoire RTC** (`RTC_NOINIT_ATTR`, avec une marque), repris seulement après un `esp_restart()` (`esp_reset_reason() == ESP_RST_SW`) : toute autre remise à zéro repart de 15 MHz. Écarté : NVS, qui survivrait à la mise sous tension et laisserait la sonde bloquée sur « Fin de la mesure ».
- **Pause par un octet sur le port série** (ligne `PROBE WAIT`, attente sans limite) plutôt qu'une attente fixe : Olivier répond à son rythme, le script n'a aucune course contre une minuterie.
- Lignes `PROBE START|WAIT|BEGIN|STEP|END|ERROR|DONE`, contrat dans `tools/tearing-probe/README.md` ; `ERROR … no-psram` si un tampon de S2 ou le sprite de S3 ne s'alloue pas.
- S1 met en évidence la zone D (en bas à droite) d'un vote : le bandeau du haut, l'en-tête et les cartes du haut restent hors de la région redessinée. S2 et S3 dessinent un écran de la sonde : bandeau or fixe, titre en Oswald 48, grille blanche en bas, pour voir un décalage.
- Logique pure (ordre, fréquences, reprise, lignes, résumé des durées, phase de S1) dans `tools/tearing-probe/ProbePlan.h`, testée en natif (`test/test_tearing_probe`, chemin relatif) : hors de `lib/`, pour que le code jetable ne compte ni dans la couverture ni dans Sonar.

**Conséquences** — aucune ligne de `src/` ni de `lib/` changée. Nouvelles dettes « Clignotement : l'écran entier se déchire à chaque phase » et « Sonde du déchirement : valeurs recopiées, code de la carte sans test ». Le build de la sonde n'a pas tourné dans la session (plateforme espressif32 inaccessible) : la CI de la PR fait foi.

**Fichiers** : `platformio.ini`, `.github/workflows/ci.yml`, `tools/tearing-probe/{TearingProbe.cpp,ProbePlan.h,README.md}`, `test/test_tearing_probe/test_tearing_probe.cpp`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

## #245 — chore(rendering): measure the tearing of the blink with the Wi-Fi on

**Date** : 2026-12-20. **Contexte** — la sonde `esp32-tearing-probe` (décision #244) a mesuré sans Wi-Fi ni hub (smoke de la PR #309) : déchirement seulement sur le vrai clignotement (S1) à 15 MHz, jamais sur l'envoi plein écran (S3), alors que le vrai firmware (PR #308, fermée) déchirait sur l'envoi plein écran. Premier suspect : le Wi-Fi. La sonde évolue pour mesurer avec le Wi-Fi.

**Choix d'Olivier** (2026-12-20, cartes du thread) —
- **Wi-Fi** : celui déjà enregistré dans le buzzer (configuration gardée par le firmware normal dans `nvs`), relu sans jamais l'écrire ; rien à saisir.
- **Trafic** : un flot continu de datagrammes UDP envoyé par le PC (script) vers le buzzer, ≈ 1 Mo/s (pire cas) ; le buzzer compte les octets reçus.
- **Passages** : 15 MHz seulement (celle du Basic), S1 et S3, trois paliers chacun (Wi-Fi coupé, connecté au repos, connecté sous le flot) : 6 passages.
- **La sonde existante évolue** : S2 et les fréquences de 12 et 10 MHz sont retirés, plus de redémarrage entre fréquences.

**Décision** — contrat dans `tools/tearing-probe/README.md` : `PROBE START`, palier `off` (S1, S3), connexion (`PROBE WIFI <ip> rssi=<dBm>` ou `PROBE ERROR WIFI no-config|no-connection` puis `PROBE DONE`), paliers `idle` et `traffic`, `PROBE DONE` ; les lignes d'un scénario portent le palier à la place de la fréquence, `PROBE END` ajoute `rx=<octets>` ; port UDP **47474**. Logique pure dans `ProbePlan.h` (paliers, ordre, libellés, lignes, `UsesWifi`, `JoinSavedWifi`, `UdpPort`), testée en natif ; mémoire RTC, `FrequencyIndexAtBoot` et `NextFrequencyIndex` retirés.

**Choix de Claude, à relire en PR** —
- **Réutilisation du firmware normal sans le recopier** : `JoinSavedWifi(ConfigurationStore&, StationConnection&)` lit par `ConfigurationStore::Load` (six champs validés, comme `StartupModeSelector`) et rejoint par `StationConnection` (30 s, état relu toutes les 100 ms) ; adaptateurs `PreferencesConfigurationStorage`, `ArduinoWifiStation`, `ArduinoClock` et `ArduinoSleeper` ajoutés au `build_src_filter` de l'env, sans changement. Une configuration enregistrée mais **invalide** donne `no-config` (le contrat dit « aucune ou illisible ») : le firmware normal ne la jouerait pas non plus.
- **Réglages Wi-Fi relevés dans `src/main.cpp` et `src/ArduinoWifiStation.cpp`**, reproduits : `WiFi.persistent(false)` avant tout (`WIFI_STORAGE_RAM`), puis `WiFi.begin(ssid, mot de passe)` seul (station par `begin`) ; aucun `WiFi.mode`, `setSleep`, `setTxPower` ni nom d'hôte, donc les défauts du framework 2.0.17 (sommeil du modem `WIFI_PS_MIN_MODEM`, `WiFiGeneric.cpp`).
- **Drainage UDP par une tâche FreeRTOS** (cœur 0, priorité 1, 4 096 octets de pile) plutôt qu'entre deux actions : elle draine pendant les pauses série et pendant les actions (36 à 48 ms), et `rx` (`std::atomic`, remis à 0 au `BEGIN`, lu au `END`) compte tout ce qui est lu pendant le scénario. Coût sur la mesure : du CPU sur le cœur 0, pas celui qui dessine ; `parsePacket` alloue 1 460 octets et un tampon par datagramme (petites allocations, a priori en RAM interne). Un datagramme est tronqué à 1 460 octets par `WiFiUDP` : le script envoie 1 400 octets au plus.
- **Écrans** : la pause s'écrit sur deux lignes, « Pause · Wi-Fi + trafic » / « Prochain : S1 · vrai clignotement » (le texte d'exemple sur une ligne mesure 814 à 1 002 px en Oswald 48, plus que les 800 px de la dalle) ; en-tête de S1 « S1 · <palier> », sous-titre de S3 le palier ; écran « Connexion au Wi-Fi » pendant la connexion, « Fin de la mesure · Wi-Fi non rejoint » après un échec.
- Fakes `FakeWifiStation` et `ClockAdvancingSleeper` déplacés tels quels de `test_configuration_entry` vers `test/mocks/StationFakes.h`, partagés avec `test_tearing_probe`.

**Preuves** — tests natifs hors PlatformIO (plateforme `native` inaccessible depuis la session : googletest 1.17.0 et ArduinoJson 7.4.3 clonés de GitHub, g++ 13.3, `-std=gnu++17 -Wall -Wextra -Werror -Werror=switch`) : 71 suites, 2 450 tests verts ; `test_tearing_probe` 30 tests. Mutants à la main listés dans la PR. Build de `esp32-tearing-probe` et Sonar : la CI seule.

**Conséquences** — aucune ligne de `src/` ni de `lib/` changée. `DEBTS.md` : « Sonde du déchirement : valeurs recopiées » (réglage Wi-Fi recopié, code de la carte) et « Clignotement : l'écran entier se déchire » (mesures avec Wi-Fi à venir par le smoke) mises à jour.

**Fichiers** : `platformio.ini`, `tools/tearing-probe/{TearingProbe.cpp,ProbePlan.h,README.md}`, `test/test_tearing_probe/test_tearing_probe.cpp`, `test/mocks/StationFakes.h` (nouveau), `test/test_configuration_entry/test_configuration_entry.cpp`, `docs/decisions/DECISIONS.md`, `DEBTS.md`.

## #246 — docs(specs): specify the countdown on the question screens

**Date** : 2026-12-21. **Contexte** — La décision #99 (2026-11-30) écartait le chrono du buzzer : « il vit sur l'écran Angular ». L'étude d'ergonomie du 2026-12-18 classe « aucun chrono à l'écran » en **friction haute F1** : le joueur regarde son buzzer, pas l'écran Angular. Depuis, le port `Clock` existe (`lib/startup/Clock.h`, lu une fois par tour par `BuzzerLoop`, `lib/startup/BuzzerLoop.h:37,43`, décision #207) ; `RetainingScreen` n'anime que les écrans qui clignotent (phase de 500 ms) et `RegionRedrawer` ne redessine qu'une zone ou un bandeau. `time_limit` et `started_at` ne sont lus nulle part ; `remaining_seconds` est lu (`MessageDeserializer.cpp:100-101`) mais inutilisé ; les écrans sont commentés « sans chrono : décision #99 » (`src/GfxScreen.h:683,715,840`, `lib/rendering/ScreenModel.h:67`). Le hub (relu à `8fddd80`) **n'émet pas** `timer_tick` ; `question_choices` et `question_open` portent `started_at` et `time_limit` (`src/games/default-game-pilot.ts:451-457`), le minuteur part à l'émission (`src/websocket/ws-route.ts:124,136`), `time_limit` est borné de 5 à 60 s (`src/questions/default-question-service.ts:298`) ; en SPEED il est suspendu au buzz (`ws-route.ts:236`, `src/games/speed-question.ts:39-46`) ; `buzz_unlocked` porte `remaining_seconds` arrondi au supérieur (`ws-route.ts:197`, `default-game-pilot.ts:436`) ; à la reconnexion, après `game_resumed`, il rejoue `question_title` puis `question_choices`, ou `question_open`, avec `remaining_seconds` (`default-game-pilot.ts:108-135`). Angular (relu à `b060b4f`) décompte depuis `time_limit` ou `remaining_seconds` (`play.ts:111`), arrondit au supérieur (`chrono.ts:48`), écrit « Ns » sans espace (`chrono.html:10`), gèle au buzz (« GELÉ AU BUZZ », `chrono.ts:54`) et n'a aucun seuil d'urgence. Mesures du déchirement (décisions #244 et #245) : redessin d'une carte (≈ 79 200 px) en 36,1 ms, 43,9 ms sous trafic Wi-Fi, pour une image de dalle de 28,7 ms.

**Choix d'Olivier** (2026-12-21, entre 14 h 31 et 14 h 32, heure de Paris, cartes du thread ; tous sur la recommandation de Claude) —
- **Q1 Écrans : le périmètre des CA actuels.** Le chrono est à droite de l'en-tête de l'écran des propositions, de l'appui local et de « Réponse enregistrée » (MCQ), de l'écran d'ouverture et de « Buzz envoyé » (SPEED). Rien sur « À toi ! », « X a buzzé », l'élimination, « Trop tard » ni le résultat. Les bandeaux « REPOUSSÉ (#99) » sont levés (US-FW-011 CA-3, CA-7, CA-8, CA-15 ; US-FW-012 CA-3, CA-4, CA-16) et les CA réécrits selon Q2 à Q7.
- **Q2 Source et recalage.** Départ **à la réception du message** : à `remaining_seconds` s'il est présent (rejeu à la reconnexion), sinon à `time_limit`. Recalage à `buzz_unlocked` (`remaining_seconds`). La règle de recalage par `timer_tick` est **gardée mais dormante** (le hub ne l'émet pas). `started_at` est ignoré ; la latence n'est pas compensée.
- **Q3 Forme et couleur.** Texte « N s » (avec espace) en Oswald 38 px (police déjà embarquée), à droite de l'en-tête de 60 px, avec l'anneau de 44 px des maquettes qui se vide ; le chrono passe en **rose `#ff8fa6`** à **5 s ou moins** (maquettes `qcm-02b` et `speed-01c`, `mockup.css` `--wrong-soft`, charte § 2 : rose = temps écoulé). Les CA et le CDC §8.2 qui disaient « rouge » sont corrigés.
- **Q4 SPEED après l'appui.** Le chrono est **figé** sur « Buzz envoyé » à la valeur affichée au moment de l'appui (comme la suspension du hub et le gel d'Angular). Absent de « À toi ! », « X a buzzé » et de l'élimination. Il repart de `remaining_seconds` à `buzz_unlocked`.
- **Q5 Arrondi et fin.** Arrondi **au supérieur** (comme le hub et Angular). Le décompte s'arrête à « 0 s » et y reste jusqu'au message suivant. En MCQ, il continue sur « Réponse enregistrée » (`qcm-04`) ; un buzzer qui a répondu reste donc sur « 0 s » jusqu'au résultat (`timer_end` le laisse inchangé). À `timer_end` sur un buzzer armé, « Trop tard » le remplace (anneau vide, inchangé).
- **Q6 Coupure et reprise.** Pendant la coupure, le chrono disparaît avec l'en-tête (le bandeau rouge prend sa place, US-FW-015 CA-1) et le décompte local s'arrête. À la reconnexion, il repart du `remaining_seconds` rejoué par le hub. Sans rejeu (question fermée entre-temps), pas de chrono.
- **Q7 Coût du redessin.** La spec borne la **région du chrono** : environ 130 × 40 px, dans l'en-tête de 60 px, au-dessus des cartes, sans recouvrir la bande repeinte par le clignotement d'une carte du haut ni le débord de l'étiquette « Ton choix » ; si elles se touchent malgré tout, le redessin de la zone redessine aussi le chrono. Le chrono n'est redessiné **qu'au changement de seconde affichée**. La durée de son redessin est **mesurée au smoke du `feat`**, Wi-Fi connecté et sous trafic.

**Décision** — le chrono du buzzer est rouvert : cette décision **remplace #99 sur le chrono** (le reste de #99 tient), **modifie #54** (source du temps : `remaining_seconds` puis `time_limit` ; recalage au tick dormant), **modifie #55** (le chrono ne continue plus après l'appui : figé sur « Buzz envoyé » ; rose au lieu de rouge) et **précise #59** (US-FW-016 : région du chrono, CA-7 et CA-8). La note « à confirmer à l'implémentation » du CDC §8.2 est tranchée par Q2.

**Alternatives écartées** (rappel des options que la documentation portait avant ce choix ; le détail des cartes est dans le thread) — garder #99 (pas de chrono, F1 non traitée) ; partir de `started_at` (pas d'horloge murale sur le buzzer) ; partir toujours de `time_limit` (le rejeu à la reconnexion repartirait du temps plein) ; continuer le chrono sur « Buzz envoyé » (maquette `speed-02`, CDC, #55 : contredit la suspension du hub) ; passer au rouge (le rouge est l'alerte, charte § 2) ; redessiner l'en-tête entier chaque seconde (≈ 800 × 60 px, plus près du temps d'une carte que de celui d'une petite région).

**Choix de Claude, à relire en PR** (rédaction, sans nouveau comportement de partie jouée) —
- Coordonnées de la région écrites en bornes (« environ 130 × 40 px, à droite de l'en-tête, au-dessus de y 102 ») plutôt qu'en pixels exacts : le `feat` les fixe et les prouve en pixels (`redraw-check`). L'anneau de 44 px ne tient pas dans 40 px de haut : centré dans l'en-tête (y 68 à 112), il touche la bande y 102 à 120 repeinte par le clignotement de la carte B ; la règle de Q7 « si elles se touchent, le redessin de la zone redessine aussi le chrono » s'applique alors, et le redessin du chrono repeint sous découpe ce qu'il recouvre (fond de l'en-tête, chrono, part d'une étiquette), comme US-FW-016 CA-8 (décision #241).
- Sur « Buzz envoyé », « figé » se lit au sens strict : rien ne le recale (ni un `timer_tick` dormant), jusqu'à l'écran suivant.
- `remaining_seconds` ou `time_limit` présents mais **négatifs** : non tranché, laissé au `feat` comme point à challenger (le hub ne les envoie pas : `Math.max(0, …)`, borne de 5 à 60 s).

**Constats reportés d'office** (hors partie jouée) — la charte § 4 dit « 94,3 % de la partition » : valeur périmée, corrigée en 75,2 % (décision #242). La géométrie de US-FW-016 citait « 120 s » et « 300 s » alors que le hub borne `time_limit` à 60 s : la largeur maximale est celle de « 60 s ». `scripts/fake-hub.ps1` n'envoie ni `time_limit` ni `remaining_seconds` : à étendre avec le `feat` (dette). L'anti-rebond lit encore l'horloge lui-même (deux lectures par tour) : dette existante, inchangée. La capsule « temps imparti » du titre reste reportée. La dette « l'or sert encore d'accent » perd l'anneau du chrono : il est blanc, puis rose à 5 s ou moins (Q3).

**Surplus pour des sessions suivantes** (non tranché) — chiffres du chrono en 84 px (charte § 4, attend l'Advance) ; « trois battements » d'urgence à 5 s (charte § 7) ; latence non mesurée entre l'émission du hub et la réception ; « Trop tard » en SPEED (jamais lu sans buzz : `timer_end` et `question_result` dans le même tour). Côté Angular (à reporter dans `quiz-live-angular`, pas dans ce dépôt) : aucun seuil d'urgence et « Ns » sans espace.

**Conséquences** —
- Specs réécrites : US-FW-011 (statut, périmètre, CA-3, CA-7, CA-8, CA-12, CA-14, CA-15, constats), US-FW-012 (statut, périmètre, CA-1, CA-2, CA-3, CA-4, CA-6, CA-11, CA-13, CA-15, CA-16, constats), US-FW-016 (statut, géométrie, CA-7, CA-8, CA-10, constats), US-FW-015 (CA-1, CA-7), US-FW-018 (renvoi au nouveau nom de la dette), index des specs ; CDC §8.2 (rose, « Buzz envoyé » figé, note du chrono) ; charte § 4 (75,2 %) et § 9 (chrono F1 spécifié). US-FW-013 relue : sans changement (pas de chrono au résultat).
- `DEBTS.md` : « Chrono : ni horloge ni rafraîchissement hors message » réécrite et renommée « Chrono : spécifié, rien d'implémenté » (spécification, existant, manque, non mesuré, points laissés au `feat`, surplus, tranches) ; le faux hub (« Messages du hub vers les buzzers… ») doit envoyer `time_limit` et `remaining_seconds` ; « Réactions, animations et chrono inchangés par le jalon des maquettes » renvoie le chrono à sa dette ; les habillages reportés du MCQ et du SPEED perdent l'anneau et la variante « urgent » ; A4 du jalon, « Animation : preuves restantes », « Animation : coût d'un redessin », « Clignotement : l'écran entier se déchire », « l'or sert encore d'accent » et les conditions de réouverture qui citaient le chrono mis à jour. Aucune dette soldée.
- **Tranches `feat(rendering)` proposées**, MCQ d'abord, puis SPEED (deux `feat`, chacun atteignable en production) :
  1. `feat(rendering): show the countdown on the multiple-choice screens` — lecture de `time_limit` ; modèle du chrono (départ, seconde affichée, arrondi au supérieur, arrêt à 0 s, rose à 5 s ou moins) partagé ; en-tête de l'écran des propositions, de l'appui et de « Réponse enregistrée » ; région du chrono dans `RegionRedrawer` et redessin au changement de seconde par `RetainingScreen` ; recalage au `timer_tick` (dormant) ; coupure et rejeu ; `fake-hub.ps1` étendu ; smoke avec la mesure du redessin, Wi-Fi connecté et sous trafic.
  2. `feat(rendering): show the countdown on the speed screens` — écran d'ouverture, « Buzz envoyé » figé, `buzz_unlocked` qui recale, rejeu de `question_open`.
- **Coût flash estimé** : Basic à 1 528 785 / 2 031 616 o (75,2 %, décision #242) ; police 0 o (Oswald 38 embarquée) ; code 1 à 3 Ko ; anneau au pinceau de disques (comme `GfxScreen.h:393-413`) moins de 1 Ko. À mesurer par la CI du `feat`.
- Aucune ligne de `src/`, `lib/`, `test/` ni `scripts/` changée ; les maquettes ne sont pas touchées (écarts listés en PR : anneau or, « le chrono continue » de `speed-02`, « passe au rouge » des fiches `qcm-02b` et `speed-01c`).

**Fichiers** : `docs/decisions/DECISIONS.md`, `docs/specs/US-FW-011-question-a-choix-multiples-a-lecran.md`, `docs/specs/US-FW-012-question-de-rapidite-a-lecran.md`, `docs/specs/US-FW-015-coupure-elimination-et-refus-a-lecran.md`, `docs/specs/US-FW-016-animer-lecran.md`, `docs/specs/US-FW-018-classement-final-et-fin-de-partie.md`, `docs/specs/README.md`, `docs/CDC-FIRMWARE-BUZZER.md`, `docs/design/CHARTE-GRAPHIQUE.md`, `DEBTS.md`.

## #247 — feat(rendering): show the countdown on the multiple-choice screens

**Date** : 2026-12-21. **Contexte** — la décision #246 a spécifié le chrono du buzzer et laissé au `feat` la base de l'anneau, la géométrie exacte et les valeurs que le hub n'envoie pas. Première des deux tranches : les questions à choix multiples (US-FW-011 CA-3, CA-7, CA-8, CA-12, CA-14, CA-15 ; US-FW-016 CA-7, CA-8, CA-10 ; US-FW-015 CA-1, CA-7).

**Choix d'Olivier** (2026-12-21, cartes du thread) —
- **Place : planche C, à droite et aligné.** Anneau de 44 px centré dans l'en-tête comme « Question N » (y 90), texte « N s » en Oswald 38 px aligné à droite à la marge de 10 px, largeur réservée à « 60 s » : l'anneau ne bouge pas quand le nombre passe de deux chiffres à un. Sous la carte B choisie, l'étiquette « Ton choix » passe devant le chrono et en cache le bas ; éteinte, le bas réapparaît : voulu.
- **Anneau : la part du temps total** (`time_limit`) qui reste, y compris à la reconnexion (10 s sur 30 : un tiers).

**Décision** — le chrono est un objet valeur (`Countdown`) **porté par le modèle d'écran** (`ZonesScreen`, `MarkedZonesScreen`), avec son heure de départ. `RetainingScreen::Animate` avance celui du dernier écran retenu : l'appui, l'accusé et la restitution d'un appui non envoyé reprennent donc le même décompte, à la seconde courante, sans état à part ; un écran qui n'en porte pas l'arrête. `RegionRedrawer::RedrawCountdown` repeint la seule région (118 × 45 px) sous découpe, dans l'ordre de l'écran complet ; `RedrawHighlightedZone` redessine aussi le chrono, puisque les régions se touchent.

**Choix de Claude, à relire en PR** —
- Départ du décompte : l'heure du tour où l'écran est affiché (premier `Animate`), comme le clignotement.
- Épaisseur de l'anneau (5 px, 4/36 du diamètre), piste (`#8e6df7`, `--track`) et écart de 12 px lus dans la maquette ; la part restante part du haut et s'étend dans le sens horaire (son extrémité recule donc vers le haut en se vidant, comme la maquette), par secondes affichées. Tracé par `fillArc` de LovyanGFX, sans lissage.
- Valeurs que le hub n'envoie pas : durée négative, « 0 s » ; reste supérieur au total, anneau plein ; `remaining_seconds` sans `time_limit` entier, la base est la valeur de départ.
- `timer_tick` (dormant) : port `CountdownAdjuster`, distinct de `Screen` ; la valeur est montrée aussitôt et décompte à partir du prochain tour. Il amorce un chrono absent, son total est alors sa valeur.
- Une seconde et une phase au même tour : les deux valeurs sont calculées d'abord, puis le chrono et la carte sont redessinés ; le bas du chrono est peint deux fois quand la carte est la B.
- `RetainingScreen` ne garde plus de copie de l'écran qui clignote : elle montrerait une seconde périmée.
- Sonde `esp32-tearing-probe` : S3 retiré (résultats dans #245), S4 (chrono seul) et S5 (chrono et carte B dans la même action) ajoutés ; un `GfxScreen` neuf par passage, sinon il croit chargée une police que l'écran de pause a changée.

**Preuves** — tests natifs hors PlatformIO (registre inaccessible depuis la session : googletest 1.17.0, ArduinoJson 7.4.3, g++ 13.3, `-Wall -Wextra -Werror`) : 74 suites, 2 517 tests verts ; `redraw-check` 313 vérifications, `overflow-check` 474 ; 62 références (8 nouvelles, les 54 autres inchangées). Mutants à la main listés dans la PR. Builds ESP32, taille flash et Sonar : la CI seule. Smoke du 2026-12-22 (Basic, vrai hub, puis sonde) : 57/57 assertions, 18 observations sur 21 conformes, dont les 15 de la partie. Redessin du chrono 2,5 / 2,7 / 3,4 ms, chrono et carte B 37,4 / 39,5 / 45,5 ms (Wi-Fi coupé / repos / trafic). **Trois passages de la sonde déchirent l'écran** : chrono et carte au repos et sous trafic, chrono seul sous trafic. Aucun CA ne fixe de seuil : consigné dans la dette « Clignotement : l'écran entier se déchire », à corriger dans une session `fix(rendering)`.

**Conséquences** — la dette « Chrono : spécifié, rien d'implémenté » devient « Chrono : écrans SPEED à faire ». `fake-hub.ps1` : `question_choices` porte `time_limit` (touches `d`, `f`), la touche `0` rejoue une question à 10 s sur 30. Suite : `feat(rendering): show the countdown on the speed screens`.

**Fichiers** : `lib/rendering/` (`Countdown.h`, `CountdownAdjuster.h`, `CountdownLayout.h`, `CountdownStyle.h` nouveaux ; `DisplayState.h`, `LcdRenderer.h`, `Palette.h`, `RegionRedrawer.h`, `RetainingScreen.h`, `ScreenModel.h`, `ScreenPresenter.h`), `lib/serialization/`, `src/GfxScreen.h`, `src/main.cpp`, `tools/screen-render/`, `tools/tearing-probe/`, `scripts/fake-hub.ps1`, `platformio.ini`, `test/`, specs US-FW-011, 012, 015, 016, 018, charte § 9, `DEBTS.md`.

## #248 — fix(rendering): shake the screen less while a zone blinks

**Date** : 2026-12-22. **Contexte** — la sonde `esp32-tearing-probe` (décisions #244, #245 et #247) montre l'écran entier qui se décale ou se dédouble pendant le clignotement. Au vote, chaque phase écrivait ≈ 163 000 à 302 000 fois un pixel du tampon d'image (la cellule et la bande de l'étiquette, repeintes du fond, puis de la carte, du cadre, du texte) pour 10 065 pixels réellement changés.

**Choix d'Olivier** (2026-12-22, carte du thread) — **le vote seul**, plutôt que le vote et le résultat : le résultat (or, puis blanc), dont toute la carte change, reste en dette. Après la mesure (carte du même jour) : **fusionner avec un titre exact**, « shake the screen less » au lieu de « keep the screen steady », que la mesure dément ; la suite dans une autre PR.

**Décision** — au vote, `GfxScreen::RedrawHighlightedZone` ne repeint que ce qui change : les quatre bords droits du cadre, écrits une seule fois, ses quatre coins arrondis (carrés de 19 px, sous découpe) et la place de l'étiquette « Ton choix ». L'image des deux phases est la même au pixel près. Le redessin du chrono ne dessine plus l'étiquette que si elle est dans sa région (carte B).

**Choix de Claude, à relire en PR** —
- Coins et place de l'étiquette repassent par le fond avant leur contenu : leurs bords lissés se mélangeraient sinon à ceux de la phase d'avant. Les bords droits n'ont pas de lissage, ils n'en ont pas besoin.
- La place de l'étiquette est repeinte par le même code que la région du résultat (`RedrawZonesRegion`) : un seul ordre de dessin.
- La largeur de l'étiquette vient des avances de la police (`ProportionalTextMeasurer`, 102 px comme la police lissée) : savoir où elle est ne charge plus la police de 30 px.
- La dalle en mémoire de `tools/screen-render` compte les écritures : « rien ne change » ne voyait pas un pixel réécrit de sa propre couleur.
- `esp32-tearing-probe` reste, contrat du port série inchangé ; elle sera retirée quand la mesure aura confirmé le correctif.

**Écritures de pixel par phase** (LovyanGFX 1.3.0 sur PC, quatre cartes, avec et sans chrono, éteint / allumé) — avant : 162 688 à 166 549 / 298 272 à 302 133 ; après : 17 020 à 17 529 / 27 756 à 28 265, sur 11 024 pixels distincts. Résultat, inchangé : 166 585, pour 66 748 pixels changés (bonne réponse A, joueur B).

**Mesures de la sonde avant ce correctif** (Basic ; reprises de la dette, qui ne garde que l'état courant) —
- 2026-12-20, smoke de la PR #309, 35/35, sans Wi-Fi ni hub : déchirement seulement sur le vrai clignotement (S1) à 15 MHz, ni à 12 ni à 10 MHz ; ni la copie de 768 000 o en PSRAM hors image (S2) ni l'envoi du sprite plein écran (S3) ne déchirent ; voile sur la case aux trois fréquences (piste non prouvée : un redessin plus long qu'une image sur l'unique tampon). Moyennes à 15 / 12 / 10 MHz : S1 36,1 / 34,2 / 33,3 ms, S2 48,3 / 44,1 / 42,1 ms, S3 48,4 / 44,3 / 42,2 ms ; image de la dalle 28,7 / 35,9 / 43,1 ms (855 × 504 points).
- 2026-12-20, smoke de la PR #310, 31/31, 15 MHz, −66 dBm, flot UDP à 0,99 Mo/s, 87 % reçu : S1 ne déchire ni Wi-Fi coupé ni au repos, mais sous trafic ; S3 à aucun palier ; voile aux trois paliers. Moyennes coupé / repos / trafic : S1 36,2 / 37,8 / 43,9 ms, S3 48,3 / 48,7 / 54,1 ms. Le déchirement de S1 sans Wi-Fi, vu à #309, n'est pas revenu : il est intermittent. Le trafic l'aggrave, mais n'explique pas seul celui de la PR #308 (sprite plein écran), que S3 ne reproduit pas.
- 2026-12-22, smoke de la PR #312, 57/57, 15 MHz, −61 dBm, flot UDP à 1,00 Mo/s : S1 36,0 / 38,0 / 41,5 ms (stabilité non demandée) ; S4 (chrono seul) 2,5 / 2,7 / 3,4 ms, stable coupé et au repos, déchire sous trafic ; S5 (chrono et carte B) 37,4 / 39,5 / 45,5 ms, stable coupé, déchire au repos et sous trafic, sans séparer la part du chrono de celle du clignotement. Le flot de 1 Mo/s est artificiel : le cas proche d'une partie est S5 au repos.

**Mesures de la sonde après ce correctif** (2026-12-22, smoke de la PR #313 sur le Basic, `45535a1`, 55/55, 15 MHz, −62 dBm, flot UDP à 0,96 Mo/s ; moyennes coupé / repos / trafic) —
- S1 13,1 / 14,9 / 17,3 ms : un décalage en 10 s coupé, deux au repos, à presque chaque phase sous trafic.
- S4 (le témoin, non allégé) 2,8 / 3,1 / 3,5 ms : stable coupé et au repos, « beaucoup bougé » sous trafic.
- S5 16,0 / 17,9 / 20,2 ms : stable coupé, un décalage en 10 s au repos, « beaucoup bougé » sous trafic.
- En partie réelle : « du mieux », stable la plupart du temps, deux ou trois légers décalages au vote B, quelques-uns au vote C ; image des deux phases conforme. Au résultat (or, puis blanc, non traité), petits artefacts noirs et décalages plus rares.

**Ce que la mesure dit** — le correctif réduit le défaut, il ne le supprime pas. Environ dix fois moins de pixels écrits ne donnent que deux à trois fois moins de temps : le reste du temps n'est pas l'écriture des pixels (sa part n'est pas mesurée). Une phase éteinte de 11 ms et un chrono de 3,5 ms déplacent encore l'image : réduire encore le dessin ne suffira pas, la suite est du côté de la dalle (fréquence de pixel, tampon). Aucun seuil de durée n'est fixé.

**Preuves** — tests natifs hors PlatformIO (googletest 1.17.0, ArduinoJson 7.4.3, `-Wall -Wextra -Werror`) : 74 suites, 2 522 tests verts ; `redraw-check` 383 vérifications, `overflow-check` 474 ; 62 références inchangées. Mutants à la main listés dans la PR. Builds ESP32 et Sonar : la CI seule. Smoke du 2026-12-22 : 55/55 assertions ; 15 observations sur 23 conformes, les 8 autres portent toutes sur la stabilité (mesures ci-dessus).

**Conséquences** — la dette « Clignotement : l'écran entier se déchire » reste ouverte (déchirement réduit, non supprimé ; résultat or et blanc ; suites) ; le « travail inutile » de la dette « Chrono : écrans SPEED à faire » est soldé ; la sonde reste, avec ses dettes, jusqu'à ce qu'une mesure montre un écran stable.

**Fichiers** : `src/GfxScreen.h`, `lib/rendering/ZoneGrid.h`, `test/test_zone_grid/test_zone_grid.cpp`, `tools/screen-render/{MemoryPanel.h,redraw-check.cpp,README.md}`, `tools/tearing-probe/{TearingProbe.cpp,README.md}` et `platformio.ini`, `.github/workflows/ci.yml` (commentaires), US-FW-016, index des specs, `DEBTS.md`.

## #249 — feat(board): play on the CrowPanel Advance

**Date** : 2026-12-22. **Contexte** — les quatre CrowPanel Advance 5.0 sont arrivées ; la carte relevée porte le SKU DIS02050A-1 et le modèle AP066, que seul le PCB V1.5 d'Elecrow porte (V1.0 à V1.3 : DIS02050A) : révision V1.5, déduite, non lue. Les schémas Eagle V1.3 et V1.5 d'Elecrow (commit 4c0866ff) ont les mêmes 325 composants et les mêmes 126 liaisons : le câblage des décisions #190, #200 et #201 vaut pour elle. Le démarrage de #200 envoyait la commande du rétro-éclairage une seule fois, sans réessai ; l'exemple d'Elecrow, lui, attend que le contrôleur (0x30) et le tactile (0x5D) répondent.

**Choix d'Olivier** (2026-12-22, cartes du thread) — première PR sur l'Advance : écran, tactile et bouton, sans le son ; l'attente dure 5 s au plus, puis le démarrage continue quand même.

**Décision** —
- **Attente** : `BoardWakeUp` (`lib/board/`) lit 0x30 et 0x5D ; tant que l'un manque, commande 250 à 0x30, GPIO 1 (ligne INT du tactile) tenu bas 120 ms puis relâché en entrée, 100 ms de pause, nouvelle lecture. Source : lesson-03 `BigInch_LVGL.ino`, V1.2 et V1.3. Elle passe entre l'ouverture du bus (`WireBoardController::Begin`) et le rétro-éclairage, avant le GT911. Démarrage hors partie jouée : constat dans US-FW-005, aucun CA.
- **Issue** : une ligne sur le port série (`BoardReadinessMessage`), contrat du smoke test.
- **Dalle** : 16 MHz, polarités 0, comme lesson-03, qui dessine par LovyanGFX. Les polarités 0 sont celles de tous ses exemples LovyanGFX pour V1.2 et V1.3 en Arduino ; la fréquence varie (lesson-05 et 06 : 16 MHz, lesson-04 : 18, usine et guide V1.3 : 21), la plus basse est retenue. Les 18 MHz et polarités 1 de #190 viennent de l'exemple `PlatformIO/`, qui dessine par le pilote ESP-IDF.
- **Basic** : inchangé, tout est sous `BOARD_CROWPANEL_ADVANCE`.

**Choix de Claude, à relire en PR** —
- La dernière séquence est écourtée pour que la dernière lecture tombe à 5 000 ms : sans cela, l'attente finirait à 5 060 ms.
- Le port `TouchInterruptLine` n'a que `HoldLow` et `Release` : rien ne peut piloter la ligne haute. L'adaptateur écrit le niveau bas avant de passer en sortie (Elecrow fait l'inverse).
- Un port `I2cDevice` à part : `BoardController` sert l'ampli et le rétro-éclairage, qui n'interrogent rien.
- L'échec du message affiche la constante de 5 000 ms, pas la durée mesurée : un bus bloqué ajoute jusqu'à 50 ms par échange (`Wire` 2.0.17).

**Écartés** — la boucle sans fin d'Elecrow (une carte en panne bloquerait le buzzer) ; ses 50 ms de pause après `Wire.begin` (la boucle les couvre) ; une attente non bloquante (`setup()` l'est déjà) ; GPIO 1 dans `TouchPanelProfile` (le Basic n'en a pas l'usage : sa ligne INT est derrière le PCA9557).

**Preuves** — tests natifs hors PlatformIO (googletest 1.17.0, ArduinoJson 7.4.3, `-Wall -Wextra -Werror`) : 75 suites, 2 535 tests verts, dont `test_board_wake_up` (13). Mutants à la main : 20, dont 19 tués, 1 équivalent (détail dans la PR) ; la revue indépendante en a trouvé trois autres survivants (séquence non rejouée, tactile seul muet), tués par le treizième test. Adaptateurs : syntaxe contrôlée contre des doublures d'`Arduino.h` et `Wire.h`. Builds ESP32 : la CI seule. Smoke du 2026-12-22 sur une V1.5 (`c56b21c`, vrai hub) : 34/34 assertions, 10 observations sur 13 conformes. Carte prête en 221 à 222 ms à chacun des cinq démarrages, dont trois à froid : une séquence de réveil a suffi à chaque fois, et elle a toujours servi. Quatre cartes touchées juste, bouton rouge lu USB branché. Les trois « non » portent sur la stabilité de l'image, en jeu seulement (dette).

**Conséquences** — `DEBTS.md` : « Ampli du haut-parleur : séquence d'Elecrow quand 0x30 ne répond pas » et « Env `esp32-advance` : démarrage et bouton jamais exécutés » soldées ; « dalle jamais allumée » devient « l'image se décale en jeu ». CDC du boîtier, Q3 : IO44 constaté, ordre des broches d'UART0-IN ; Q4 : V1.5.

**Fichiers** : `lib/board/` (`BoardWakeUp.h`, `BoardReadiness.h`, `BoardReadinessMessage.h`, `I2cDevice.h`, `TouchInterruptLine.h`), `lib/rendering/RgbPanelProfile.h`, `src/` (`WireI2cDevice.*`, `ArduinoTouchInterruptLine.*`, `WireBoardController.*`, `main.cpp`), `test/test_board_wake_up/`, `test/test_rgb_panel_profile/`, `platformio.ini` et `.github/workflows/ci.yml` (commentaires), US-FW-005, US-FW-021, `hardware/enclosure/CDC-boitier.md`, `DEBTS.md`.


## #250 — chore(rendering): measure the image shift on the CrowPanel Advance

**Date** : 2026-12-22. **Contexte** — sur la CrowPanel Advance V1.5, l'image se décale en jeu, même au repos une fois le Wi-Fi connecté (smoke de la PR #314, décision #249, dette « l'image se décale en jeu »). Premier suspect : le DMA de la dalle lit l'image en PSRAM, que le Wi-Fi et le dessin sollicitent aussi. On mesure avant de corriger, comme pour le Basic (décisions #244 et #245).

**Choix d'Olivier** (2026-12-22, carte du thread) — « 16, 12 MHz et tampon rapide » : trois réglages comparés sur la carte, sous Wi-Fi ; la sonde montre, son œil juge.

**Décision** —
- `direct16` puis `direct12` : LovyanGFX 1.3.0, Arduino 2.0.17, env racine `esp32-advance-shift-probe`. `bounce16` : pilote RGB de l'ESP-IDF 5.5.4 avec bounce buffer, Arduino 3.3.9 (pioarduino 55.03.39), projet à part `tools/bounce-trial/`.
- Par réglage, quatre passages de 10 s : S0 (image fixe) et S5 (chrono et clignotement), Wi-Fi au repos puis sous un flot UDP. Contrat du port série : `tools/shift-probe/README.md`.
- Le firmware du jeu (`src/`, `lib/`, envs `esp32` et `esp32-advance`) ne change pas ; la sonde du Basic garde son contrat.

**Choix de Claude, à relire en PR** —
- **Projet à part** : deux versions de la plateforme ne doivent pas partager un dossier de paquets ; `PLATFORMIO_CORE_DIR` à lui, job et cache CI à lui.
- **Même dessin** : `GfxScreen` et les passages sont les mêmes fichiers ; seule la dalle change (`BouncePanel`, posée sur le tampon du pilote, même base que `Panel_RGB`).
- **Mêmes signaux**, lus dans les deux sources (`EspRgbSignals.h`, testé en natif) : le front de l'horloge que LovyanGFX règle par `pclk_idle_high` est `pclk_active_neg` pour l'ESP-IDF ; les deux moitiés du bus de données sont échangées, LovyanGFX rangeant l'octet fort d'abord ; HSYNC et VSYNC par `idle_low`, l'inverse de la polarité.
- **Bounce buffer de 20 lignes** (deux tampons, 64 000 octets de SRAM) : le choix d'Elecrow pour cette carte ; la FAQ LCD d'Espressif conseille 10 lignes et dit « plus grand est meilleur ». Pour savoir si la méthode marche, on lui donne ses chances ; la taille se réduira au correctif.
- **Cache** : le CPU relit le tampon par le cache où il l'écrit, rien à synchroniser (le pilote ne le fait pas non plus avec un bounce buffer).
- **Redémarrage entre `direct16` et `direct12`** reconnu par sa seule cause (`ESP_RST_SW`), sans drapeau en mémoire RTC : la sonde n'en demande pas d'autre.
- **Partage** : `tools/probe-common/` (logique pure et code de la carte), tiré de la sonde du Basic, dont les 30 tests passent sans changement.

**Limites de l'essai** —
- Les bibliothèques précompilées d'Arduino 3.3.9 ont une ligne de cache de données de 32 octets et n'exécutent pas le code depuis la PSRAM ; avec un bounce buffer, la FAQ LCD d'Espressif demande 64 octets et ce mode. `CONFIG_LCD_RGB_RESTART_IN_VSYNC` y est actif. Une image instable ne condamnerait donc pas le bounce buffer.
- `bounce16` change le pilote **et** la version d'Arduino, donc la place des tampons du Wi-Fi : `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP` les laisse aller en PSRAM en 2.0.17, il est éteint en 3.3.9, et la FAQ LCD d'Espressif cite son extinction parmi les remèdes. Une image stable serait probante pour l'ensemble, pas pour le bounce buffer seul (revue de la PR #315).
- Au palier `idle`, la tâche qui jette le flot UDP tourne aussi (toutes les 1 ms) : ce n'est pas le Wi-Fi seul.

**Ce que fait Elecrow** (dépôt au commit 4c0866ff) — la démo d'usine de la V1.2 (`factory_sourcecode/V1.2`, binaire V1.2 et V1.3) dessine par LovyanGFX à 21 MHz, sans bounce buffer. Son binaire porte la même version de bibliothèques (lib-builder 64f25bc, ESP-IDF v5.1.4-358-gbd2b9390ef) que leur paquet `ESP32S3_120M`, donc la PSRAM à 120 MHz, qu'Espressif dit expérimentale. Le Wi-Fi n'y démarre que par des tests du port série. Sa fluidité ne dit donc rien de notre cas.

**Écartés** — la PSRAM à 120 MHz (expérimentale) ; Arduino 4 ; passer le jeu à Arduino 3 avant de savoir si cela sert ; recompiler l'ESP-IDF avec 64 octets de ligne de cache (à rouvrir si `bounce16` est instable).

**Preuves** — tests natifs hors PlatformIO (googletest 1.17.0, ArduinoJson 7.4.3, `-Wall -Wextra -Werror`) ; mutants à la main listés dans la PR. `bounce-trial` compilé en session avec sa vraie plateforme ; les deux sondes de la racine, avec Arduino 3.3.9 seulement : leur vraie plateforme (6.12.0) est à la charge de la CI. Smoke joué sur la carte, ci-dessous.

**Mesure** (smoke du 2026-12-22, V1.5, 60 assertions sur 60, 17 observations d'Olivier) — « l'image entière a-t-elle bougé ? », 10 s par passage :

| Réglage | S0 repos | S5 repos | S0 trafic | S5 trafic | Action de S5, repos / trafic | Octets reçus / envoyés |
| --- | --- | --- | --- | --- | --- | --- |
| `direct16` | souvent | souvent | souvent | souvent | 18,4 / 21,2 ms | 0,96 |
| `direct12` | non valable | non valable | non valable | non valable | 17,6 / 20,4 ms | 0,95 |
| `bounce16` | jamais | jamais | jamais | jamais | 23,7 / 27,0 ms | 0,70 |

- **`direct12` n'est pas valable** : Olivier avait répondu « jamais » et « image nette », puis a précisé après le smoke n'avoir vu que des fonds colorés, immobiles, et pas l'écran attendu. La carte dessinait (lignes du port série conformes) ; la dalle ne montrait pas l'image. Rien ne dit donc que 12 MHz corrige le décalage.
- **Cause non prouvée**, deux suspects confondus par la sonde : la fréquence (le contrôleur ST7262 demande 23 à 27 MHz d'après sa fiche technique V1.0, § 7.3.4 ; 12 MHz en est à la moitié, 16 MHz est déjà hors plage) et le redémarrage logiciel qui précède `direct12` seul.
- **Trou du smoke** : aucune question ne demandait si les textes et les quatre propositions étaient visibles.
- **Le bounce buffer tient aussi**, à 16 MHz, mais l'action de S5 dure environ 28 % de plus et 30 % des octets UDP envoyés ne sont pas reçus (5 % avec LovyanGFX). L'écart ne s'attribue pas au tampon seul (limites ci-dessus). Olivier a confirmé après le smoke y avoir vu le vrai écran de question : c'est le seul des trois réglages encore candidat.
- **À 16 MHz, l'image fixe bouge déjà** Wi-Fi au repos : le clignotement n'est pas la cause.
- **Pas encore constaté** : une vraie partie avec le hub, une séance longue, le son. Un passage par case, réglages toujours dans le même ordre.

**Conséquences** — `DEBTS.md` : la dette du décalage reste ouverte, le remède n'est pas choisi ; nouvelle dette « Sonde de l'Advance et essai du bounce buffer ». Les deux programmes se retirent avec le correctif.

**Fichiers** : `tools/shift-probe/`, `tools/bounce-trial/`, `tools/probe-common/` (nouveaux), `tools/tearing-probe/{TearingProbe.cpp,ProbePlan.h,README.md}`, `test/test_shift_probe/`, `platformio.ini`, `.github/workflows/ci.yml`, `DEBTS.md`.


## #251 — fix(rendering): keep the image steady on the CrowPanel Advance

**Date** : 2026-12-22. **Contexte** — sur la CrowPanel Advance, l'image du jeu se décale (décision #249). L'essai de la décision #250 l'a vue en place dans tous ses cas avec le pilote RGB de l'ESP-IDF 5 et son bounce buffer, à 16 MHz : seul réglage encore candidat.

**Choix d'Olivier** (2026-12-22, carte du thread) — « Oui, tout le périmètre » : le vrai jeu passe à cette solution sur l'Advance seule ; US-FW-016 CA-11 ; les deux programmes d'essai de l'Advance sont retirés.

**Décision** —
- **Projet à part** : `boards/advance/platformio.ini`, env `esp32-advance` (Arduino 3.3.9, pioarduino 55.03.39), mêmes `src/` et `lib/`. L'env disparaît du `platformio.ini` racine. Son dossier de paquets, `~/.pio-advance`, est écrit dans le fichier : rien à taper de plus que `pio run -d boards/advance -e esp32-advance`.
- **Dalle** : `BounceBufferPanel` et `AdvanceLcd` (`src/`), signaux traduits par `EspRgbSignals` (`lib/rendering/`, testé en natif). `Lgfx.h` reste celle du Basic ; `main.cpp` choisit au même endroit que le reste de la carte.
- **Même table de partitions** : `nvs` ne bouge pas, la configuration du buzzer est gardée.
- **Basic** : ni son pilote, ni son Arduino ne changent.

**Ce que le passage à Arduino 3.3.9 aurait cassé, corrigé ici** (relecture des sources, pas constaté sur la carte) —
- **Page de configuration** : le serveur appelle `canHandle(WebServer &, …)` et `canRaw(WebServer &, …)`, dont la version de base répond « non » sans déléguer aux anciennes. Changer le seul type de l'adresse compilait, et toute page aurait répondu 404.
- **Nom du point d'accès** : `WiFi.softAPmacAddress` lit une copie remplie par l'événement de démarrage, donc parfois nulle (« BuzzOLive-0000 ») ; l'adresse est lue au pilote (`esp_wifi_get_mac`), dans les deux versions.
- **Réveil du tactile** : `digitalWrite` n'écrit rien sur une broche pas encore passée en sortie ; le niveau bas est posé par `gpio_set_level`, avant la sortie comme avant.
- **Taille du programme** : cette plateforme ne borne le binaire que par une partition `ota_0` ; `board_build.app_partition_name = factory` rend la limite de 2 031 616 octets.

**Choix de Claude, à relire en PR** —
- **Dalle qui ne démarre pas** : une ligne sur le port série, puis LovyanGFX dessine sur une dalle vide de même taille (sans elle, le premier dessin planterait). Constat dans US-FW-005.
- **Bounce buffer gardé à 20 lignes** : la taille que l'essai a vue tenir ; la réduire demanderait une nouvelle mesure.
- **`I2sSpeaker.cpp` hors du build de l'Advance** : aucun appelant, pilote déprécié dans l'ESP-IDF 5 (dette).
- **Bibliothèques et drapeaux répétés** dans les deux fichiers PlatformIO (dette « Dépendances flottantes »).

**Écartés** — passer aussi le Basic à Arduino 3 (interdit par le périmètre, sans besoin) ; un second env à la racine (les deux versions partageraient un dossier de paquets) ; recompiler l'ESP-IDF (seulement si CA-11 échoue).

**Preuves** — build de session avec la vraie plateforme, trois bibliothèques prises à leurs dépôts au lieu du registre : flash 90,1 % (1 829 899 octets), RAM 16,6 %. `test_esp_rgb_signals` : 3 tests, 6 mutants tués. **Smoke joué par Olivier** le 2026-12-22 (tête 4ad33be, V1.5, vraie partie avec le hub) : 29 assertions sur 29, 36 observations, textes lus sur tous les écrans. Image en place sur 9 écrans de jeu sur 11, seul défaut nommé par Olivier : un écran noir très bref juste après chaque vote (dette « Écran noir très bref juste après un vote »). Aucune connexion perdue, aucun redémarrage ; tactile, bouton rouge, appui jugé immédiat et page de configuration au téléphone constatés. La page ne s'est pas ouverte seule sur son téléphone (US-FW-022 CA-13) ; ouverte à la main, elle marche. Aller-retour hub, buzzer, hub : 143 à 448 ms, 312 en moyenne (19 mesures, sans point de comparaison).

**Conséquences** — `DEBTS.md` : la dette du décalage est soldée par le smoke, remplacée par « Écran noir très bref juste après un vote » ; « Sonde de l'Advance et essai du bounce buffer » supprimée ; nouvelles dettes : limites du bounce buffer, programme à 90 % de sa partition, `I2sSpeaker` hors du build, comportements d'Arduino 3.3.9 non constatés.

**Fichiers** : `boards/advance/platformio.ini`, `platformio.ini`, `.github/workflows/ci.yml`, `scripts/compiler-warnings.py`, `src/` (`AdvanceLcd.h`, `BounceBufferPanel.h`, `main.cpp`, `ConfigurationPortal.{h,cpp}`, `ArduinoTouchInterruptLine.cpp`), `lib/rendering/` (`EspRgbSignals.h`, commentaires de `BoardPanel.h` et `RgbPanelProfile.h`), `test/test_esp_rgb_signals/`, `tools/` (`shift-probe/` et `bounce-trial/` retirés), US-FW-005, US-FW-016, US-FW-022, `docs/specs/README.md`, `JALON-images-et-sons.md`, `DEBTS.md`.


## #252 — fix(rendering): keep the question on screen when the player votes

**Date** : 2026-12-23. **Contexte** — au smoke de la décision #251, Olivier voit un écran noir très bref juste après chaque vote. L'appui, puis `answer_received`, réaffichaient l'écran entier (`fillScreen`, bandeau, en-tête, quatre cartes) dans l'unique tampon d'image : environ 940 000 écritures de pixel à chaque fois, pour 10 065 (appui) et 4 197 (accusé) pixels qui changent.

**Choix d'Olivier** (2026-12-23, carte du thread) — « Le vote seul » : l'appui et l'accusé. Le passage au résultat reste un écran entier.

**Décision** —
- **Ce qui est repeint voyage dans le modèle** : `MarkedZonesScreen::redraw` (`WholeScreen`, `Mark`, `MarkAndHeader`), rempli par `RetainingScreen`, comme `ConnectionLostScreen::bannerOnly`. L'écran passe toujours par `Screen::Display` : `TappableZonesScreen` désactive le tactile sans changement, `RegionRedrawer` ne grandit pas.
- **Repli sur l'écran entier** dès que l'écran affiché n'est pas la même question : autre écran (coupure, résultat), autre bandeau du haut, autres propositions, autre zone déjà marquée ; et toujours pour un résultat.
- **Dessin** : `GfxScreen` réutilise `RedrawHighlightedZone` (phase allumée) et `RedrawZonesRegion` sur l'en-tête à gauche du chrono.

**Écartés** — une méthode de plus dans `RegionRedrawer` (le tactile resterait actif, ou deux chemins à tenir) ; comparer les écrans dans `GfxScreen` (il ne retient aucun écran, et n'est pas testé en natif).

**Preuves** — écritures de pixel, quatre cartes, avec et sans chrono : appui 936 815 à 938 542 avant, 27 756 à 28 265 après ; accusé 938 894 à 940 621 avant, 112 971 à 130 771 après. `redraw-check.cpp` : 515 vérifications. **Smoke joué par Olivier** le 2026-12-23 (tête e0062bf, Advance V1.5, vraie partie avec le hub) : 23 assertions sur 23, aucun écran noir sur 7 moments de vote sur 7, carte, en-tête, chrono et bandeau corrects, aucune trace. Aucun noir vu non plus au passage au résultat. Second appui touché mais sans le signal sonore du PC, donc effet à l'écran non jugé ; le hub n'a reçu qu'un vote par question.

**Conséquences** — `DEBTS.md` : « Écran noir très bref juste après un vote » supprimée, le smoke confirme ; nouvelle dette « Résultat et envoi raté : écran encore redessiné en entier ».

**Fichiers** : `lib/rendering/{ScreenModel,RetainingScreen}.h`, `src/GfxScreen.h`, `test/` (`test_retaining_screen`, `test_screen_model`, `test_tappable_zones`, `test_connection`), `tools/screen-render/{redraw-check.cpp,README.md}`, US-FW-011, US-FW-016, `DEBTS.md`.


## #253 — feat(sound): play the hub's jingles on the speaker

**Date** : 2026-12-23. **Contexte** — le lecteur du son d'une `url` était écrit et testé, mais rien n'était branché (décisions #177 à #189). Les cartes Advance et les haut-parleurs sont arrivés, et l'image de l'Advance est stable depuis la décision #251.

**Choix d'Olivier** (2026-12-23, deux cartes du thread) —
- **Jingles et sons de question** dans cette PR ; les dix sons système ensuite (F3).
- **La veille du Wi-Fi coupée dès le démarrage**, sur l'Advance : elle est active par défaut et retarde les paquets, pour le son comme pour les appuis. Le coût en autonomie est accepté, non mesuré.

**Décision** —
- **Pilote** : `I2sSpeaker` passe à `driver/i2s_std.h` (ESP-IDF 5). Il ne sert plus que l'Advance ; le Basic reste muet, ses broches 4, 5 et 6 étant des lignes de sa dalle.
- **Avance du haut-parleur** : 32 tampons de 256 trames (32 Kio de RAM interne), soit 170 ms à 48 kHz au lieu de 43 : de quoi couvrir un retard du réseau.
- **Un son part avec toute son avance** : le canal I²S reste arrêté (`Prepare`) pendant que ses tampons se remplissent, et part (`Play`) quand ils sont pleins ou que le son est arrivé en entier (`Finish`). Relevé à la revue : parti dès le premier paquet, le son n'avait aucune réserve au début (un écran dessiné à cet instant le hachait) et le pilote, au repos, sautait la moitié du premier tampon. Le départ attend au plus 8 192 échantillons : 170 ms de son à 48 kHz, une seconde à 8 kHz, reçus aussi vite que le réseau les donne.
- **Un son n'est fini qu'une fois entendu** : `SpeakerTail` déduit du temps écoulé ce que le haut-parleur a pris sans l'avoir joué. Sans cela, l'ampli se serait coupé avant la fin du son, et un son suivant d'une autre fréquence l'aurait tronqué.
- **Le son a sa propre tâche** : `SoundTask` fait tourner `SoundLoop` toutes les millisecondes, sur le cœur de `loop()`, avec une priorité plus haute : le son interrompt le dessin. Au premier smoke test, le tour du son était dans `loop()` : le son se hachait à l'arrivée des quatre propositions et à l'appui, le dessin de l'écran durant plus que l'avance de 170 ms (cause déduite, durée du dessin non mesurée). Un tour et une demande de `loop()` (`SoundRequests`) passent un par un, sous un verrou ; le jeton accepté, lu par la tâche, a le sien. Après une élimination, le tour continue et coupe l'ampli.
- **Bibliothèques de l'ESP-IDF recompilées pour l'Advance** (`custom_sdkconfig`) : lignes de cache de 64 octets, code en PSRAM, fenêtre TCP de 23 040 octets au lieu de 5 760. Mesuré sur la carte par un programme d'essai (branche à part, non fusionnée). Avant : la recopie d'une bande de l'image, faite en 1,03 ms au plus, en prenait parfois 1,4 à 1,8 pendant un son, et 1 à 13 images étaient décalées à chaque essai, pour les cinq façons de faire tourner le son (cœur 1, cœur 0, `loop()`…), aucune sur 3 422 sans son ; le son avait des trous, la fenêtre TCP ne laissant passer qu'environ 174 Ko/s à 33 ms d'aller-retour (calcul) pour 176 nécessaires. Après : 0,87 ms au pire, aucune image décalée sur 7 878, aucun trou en vingt airs. Les trois réglages ont été essayés ensemble : la part de chacun n'est pas mesurée.
- **Tâche du son sur le cœur de `loop()`** : placée sur le cœur 0 au second smoke test, puis sur le cœur 1 au troisième, l'image se décalait dans les deux cas. Le cœur n'était pas la cause ; le cœur 1 est gardé, seul mesuré avec les bibliothèques recompilées.
- **PlatformIO Core 6.1.19 de pioarduino pour l'Advance** : la plateforme 55.03.39 efface `tool-scons` pendant la construction si ce n'est pas la version 4.8.1, or PlatformIO 6.2, d'origine ou de pioarduino, apporte la 4.11.1 : la construction échoue après la recompilation (PC d'Olivier, puis CI de cette PR, 2026-12-23). `scripts/require-pioarduino-core.py` l'arrête avant la recompilation, avec la commande à lancer, et met aussi la 6.1.19 dans l'environnement Python de la plateforme, dont le PlatformIO construit le jeu après la recompilation. Les composants facultatifs d'Arduino, inutiles au jeu, sont retirés : l'un d'eux, téléchargé dans une version plus récente, ne compilait plus. Le Basic et les tests gardent PlatformIO 6.2.0. Le dossier de paquets devient `~/.platformio-adv` : pioarduino n'efface d'anciennes bibliothèques recompilées que dans un chemin contenant `.platformio`.
- **Volume à 10 %** (`SpeakerVolumePercent`), choisi par Olivier entre 5, 10, 15 et 25.
- **Haut-parleur qui ne démarre pas** : une ligne sur le port série, les échantillons sont perdus, le jeu continue.

**Écartés** — une avance plus longue (de la RAM interne, sans garantie : la durée du dessin n'est pas mesurée) ; garder l'ancien pilote I²S (déprécié) ; lire plus de 512 octets par tour (à faire si le son se hache, dette) ; couper la veille du Wi-Fi pendant les sons seulement (écarté par Olivier).

**Preuves** — `test_sound_loop` (13 tests, dont un par appel fait pendant un tour ; la chaîne entière sur un haut-parleur factice), 13 tests de plus à `test_buffered_sample_output`. `I2sSpeaker` et le câblage : compilés par la CI, non testables en natif. Smoke test sur l'Advance, 2026-12-23, à `0545542` : 28 assertions sur 28 ; observations conformes 21 sur 23 (son haché à l'arrivée des propositions et à l'appui, corrigé ensuite), image en place, ni souffle ni claquement. Aller-retour hub, buzzer, hub : 17 ms en moyenne, contre 312 la veille avec la veille du Wi-Fi. Second smoke test, court, le même jour, à `dd2cc26` : 24 assertions sur 24 jouées (bouton rouge non branché) ; son jamais haché, appui compris, mais image décalée par moments (S4, S2). Troisième, très court, à `4bdb1e8` : 21 assertions sur 21 jouées, volume validé, image encore décalée par moments, son haché une fois (transfert de 11,7 s pour 10 s de son). Les bibliothèques recompilées : mesurées d'abord avec un programme d'essai (aucune image décalée sur 7 878), puis constatées avec le jeu au quatrième smoke test, sur `main` à `be50050` (2026-12-23) : 21 observations jouées sur 21, aucune non conforme (image en place, son jamais haché, volume de 10 % confirmé).

**Conséquences** — `DEBTS.md` : « `I2sSpeaker` hors du build », « Lecteur de son : non câblé » et « commandes de l'ampli jamais envoyées » supprimées ; nouvelle dette « Veille du Wi-Fi coupée : autonomie et Bluetooth ».

**Fichiers** : `src/{main.cpp,I2sSpeaker.h,I2sSpeaker.cpp,SoundTask.h,SoundTask.cpp,WiFiHttpStream.cpp}`, `lib/session/AcceptedTokenTracker.h`, `lib/sound/{SpeakerTail,SpeakerVolume,SoundRequests,SoundQueue,SoundLoop,BufferedSampleOutput,Speaker,AmplifiedSoundPlayer,SpeakerAmplifier}.h`, `lib/dispatch/HubMessageDispatcher.h`, `boards/advance/platformio.ini`, `scripts/require-pioarduino-core.py`, `.github/workflows/ci.yml`, `.gitignore`, `test/{test_sound_loop,test_buffered_sample_output,test_sound_player}/`, US-FW-021, `JALON-images-et-sons.md`, `DEBTS.md`.


## #254 — feat(sound): play the system sounds on the speaker

**Date** : 2026-12-23. **Contexte** — les jingles et les sons de question sortent du haut-parleur de l'Advance depuis la décision #253 ; les dix sons système (`play_system_sound`) restaient muets : `StreamingSoundPlayer::Play` rendait faux (US-FW-021 CA-11, lot F3).

**Choix d'Olivier** (2026-12-23, carte du thread) — **un port de fichier et un lecteur dédié** (écartés : extraire le décodage commun de `JingleDownloader`, refactor du code validé au smoke 4 ; un faux flux HTTP sur un fichier, qui simulerait un jeton et un statut 200).

**Décisions** —
- **`SoundFiles`** (`lib/sound/`) : le port des fichiers de sons (`Open`, `Read`, `IsEnded`, `Close`). **`SystemSoundReader`** : lit `<sound_id>.wav`, passe les octets au `WavStreamDecoder` (le même que les jingles), rend les échantillons et la fréquence de l'en-tête à la sortie, un morceau de 512 octets par tour, jamais plus que la sortie ne prend (CA-10). Fichier absent ou refusé : `Failed`, la file passe au suivant (CA-8). Un nom hors catalogue n'ouvre aucun fichier : le nom du fichier vient du hub, aucun chemin ne doit s'y glisser (CA-2).
- **`StreamingSoundPlayer`** reçoit le lecteur de sons système : `Play` le lance, `Stop` le ferme avec le téléchargement, un tour avance les deux, le son est en cours tant que l'un lit ou que des échantillons attendent. Rien d'autre ne change : la file, l'ampli, `SoundLoop` et `SoundTask` sont ceux des jingles.
- **`LittleFsSoundFiles`** (`src/`, Advance seule) : LittleFS sur la partition `spiffs` de la table sans OTA (1,9 Mio, dix sons de 1,5 s à 16 kHz : 469 Kio), montée sans formatage au démarrage ; non montée, une ligne sur le port série et les sons système restent muets, le jeu continue.
- **Gravure** : `scripts/generate-system-sounds.py` écrit `data/` (décision #145), `pio run -d boards/advance -e esp32-advance -t uploadfs` le grave (`data_dir` et `board_build.filesystem` posés dans `boards/advance/platformio.ini`). Les fichiers ne sont ni dans le dépôt ni dans la CI : une carte sans `uploadfs` joue les jingles mais pas les sons système.

**Écartés** — des tableaux C dans le programme (469 Kio de plus pour une application de 2 Mio déjà à 91 % sur l'Advance) ; lire un fichier entier en mémoire avant de le jouer ; un délai de 10 s pour un fichier local, qui ne se fige pas.

**Preuves** — `test_system_sound_reader` (17 tests, dont une lecture de flash qui ne rend rien avant la fin du fichier : le son échoue, la file n’est pas bloquée), `test_sound_player` (9 tests de plus pour un son système, dont deux de bout en bout avec la vraie file), `test_sound_loop` inchangé et vert ; mutations sur le lecteur et sur le câblage du lecteur de son : 8 tuées sur 9, la neuvième (`Play` rend `!= Failed` ou `== Playing`) est équivalente au départ d'un son. `LittleFsSoundFiles` et le câblage : compilés par la CI, non testables en natif. Smoke test sur l'Advance, 2026-12-24 (07h14-07h59, à `8454176`, hub `fca0d16`, construit sous Windows) : 18 assertions sur 18, 6 observations sur 6 conformes : dix sons distincts et en entier, jamais hachés, image en place, deux sons de suite sans se couper, attente coupée net, volume de 10 % confirmé.

**Constaté sur la carte** — l'image ne se décale pas pendant les lectures de flash (vu à l'œil : un décalage plus rare pourrait échapper), le volume convient, l'enchaînement est conforme.

**Conséquences** — `DEBTS.md` : « Lecteur de son : aucun son système » supprimée ; nouvelles dettes « Sons système : gravure hors CI » et « Sons système : lecture de flash pendant l'image » ; la phrase « programme d'essai » du bounce buffer et « à voir et à entendre avec le jeu » de #253 sont corrigées (smoke 4 joué).

**Fichiers** : `lib/sound/{SoundFiles,SystemSoundReader,StreamingSoundPlayer}.h`, `src/{LittleFsSoundFiles.h,LittleFsSoundFiles.cpp,main.cpp}`, `boards/advance/platformio.ini`, `test/{test_system_sound_reader,test_sound_player,test_sound_loop}/`, `test/mocks/SoundFileFakes.h`, US-FW-021, `JALON-images-et-sons.md`, `DEBTS.md`.

## #255 — chore(board): use a 16 MB partition table on the CrowPanel Advance

**Date** : 2026-12-24. **Contexte** — l'application de l'Advance (Arduino 3.3.9, son compris) occupait 91 % des 2 031 616 octets de `factory`, table du Basic (4 Mo) reprise par défaut ; la flash de la carte est de 16 Mo.

**Choix d'Olivier** (2026-12-24, carte du thread) — **application de 4 Mo, `spiffs` de 4 Mo** (écartés : application de 6 Mo ; `spiffs` de 2 Mo comme le Basic).

**Décisions** —
- `partitions-advance.csv` : `nvs` 0x9000 (inchangée, la configuration survit), `phy_init`, `factory` 0x10000 de 4 Mo, `spiffs` 0x410000 de 4 Mo (libellé monté par `LittleFsSoundFiles`), `coredump` 0xFE0000 ; 0x810000 à 0xFE0000 libre. Le Basic garde `partitions-no-ota.csv`.
- `scripts/test_partition_tables.py` (CI, `unittest discover`) : pas de chevauchement, alignements, 16 Mo, `nvs` identique au Basic, libellé lu dans le code, table choisie par chaque projet.
- Pas d'OTA (un seul emplacement). Changement de table : flashage complet, et les sons sont à regraver par `uploadfs` (`spiffs` a bougé).

**Conséquences** — `DEBTS.md` : « programme à 91 % » supprimée, « flash de 16 Mo non exploitée » reformulée. Application à 44 % (1 852 083 octets sur 4 194 304).

## #256 — feat(rendering): display the listen screen during a question sound

**Date** : 2026-12-24. **Contexte** — le hub envoie `question_media` de type son à un buzzer (hub PR #382, Angular « annoncer l'image ou le son ») et l'Advance joue le son (décision #253), mais l'écran ne changeait pas : US-FW-020 CA-2 « Écoute bien ! » était non implémenté.

**Choix d'Olivier** (2026-12-24, cartes du thread) — **déclencheur : le son d'une question seulement** (écarté : aussi les jingles `play_sound_url`, écran temporaire qui contredit le CDC §8.2 et ajoute un état « revenir à l'écran d'avant ») ; **habillage : texte + haut-parleur or** (écartés : texte seul ; maquette complète avec barres et capsule).

**Décisions** —
- `ScreenPresenter` : un `question_media` de type `sound` avec `question_index`, reçu par un buzzer Inerte, donne un `WaitingScreen` (la pile des attentes D3 et D4 : anneau or, symbole, titre, sous-titre) : titre « Écoute bien ! », sous-titre « Question N », nouveau symbole `WaitingSymbol::Kind::Speaker`. Armé, sans numéro ou de type image : l'écran ne bouge pas.
- `WaitingSymbol::Speaker` : la géométrie de la maquette `pre-02-sound` (caisson, cône, deux ondes) à l'échelle 3,8 px par unité, relative au centre de l'anneau ; `GfxScreen::DrawSpeakerSymbol` la dessine, vivante ou atténuée à la coupure (aucun code de plus pour la coupure : `DimmedScreen::waiting`).
- L'écran reste jusqu'au message suivant (US-FW-020 CA-5, décision #37).

**Écartés** — un `ListenScreen` dédié (quatre visiteurs de plus : coupure, zones tactiles, rétention, dessin) ; `QuestionTitleScreen` (la pastille « Question N » au-dessus, mais pas d'anneau ni de symbole).

**Conséquences** — US-FW-020 CA-2 et CA-10 réécrits pour le son, US-FW-021 CA-7 ; `DEBTS.md` : l'entrée « Photo ou son… » mise à jour, « Écoute bien ! : l'ordre des lignes et l'habillage » ajoutée. Références de rendu : `question-sound-listen`, `connection-lost-question-sound` (62 → 64).

**Constaté sur la carte** (smoke 6, 2026-12-24 15h34-15h43, tête 56ead75, depuis sans changement de production) : 19/19 assertions ; l'écran « Écoute bien ! » (anneau, haut-parleur, « Question 1 ») pendant le son, haut-parleur bien dessiné et centré, écran resté après la fin de l'air, remplacé par le titre, son en entier, image en place, volume de 10 % conservé. **Non constaté** : CA-4 (buzzer armé), le hub refusant `trigger_media` pendant une question ouverte (`INVALID_STATE`) : la règle n'est prouvée que par les tests natifs.

**Fichiers** : `lib/rendering/{DisplayState,ScreenPresenter,WaitingSymbol}.h`, `src/GfxScreen.h`, `tools/screen-render/main.cpp` et ses références, `test/{test_screen_presenter,test_lcd_renderer,test_waiting_symbol}/`, US-FW-020, US-FW-021.

## #257 — feat(rendering): display the photo of a question before the question

**Date** : 2026-12-24. **Contexte** — le hub envoie `question_media` de type image (hub PR #382, Angular « annoncer l'image ou le son ») ; le buzzer lisait le message (CA-1) mais n'avait ni écran d'attente ni chargeur ni dessin : US-FW-020 CA-3, CA-8 et CA-9 étaient non implémentés. Cible : CrowPanel Advance (16 Mo, PSRAM) ; le Basic ne reçoit pas les médias (jalon, D6).

**Choix d'Olivier** (2026-12-24, cartes du thread) — **une seule PR, de bout en bout** (écran d'attente, téléchargement, décodage, dessin ; écartée : l'attente seule d'abord) ; **plafond de 1 Mo côté buzzer, au-delà l'attente reste** (écartés : 2 Mo avec un délai relevé à 15-20 s ; aucun plafond, soit 10 Mo du hub, qui échouerait par délai pour la plupart des photos de téléphone). Le débit du son (≈ 176 Ko/s) donne ≈ 6 s pour 1 Mo ; il n'a pas été mesuré sur une image.

**Décisions** —
- `ScreenPresenter` : un `question_media` de type `image` avec `question_index`, reçu par un buzzer Inerte, donne un `TextScreen{« Question N »}` ; armé ou sans numéro, l'écran ne bouge pas. Aucun nouveau type d'écran : `RetainingScreen` et la coupure le gèrent déjà.
- `LcdRenderer` demande la photo à un port `PhotoRequests` **après** l'avoir affiché et l'annule dès qu'un autre écran s'affiche (liaison perdue et élimination comprises) : la photo ne se dessine jamais sur un écran qui n'est plus celui de son attente (CA-8). Port absent sur le Basic.
- `PhotoLoader` (`lib/photo`) : `GET` avec le jeton accepté, lecture par morceaux de 1 Ko, 16 au plus par tour de `loop()`, dans un tampon `PhotoBuffer` (`PsramPhotoBuffer`, `ps_malloc`) ; à la fin de la réponse, entière (`HttpStream::IsComplete` : une connexion fermée avant la fin du corps annoncé est abandonnée, revue du 2026-12-24), `JpegHeader` lit la taille dans l'en-tête et refuse tout ce que TJpgDec ne lit pas (progressif, autres SOF, composantes autres que 1 ou 3, échantillonnage, tables, longueur du segment) avant qu'un pixel soit dessiné ; puis un seul appel de décodage. Échec (non-200, injoignable, 10 s, plus de 1 Mo, tampon plein, format refusé) : l'attente reste, rien n'est émis, aucun nouvel essai. **Écart avec le constat 4 de la spec** : le téléchargement ne bloque pas `loop()`, seul le décodage le fait.
- `PhotoLayout` + `GfxScreen::ShowPhoto` : cadre blanc de 764 × 400 px à (18, 70), bordure de 2 px, photo recadrée au centre (cover) dans la fenêtre par la zone de découpe de LovyanGFX ; sans capsule ni coins arrondis.
- Câblage : sur l'Advance seulement, une seconde `WiFiHttpStream` (la première sert au son), `lcdRenderer.UsePhotoRequests` avant la connexion, `photoLoader.Advance()` à chaque tour de `loop()`.

**Écartés** — un `PhotoScreen` dans `ScreenModel` portant les octets (quatre visiteurs de plus, des octets dans un type valeur) ; télécharger directement dans le décodeur de LovyanGFX par un `DataWrapper` (bloque `loop()` pour tout le téléchargement, 10 s au pire) ; PNG (le hub n'accepte que le JPEG, D7).

**Conséquences** — US-FW-020 CA-3 à CA-5, CA-7 à CA-10 réécrits, `DEBTS.md` mise à jour (CA-8 et CA-9 jamais constatés sur la dalle). Références de rendu : `question-image-wait`, `question-photo-wide`, `question-photo-portrait` (64 → 67). Suite proposée hors firmware : redimensionner la photo à l'envoi dans Angular.

**Fichiers** : `lib/photo/`, `lib/sound/{HttpStream,HttpResponseReader}.h`, `lib/rendering/{DisplayState,ScreenPresenter,LcdRenderer,PhotoRequests}.h`, `src/{GfxScreen.h,PsramPhotoBuffer.*,main.cpp}`, `tools/screen-render/` (programme, mires, références), `test/test_photo/`, `test/{test_screen_presenter,test_lcd_renderer}/`, US-FW-020.

## #258 — feat(rendering): show the time left on the speed screens

**Date** : 2026-12-25. **Contexte** — la spec US-FW-012 (décision #246) décrivait le chrono de la rapidité (ouverture, « Buzz envoyé » figé, `buzz_unlocked`, rejeu) sans l'écran « X a buzzé », parce que le hub n'envoyait aucun temps au `buzz_locked`. Le hub l'envoie depuis sa PR #442 (`remaining_seconds`, arrondi au supérieur comme `buzz_unlocked`, décision #284 du hub) et la copie du protocole est à jour (PR #326). Aucun écran de rapidité n'avait encore de chrono (dette « Chrono : écrans SPEED à faire »), celui du MCQ existant depuis la décision #247.

**Choix d'Olivier** (2026-12-25, cartes du thread) — **périmètre : le chrono de la rapidité en entier et le temps figé sur « X a buzzé »** (écartés : « X a buzzé » seul ; le chrono de #246 sans temps sur « X a buzzé ») ; **emplacement : à droite du bandeau de « X a buzzé »**, comme le chrono de l'en-tête (écartés : dans la zone du titre ; texte seul sans anneau) ; **rien sur « À toi ! »** (`buzz_accepted` ne porte pas de temps ; écartée : y reprendre la valeur figée à l'appui local).

**Décisions** —
- `SpeedOpeningScreen`, `BuzzSentScreen` et `StatusBannerScreen` portent un `countdown` optionnel. `ScreenPresenter` le pose : `question_open` part de `remaining_seconds` sinon `time_limit` (même règle que le MCQ) ; `buzz_unlocked` repart de son `remaining_seconds` sur le total de la question retenue, **sans lui l'écran revient sans chrono** (le chrono retenu n'est qu'une valeur de départ que personne n'avance) ; `buzz_locked` donne son `remaining_seconds` sur le même total, sans lui pas de temps.
- `RetainingScreen` fait décompter celui de l'ouverture (même animateur, même horloge, redessin au seul changement de seconde par `RegionRedrawer::RedrawCountdown(const SpeedOpeningScreen &)`) et le **tient** (`Countdown::Held`) sur « Buzz envoyé », à la seconde affichée à l'appui. « Buzz envoyé » et « X a buzzé » ne décomptent pas ; un `timer_tick` (dormant) ne les recale pas.
- `GfxScreen` : le chrono de l'ouverture et de « Buzz envoyé » est dessiné par `DrawCountdown` à droite de l'en-tête ; sur « X a buzzé » il tient la droite du bandeau et le texte se centre, le nom se tronquant, dans la place à gauche de l'anneau (de x 0 à 672).
- Écart avec #246 Q1 : « X a buzzé » avait « rien ». Les autres choix (Q2 à Q7) tiennent.

**Écartés** — un drapeau « figé » dans `Countdown` (un chrono qu'on ne fait pas avancer suffit : `Held()` en donne la copie sans heure de départ, et seul l'écran qui décompte est avancé) ; reprendre le chrono retenu à `buzz_unlocked` sans `remaining_seconds` (faux : il n'a pas décompté pendant le buzz).

**Conséquences** — US-FW-012 CA-1 à CA-3, CA-6, CA-9, CA-11 et CA-16 réécrits ; dette « Chrono : écrans SPEED à faire » remplacée par « Chrono SPEED : restes » (smoke et durée du redessin, temps de « À toi ! », 84 px et battements). Références de rendu : sept de plus (67 → 74), `redraw-check` et `overflow-check` étendus. **Non constaté sur la dalle** : smoke à jouer.

**Fichiers** : `lib/rendering/{Countdown,ScreenModel,ScreenPresenter,RetainingScreen,RegionRedrawer}.h`, `src/GfxScreen.h`, `tools/screen-render/`, `test/{test_countdown,test_screen_presenter,test_retaining_screen,test_lcd_renderer,test_deserialization,test_connection}/`, US-FW-012, `DEBTS.md`.

## #259 — feat(rendering): resync the countdown on the hub time tick

**Date** : 2026-12-25. **Contexte** — le hub émet `timer_tick { remaining_seconds }` aux buzzers toutes les 5 s pendant le minuteur d'une question, en MCQ et en SPEED (hub PR #443 ; premier tick 5 s après l'ouverture ou après `buzz_unlocked`, aucun tick à 0, arrondi au supérieur). `docs/protocol/messages.json` du hub a changé : la garde `protocol-drift` et `test_protocol` étaient rouges tant que la copie n'était pas refaite.

**Choix d'Olivier** (carte du 2026-12-25) : « Recopier et se recaler ».

**Décisions** —
- `docs/protocol/messages.json` recopié tel quel depuis main du hub ; `timer_tick` classé « lu » (`remaining_seconds`) dans `test_protocol`.
- Aucun code de production ne change (un commentaire de `CountdownAdjuster.h` mis à part) : le recalage (`LcdRenderer` → `CountdownAdjuster` → `RetainingScreen`, décision #247, étendu à la rapidité par #258) existait, testé en natif, dormant parce que le hub n'émettait rien. Il devient atteignable en production : d'où `feat`.
- Les textes « dormant » et « le hub n'émet pas `timer_tick` » sont réécrits (US-FW-011 CA-8, US-FW-012 CA-4, CDC §8.2, README des specs, US-FW-016 CA-7, DEBTS, commentaire de `CountdownAdjuster.h`, faux hub).
- Constat repris des décisions précédentes, inchangé : un tick ne remplace jamais l'écran ; sur « Buzz envoyé » et « X a buzzé » le chrono reste figé ; hors écran de question, le tick est ignoré.

**Écartés** — recalage à la milliseconde (`started_at` reste ignoré, pas d'horloge murale) ; lissage du saut d'une seconde (YAGNI tant que la dérive n'est pas mesurée sur la dalle).

**Conséquences** — la dérive du chrono est bornée à 5 s de décompte local ; un saut d'une seconde est possible à chaque tick (non mesuré sur la dalle).

**Fichiers** : `docs/protocol/messages.json`, `test/test_protocol/test_protocol.cpp`, `lib/rendering/CountdownAdjuster.h` (commentaire), `scripts/fake-hub.ps1` (commentaire), docs.

## #260 — docs(specs): log in the buzzer over HTTPS

**Date** : 2026-12-25. **Contexte** — SonarQube Cloud signale `cpp:S5332` (HTTP clair) sur le login de `HttpTokenFetcher.h` depuis le 2026-12-18 : le Security Rating des nouvelles lignes passe à B et la porte de `main` est rouge. Une première PR (`NOSONAR`, #329) a été refusée par la garde de la décision #175 (`NOSONAR` interdit) et fermée.

**Choix d'Olivier** (cartes du 2026-12-25) : passer le login en HTTPS (plutôt qu'accepter l'alerte dans l'interface Sonar) ; commencer par les specs ; certificat auto-signé du hub, **épinglé** par le buzzer, empreinte transmise par Angular pendant l'appairage Bluetooth.

**Décisions** —
- US-FW-025 couvre tout le trafic buzzer ↔ hub (login, WebSocket, GET de jingle et de photo), pas seulement le login : un login chiffré avec un jeton en clair derrière n'aurait pas de sens.
- Aucun repli sur HTTP, jamais ; sans empreinte enregistrée le buzzer reste à l'écran d'appairage (CA-9).
- Quatre tranches : essai de place sur le Basic (firmware), hub, Angular, câblage firmware. La dette Sonar est soldée à la quatrième.

**Écartés** — autorité locale flashée dans chaque buzzer ; TLS sans vérification ; `NOSONAR` ; accepter l'alerte dans l'interface Sonar (recommandé, non retenu).

**Conséquences** — la porte Sonar de `main` reste rouge jusqu'à la tranche 4. Risque nommé : la place du client TLS sur le Basic (constat 1), à mesurer en tranche 1.

**Fichiers** : `docs/specs/US-FW-025-parler-au-hub-en-https.md`, `docs/specs/README.md`, `DEBTS.md`, `docs/decisions/DECISIONS.md`.

## #261 — feat(rendering): show the time left on the your-turn screen

**Date** : 2026-12-25. **Contexte** — la décision #258 avait écarté « À toi ! » faute de temps : `buzz_accepted` n'en portait pas. Le hub l'envoie depuis sa PR #446 (`remaining_seconds`, le même que celui du `buzz_locked`, décision #288 du hub) ; la copie du protocole (`docs/protocol/messages.json`) est recopiée et la garde `protocol-drift` reste verte.

**Choix d'Olivier** (carte du 2026-12-25) : « Recopie + temps sur À toi ! ». Rouvre #258 pour cet écran seulement.

**Décisions** —
- `ScreenPresenter` donne au bandeau de `buzz_accepted` le même temps tenu que celui de `buzz_locked` (`HeldCountdownOf`, écrit une fois) : `remaining_seconds` sur le total de la question retenue ; sans lui, pas de temps (ancien hub).
- Dessin : `DrawStatusBannerOf` pose déjà le chrono à droite du bandeau et centre le texte dans la place restante ; rien de nouveau côté géométrie.
- **Choix de session, à challenger** : sur le bandeau or allumé le blanc et le rose étaient illisibles (constaté sur les rendus PC), donc `CountdownStyle::OnGold` : encre, **rouge `#e8174f` à 5 s ou moins**, piste = encre éclaircie de 25 % vers l'or. La phase éteinte du clignotement (fond sobre) garde le blanc et le rose. Le rouge n'est pas dans la maquette (qui reste en or, dette « Maquettes : l'or sert encore d'accent »).
- `test_protocol` : `buzz_accepted` lit `remaining_seconds`.

**Écartés** — un chrono toujours blanc sur l'or (illisible) ; pas d'urgence sur l'or (le temps tenu à 5 s ou moins en perd son signal).

**Conséquences** — US-FW-012 CA-8 et CA-3 réécrits ; la dette « Chrono SPEED : restes » perd « À toi ! » ; références de rendu : 3 de plus (74 → 77, `speed-your-turn-countdown`, `-off`, `-urgent`). **Non constaté sur la dalle** : smoke à jouer.

**Fichiers** : `docs/protocol/messages.json`, `lib/rendering/{ScreenPresenter,CountdownStyle,ScreenModel}.h`, `src/GfxScreen.h`, `tools/screen-render/`, `test/{test_screen_presenter,test_countdown_style,test_lcd_renderer,test_protocol}/`, US-FW-012, `DEBTS.md`.

## #262 — feat(config): pair the buzzer over Bluetooth from Angular

**Date** : 2026-12-26. **Contexte** — la décision #239 a remplacé la page au téléphone par l'appairage Bluetooth depuis Angular (US-FW-024) et l'adresse saisie par la découverte du hub (US-FW-023). La logique Bluetooth était dormante (#243), l'écran d'Angular et la réponse UDP du hub existent. Rien de cette décision n'est observable en partie jouée.

**Choix d'Olivier** — la tranche 5 de US-FW-024 et les tranches 2 et 3 de US-FW-023 en une seule PR ; le Bluetooth d'abord, HTTPS (US-FW-025) ensuite.

**Décisions** (choix de Claude, démarrage) —
- **NimBLE-Arduino 2.6.1 sur les deux cartes**, à la place de la 1.4.3 de l'essai (#242) : la 1.4 ne vise pas l'ESP-IDF 5 de l'Advance, une seule version évite deux adaptateurs.
- **Bluetooth allumé après la dalle et l'écran d'init**, avant le Wi-Fi ; éteint au premier `auth_success`, après le dessin de son écran. La mémoire du contrôleur est alors rendue au tas, puis l'Advance coupe la veille du Wi-Fi : la couper plus tôt arrêterait l'ESP-IDF (corrige l'ordre de #253).
- **Attentes de `setup()` coupées en tranches de 100 ms** (`PollingSleeper`), l'appairage servi après chacune ; il est aussi le premier geste de chaque tour de `loop()`, même arrêté par un `401` ou un `400`.
- **`WiFi.begin` rappelé toutes les 30 s** : le framework ne réessaie pas seul après un second refus du mot de passe, que la box peut opposer à tort.
- **Écran d'appairage** : trois lignes centrées sous le bandeau d'init, titre blanc, nom or, consigne lavande ; affiché une fois, l'écran d'init revient avec le Wi-Fi.
- **Un Wi-Fi perdu pendant les réessais du login** ne ramène pas l'écran d'appairage.
- **Arrêt manqué de la pile** : `Bluetooth: did not stop.` sur le port série, la veille du Wi-Fi reste active ; le jeu continue.
- **Quatre champs enregistrés** ; un ancien bloc à six clés est lu, puis réécrit à quatre au prochain enregistrement. `hubFingerprint`, qu'Angular écrit déjà, est ignoré.

**Écartés** — deux versions de NimBLE ; garder la page en secours (US-FW-024 CA-10) ; un `setup()` non bloquant (dette existante).

**Conséquences** — un buzzer appairé trouve le hub mais **ne passe pas le login contre le hub de `main`**, qui n'écoute plus qu'en TLS, tant que US-FW-025 n'est pas codée. Les captures D6, `scripts/read-qr-codes.py`, `tools/nimble-trial` et leurs étapes de CI sont retirés. `docs/protocol/messages.json` est recopié du hub (trois `url` en `https://`), sans rapport avec le reste.

## #263 — feat(startup): talk to the hub over HTTPS with a pinned certificate

**Date** : 2026-12-27. **Contexte** — tranche 4 de US-FW-025 (décision #260) : le hub ne parle plus que TLS, Angular écrit déjà l'empreinte ; le buzzer l'ignorait et ne passait pas le login.

**Décisions** (choix de Claude, démarrage) —
- **Une classe, `PinnedTlsClient`**, pour les quatre usages : `verify` du framework avant que `connect` ne rende un succès, donc avant tout octet applicatif ; sans nom d'hôte.
- **La couche réseau de WebSockets est la nôtre** (`WEBSOCKETS_NETWORK_TYPE=10`), en TLS épinglé même pour `ws://` ; bibliothèque épinglée au commit `08292d6`.
- **Sans empreinte valide, la configuration est invalide** : l'écran d'appairage existant, sans Wi-Fi ; le compte enregistré est gardé.
- Poignée de main bornée à 5 s ; piles qui font du TLS à 12 288 octets ; mémoire de mbedTLS en PSRAM sur l'Advance, demandée au démarrage (`mbedtls_platform_set_calloc_free`) : le réglage du `sdkconfig` n'atteint pas `libmbedcrypto.a`, que pioarduino ne recopie pas (échec du premier smoke test).
- **Mémoire du Wi-Fi et de lwIP en PSRAM sur l'Advance**, tampons d'émission fixes (4 en réception, 6 en émission) : au deuxième smoke test, le HTTPS passe mais le tas interne tombe à 188 octets ; au troisième, il ne descend plus sous 6 380.

**Écartés** — l'empreinte donnée à la bibliothèque WebSockets (connexion en échec, hôte cherché dans le certificat) ; une sous-classe de `WebSocketsClient` ; un repli sur HTTP.

**Conséquences** — un buzzer déjà appairé doit l'être **une fois de plus** depuis Angular. `scripts/fake-hub.ps1` ne sert plus au buzzer (dette). L'essai TLS (`tools/tls-trial`) et ses deux envs sont retirés. L'alerte Sonar `cpp:S5332` est soldée. Constaté sur l'Advance le 2026-12-28 ; Basic compilé seulement.

## #264 — feat(reconnection): keep trying to reconnect until the hub is back

**Date** : 2026-12-28. **Contexte** — depuis la #49, trois échecs de reconnexion (environ 15 s) retiraient le buzzer du jeu jusqu'à son redémarrage. Un hub relancé en pleine partie perdait donc tous ses buzzers, alors qu'il sait leur rejouer la question. **Rouvre la #49** ; remplace « Tentative N/3 » et « Hors jeu » de #29, #58, #66 et #67.

**Choix d'Olivier** (quatre cartes) —
- **Toutes les 5 s, sans fin** : 12 tentatives par minute, sous la limite du hub (15).
- **Un seul écran de coupure** : le dernier écran atténué sous « Connexion perdue » et « Reconnexion… », sans numéro.
- **Hub revenu à une autre adresse : en dette**, pas dans cette PR.
- **Au retour du hub, le buzzer repasse Inerte** (relevé par la revue) : la question d'avant la coupure a pu finir, le hub rejoue celle qui est ouverte. Remplace, dans #58, le mode conservé après la reconnexion ; il l'est toujours pendant la coupure.

**Décisions** (choix de Claude) —
- **Le mode Éliminé est supprimé**, pas mis en sommeil : compteur, écran, son et login qui le suivaient sont retirés. Le seul arrêt définitif reste le `401` ou le `400` au login.
- **Une tentative ratée n'est plus distinguée d'une perte** : la raison de fermeture de la bibliothèque n'est plus lue ; `ConnectionEventHandler` retient seulement si la liaison est établie.
- **Numéros de CA retirés gardés vides**, nom du fichier US-FW-006 inchangé (liens).

**Écartés** — un rythme ralenti après 2 minutes ; un arrêt après 10 minutes ; le numéro de la tentative à l'écran.

**Conséquences** — une perte que personne n'annonce (PC en veille, débranché) n'est toujours pas détectée (dette « Perte silencieuse du hub »). Deux buzzers sur le même compte se chassent l'un l'autre sans fin (`4004`).

## #265 — fix(reconnection): reconnect when the hub goes silent

**Date** : 2026-12-29. **Contexte** — un PC mis en veille ou débranché ne ferme pas la connexion TCP : le buzzer restait figé sur le dernier écran sans se reconnecter (dette « Perte silencieuse du hub », décision #264). Lu dans `WebSockets` au commit `08292d6` : `enableHeartbeat` est conservé entre deux connexions (seul le constructeur le remet à zéro), le hub (`ws`) répond seul aux pings, et un pong manqué trop de fois appelle `clientDisconnect`, qui émet `WStype_DISCONNECTED` ; l'adaptateur le traduit déjà en `OnConnectionLost` (US-FW-006 CA-6 à CA-8).

**Choix d'Olivier** —
- **Le ping de la bibliothèque**, et rien côté hub.
- **Environ 20 s** de détection : ping toutes les 15 s, pong attendu sous 3 s, coupure au 2ᵉ oubli, soit environ 21 s après le début du silence (seuils `>` stricts de la bibliothèque et latence de `loop()` : jamais « au plus »).

**Décisions** (choix de Claude) —
- **Port `ConnectionOpener::SetHeartbeat(HeartbeatSettings)`**, appelé par `StartupSequence::Run()` à côté de `SetReconnectInterval`, avant `Open()` ; les trois valeurs sont des constantes nommées avec leur unité dans `main.cpp` (`HUB_PING_INTERVAL_MS`, `HUB_PONG_TIMEOUT_MS`, `HUB_MISSED_PONGS_BEFORE_DISCONNECT`), assemblées en `HUB_HEARTBEAT`. Une structure plutôt que trois entiers de même type : pas d'inversion possible à l'appel.
- **Aucun appel quand le login arrête le démarrage** (comme l'intervalle de reconnexion).

**Écartés** — un chien de garde maison (horloge, dernier message reçu) : le ping de la bibliothèque est déjà là. (Le hub a son propre ping, toutes les 30 s avec fermeture au 3ᵉ oubli, `src/websocket/heartbeat.ts` : il surveille le buzzer, pas l'inverse ; la bibliothèque y répond seule.)

**Conséquences** — CA-12 de US-FW-006. Dans la bibliothèque, `handleHBPing` et `handleHBTimeout` ne tournent que si `status == WSC_CONNECTED` ; `connect()` n'est que dans la branche non connectée : un `connect()` bloquant ne retarde donc pas la détection. Reste lu, non constaté : `pongTimeoutCount`, `pongReceived` et `lastPing` ne sont remis à zéro que dans `beginSocket` (appelé une fois) ; après une coupure par heartbeat le compteur reste à 2, et à la reconnexion un 1er pong de plus de 3 s coupe aussitôt (risque faible). L'adaptateur n'a pas de test natif, les valeurs de production ne sont couvertes par aucun test (le test utilise `{7001, 1302, 5}`) et la détection n'est pas constatée sur le matériel : dette « Perte silencieuse du hub : détection lue, non constatée ».

## #266 — fix(startup): connect to the hub on the first try

**Date** : 2026-12-29. **Contexte** — depuis la #48, le démarrage faisait deux logins : celui de `setup()`, puis un autre dès l'ouverture du WebSocket. Le second ouvrait une connexion TLS dans une tâche de 12 288 octets de pile, WebSocket ouvert et Bluetooth allumé : sur l'Advance, la RAM interne manquait (`esp-aes: Failed to allocate memory`, `Login HTTP status: -1`), environ 6 s perdues à chaque démarrage mesuré (deux sur deux). **Révise la #48** (« deux logins au démarrage »).

**Choix d'Olivier** — **réutiliser le jeton du démarrage** : à la première ouverture du WebSocket, `auth` part tout de suite avec le jeton du login de `setup()`, sans second login. Ce jeton ne dispense de login qu'une fois : toute ouverture suivante, premier `auth_success` reçu ou non, garde les règles actuelles (US-FW-005 CA-9).

**Décisions** (choix de Claude) —
- **Un drapeau dans `TokenSessionMessageSender`**, levé par `UpdateToken` (que seul `StartupSequence` appelle), baissé au premier `SendAuth` ; ni nouveau port, ni changement dans `src/`.
- **`UpdateToken` garde son nom** ; seul le commentaire de `TokenUpdater`, devenu faux, change.
- **L'envoi d'`auth` et son signal au suivi tiennent en un seul endroit** (`WriteAuth`). Le premier `auth` part désormais dans l'appel de `OnConnectionEstablished` : le suivi doit être vidé avant, ce qu'un test de bout en bout fige.

**Écartés** — couper le Bluetooth avant d'ouvrir le WebSocket (l'appairage se fermerait trop tôt, US-FW-024) ; faire les deux.

**Conséquences** — une seule connexion TLS à la fois jusqu'au premier `auth_success`, si la première connexion aboutit. Sinon la suivante refait un login Bluetooth allumé : dette « NimBLE : tas interne juste ». Si la première connexion s'ouvre longtemps après le login (hub arrêté entre-temps), le jeton peut être expiré : le hub refuse, la réouverture suivante prend un jeton frais (un cycle de 5 s). **Constaté sur l'Advance le 2026-12-29** (`d6f1a64`, trois démarrages) : un seul login, `auth_success` 0,7 à 0,9 s après lui, Bluetooth éteint vers 9,4 s au lieu de 15,5 s, creux du tas interne de 22 864 octets au lieu de 5 368.

## #267 — fix(rendering): show the whole photo of a question

**Date** : 2026-12-29. **Contexte** — essai de deux vraies photos sur l'Advance (`d0cf121`) : la photo remplissait la fenêtre de 760 × 396 px et le reste était coupé. Il restait 73 % d'une photo en largeur (4096 × 2917) et 42 % d'une photo en hauteur (3098 × 3872). Une question peut porter sur ce qui est coupé. **Révise la #63 et la #257** (« photo recadrée au centre »).

**Choix d'Olivier** —
- **La photo est visible à 100 %, quitte à la réduire.**
- **Le cadre blanc serre la photo**, le fond de l'écran autour.

**Décisions** (choix de Claude) —
- **La plus grande taille qui tient** dans 760 × 396 px, au ratio de la photo ; une petite photo reste agrandie, comme avant.
- **`PhotoPlacement` perd `originX` et `originY`** : la photo commence toujours au coin de sa fenêtre.
- **Côté réduit arrondi au pixel le plus proche, au moins 1 px** ; la zone de découpe protège la bordure de l'arrondi.

**Écartés** — le cadre fixe de 764 × 400 px avec des bandes autour de la photo ; aucun cadre ; un recadrage choisi dans Angular.

**Conséquences** — une photo en hauteur n'occupe qu'environ 40 % de la largeur de l'écran (317 px pour un ratio 4:5), jugé suffisant par Olivier. Le hub et Angular ne changent pas. **Constaté sur l'Advance le 2026-12-29** (`70ae6c2`) avec deux vraies photos : 19 assertions sur 19, 11 observations sur 11.

## #268 — feat(rendering): show the name of the player in the top bar

**Date** : 2026-12-30. **Contexte** — premier essai de partie d'Olivier : le bandeau montre `quiz_buzzer_NN` au lieu du nom donné au joueur. C'était le repli de la #52, faute de message ; le hub envoie désormais `participant_name` (texte, ou `null` sans joueur) dans `game_started` et `game_resumed` (décision hub #298). **Achève la #52** (US-FW-009 CA-2) ; le nom affiché n'étant plus le compte, il ne peut plus servir à reconnaître la ligne du joueur (#137 D2, #147).

**Choix d'Olivier** — **le nom donné au joueur à gauche du bandeau**, envoyé par le hub sans que le buzzer le demande.

**Décisions** (choix de Claude) —
- **Le compte vit dans `TopBar::account`**, à côté du nom : il suit déjà le bandeau partout, `TopBarFor` reste une fonction pure et aucun nouvel état n'est à partager. `intermediate_ranking` lit le compte, la pastille garde sa couleur.
- **Le nom reste jusqu'à la partie suivante ou au redémarrage**, classement final compris ; `null` ramène au compte.
- **Une reconnexion du même compte garde le nom** : sinon `quiz_buzzer_NN` reviendrait un instant avant `game_resumed`. Un autre compte, ou aucun, repart de zéro.
- **Champ absent ou non textuel : comme `null`** (constat reporté d'office).

**Écartés** — un champ de plus dans `VisibleTopBar` ou `LcdRenderer` (le présentateur devrait alors recevoir le compte à part, et deux objets seraient à garder d'accord) ; chercher son nom dans `intermediate_ranking` par `buzzer_username` (trop tard, et `game_completed` ne le porte pas).

**Conséquences** — un nom saisi arrive pour la première fois dans le bandeau : la coupure par « … » (CA-5) devient visible en partie, et un caractère sans glyphe y laisse un blanc (dette « Remplacement des codes sans glyphe »). Si une partie disparaît du hub sans suivante, le nom reste affiché. `game_completed` ne porte toujours pas le compte : dette « Classement final : place du joueur sans compte ». **Constaté sur quatre Advance le 2026-12-30** (`3b14758`) : 32 assertions sur 32, 9 observations sur 9.

## #269 — chore(ci): review every firmware pull request automatically

**Date** : 2026-12-30. **Contexte** — le hub relit chaque PR par un agent Claude (`review.yml`, décisions #261 et #274 du hub) ; Olivier demande la même revue dans le firmware.

**Choix d'Olivier** — **la revue fait partie de la CI du firmware**, comme dans le hub.

**Décisions** (choix de Claude) —
- **Mécanique reprise telle quelle** : `anthropics/claude-code-action@v1`, `.claude/REVIEW.md` pour la grille, synthèse écrite dans `revue-synthese.md` puis publiée par le workflow, `scripts/review-guard.mjs` rend le job rouge si la synthèse manque, ne commence pas par le titre attendu ou ne nomme pas le commit relu.
- **Grille propre au C++ embarqué** : frontière `lib/` (portable, testée en natif) et `src/` (adaptateurs Arduino), contraintes de pile, de tas et de flash, protocole (`messages.json`), images de référence, gardes de CI (Sonar, `-Werror=switch`, tests ignorés).
- **Informative** : elle ne bloque ni n'approuve la PR ; seule l'absence de synthèse fait rougir le job. Brouillons et Dependabot ne sont pas relus.

**Écartés** — une revue dans le job `native-tests` (elle ralentirait la CI et partagerait ses permissions) ; une grille identique à celle du hub (TypeScript, Stryker, `it.each`).

**Conséquences** — Olivier doit créer le secret de dépôt `CLAUDE_CODE_OAUTH_TOKEN` ; sans lui le job est rouge. Une PR qui modifie `review.yml` n'est pas relue par l'action (la validation du workflow l'exige).

## #270 — fix(rendering): keep a long player name away from the title

**Date** : 2026-12-30. **Contexte** — constaté sur l'Advance après la #268 : un nom long coupé par « … » finissait à 6 px de « Buzz’O’Live » ; la colonne du nom (CA-5) allait jusqu'au bord du titre, sans écart.

**Choix d'Olivier** — **10 px au moins entre le nom et le titre** (la valeur de la marge à gauche), preuve par tests et images de référence, sans smoke sur carte.

**Décisions** (choix de Claude) —
- **`TopBarName::TitleGap` = `TextArea::Margin`** retiré de la colonne : 320 px sans pastille, 290 px avec (330 et 300 avant). Un nom de 291 à 300 px avec pastille est désormais coupé.
- **`screen-overflow-check` écrit l'écart en pixels** (10 px avant le titre) : il échoue sur l'ancien code (8 échecs) et passe sur le nouveau.
- **Seule référence changée** : `game-intro-player-name-cut` (241 pixels) ; les 75 autres sont identiques au pixel.

**Écartés** — un écart de 12 px (celui de la pastille, sans lien avec le titre) et de 20 px (coupe trop de noms moyens).

**Conséquences** — dette « … s'arrête à 6 px de Buzz’O’Live » soldée. Non constaté sur la dalle (choix d'Olivier).
