# Cahier des charges du boîtier du buzzer

> **Datation** : cadrage du 2026-12-06, session `docs(specs): frame the buzzer enclosure` (décision #146). Firmware à `main` (`00527df`, PR #199). **Aucune pièce n'est entre les mains d'Olivier** : ni le CrowPanel Advance 5.0, ni le haut-parleur, ni le bouton. Toute cote marquée **« à mesurer »** est inconnue et deviendra un paramètre du modèle, à relever au pied à coulisse à la réception. Rien n'est modélisé ni imprimé.

## 1. Objet

Un boîtier par buzzer, **imprimé en 3D**, qui loge la carte, le haut-parleur et le gros bouton rouge, pour jouer **posé sur une table et manipulé en famille** (on frappe le bouton, on touche l'écran en QCM, on se le passe, un verre peut se renverser à côté).

Le modèle est **écrit en code** (CadQuery, Python), versionné dans ce dossier et **paramétré** : chaque cote « à mesurer » est un paramètre nommé, pour qu'une mesure corrige le modèle sans le redessiner.

## 2. Choix retenus (Olivier, 2026-12-06, « go » sur les recommandations)

| # | Sujet | Choix | Écarté |
|---|---|---|---|
| B1 | Fabrication | Impression 3D **commandée à une entreprise** (service en ligne, choix d'Olivier du 2026-12-07) ; procédé recommandé : **FDM multicolore en PETG** (§5.4) | Imprimante personnelle, boîtier du commerce percé, découpe laser |
| B2 | Outil | **CadQuery** (Python) : vrai langage, paramètres typés, export STL et STEP | OpenSCAD (langage limité, pas de STEP), CAO à la souris (non versionnable) |
| B3 | Forme | **Pupitre** : écran incliné vers le joueur (≈ 20°, paramètre), bouton sur le plan du dessus devant l'écran, base lestée | Boîtier plat, écran vertical, bouton déporté |
| B4 | Bouton | Bouton d'arcade **60 mm** par défaut (diamètre en paramètre) | 100 mm champignon (à rouvrir si Olivier le préfère, voir Q2) |
| B5 | Batterie | **Option** : logement et passage du câble prévus, batterie non achetée | Batterie obligatoire, aucune place prévue |
| B6 | Accès | USB-C à l'arrière, **en bas dans un coin** pour laisser le centre au logo (alimentation, flashage) ; RST et BOOT par trous d'épingle ; S1/S0 réglé une fois au montage | Façade démontable pour flasher |
| B7 | Dépôt | `quiz-live-buzzer`, dossier `hardware/enclosure/` | Dépôt dédié |
| B8 | Logo (demande d'Olivier, 2026-12-07) | **Logo Buzz'O'Live gravé sur la face arrière**, visible des autres joueurs, en couleur (§4.1) | Face avant côté joueur (précision d'Olivier du 2026-12-07), logo imprimé et collé, logo absent |
| B9 | Ventilation (demande d'Olivier, 2026-12-07) | **Trous d'aération** dessinés dans le modèle, en cheminée (§5.1) | Boîtier fermé, aération percée après coup |

## 3. Pièces

### 3.1 CrowPanel Advance 5.0 (ESP32-S3, IPS 800 × 480)

| Donnée | Valeur | Source / statut |
|---|---|---|
| Encombrement | **136,4 × 84,7 × 15,4 mm** | openelab ; **avec ou sans coque acrylique : non dit**, à mesurer |
| Zone active | **108 × 65 mm** | openelab ; position dans le cadre **à mesurer** (centrée ou non) |
| Trous de fixation | non publiés | **à mesurer** (entraxes, diamètre, hauteur des entretoises) |
| Alimentation | 5 V ± 5 % (5,5 V max), **2 A max**, par USB-C ou UART0-IN | fiche Elecrow |
| USB-C | position et dépassement | **à mesurer** |
| UART0-IN | XH2.54-4P (entrée d'alimentation) | fiche Elecrow |
| UART0-OUT, UART1-OUT, I2C-OUT | HY2.0-4P, sorties 3,3 V 1 A max | fiche Elecrow ; positions **à mesurer** |
| SPK | PH2.0-2P, ampli intégré | fiche Elecrow |
| BAT | PH2.0-2P, Li-ion 3,7-4,2 V, chargeur intégré | fiche Elecrow |
| microSD | partage IO4-IO6 avec le haut-parleur | **pas d'accès requis** (exclusive avec le son, décision #144) |
| RST, BOOT | boutons, raccourcis en v1.2 | positions **à mesurer** |
| S1/S0 | sélecteur MIC&SPK / module sans fil / TF (v1.1 : « MIC&TF ») | réglé sur **MIC&SPK** au montage, position **à mesurer** |
| Température | -20 à 70 °C en fonctionnement | openelab |
| Version de la carte | v1.0, v1.1 ou v1.2 (boîtier d'origine modifié en v1.2) | **à relever** sur la carte |
| Masse | — | **à peser** |

### 3.2 Haut-parleur

8 Ω, 3 W, connecteur **JST-PH2.0 2 broches**, câble de 42 cm (lot Amazon). Il se branche tel quel sur `SPK`.

- Diamètre, profondeur, fixation (oreilles, trous ou collage) : **à mesurer**.
- La puissance réelle de l'ampli n'est pas publiée : le volume est une constante du firmware (décision #144, D5).

### 3.3 Gros bouton rouge

Bouton d'arcade 60 mm (B4), sans LED (`DECISIONS.md` #1), à acheter.

- Diamètre de perçage, épaisseur de panneau admise, profondeur du microrupteur sous le panneau, type de cosses : **à relever sur la fiche du bouton choisi**, puis à mesurer.
- **Câblage** : sur le Basic, le bouton est sur IO38. **L'Advance n'expose aucun GPIO libre de ce genre** : seulement des connecteurs HY2.0-4P. Recommandation : **UART1-OUT, broche IO19** (RX), en entrée avec tirage interne, contact vers GND. IO19 est l'horloge du micro I²S (une entrée du micro, pilotée par l'ESP32), donc lisible comme entrée tant que le micro n'est pas utilisé (micro hors jalon, #144). **IO20 est à éviter** : c'est la sortie de données du micro. **À vérifier sur le schéma Elecrow** (Q3). Repli : I2C-OUT (IO15/IO16) avec un petit extenseur d'E/S.
- Conséquence firmware : la broche du bouton devient une **constante par carte** (IO38 Basic, IO19 Advance), à faire dans la tranche F0 (`chore(rendering): add the CrowPanel Advanced build environment`).
- Câble : un câble HY2.0-4P vers cosses 4,8 mm (ou Dupont), à fabriquer ou acheter.

### 3.4 Autres pièces

| Pièce | Rôle | Cote |
|---|---|---|
| Câble USB-C, ou **rallonge USB-C à traversée de cloison** | alimentation et flashage | Q6 : la rallonge évite d'aligner le port de la carte au dixième près |
| Lest | stabilité quand on frappe le bouton | ≈ 200 à 300 g (paramètre), billes ou rondelles d'acier dans un logement du fond |
| Inserts thermo-insérés M3 + vis M3 | fermeture, fixation de la carte | longueurs à fixer au modèle |
| Patins silicone | antidérapant | Ø 10 à 12 mm, 4 pièces ; hauteur ≥ 5 mm pour l'aération du fond |
| Filaments | coque violette (proche `#5228d4`), et blanc, rouge, or si incrustation | selon Q10 |
| Peinture acrylique (option) | remplissage de la gravure | blanc, rouge, or |
| Batterie Li-ion 1S (option) | jeu sans fil | logement réservé d'environ 55 × 36 × 11 mm (format 103450), **polarité du PH2.0 à vérifier** avant tout branchement |

## 4. Plan d'implantation

Vue de côté (avant = joueur à gauche) :

```
                 ┌──────────────┐ ← écran (façade inclinée ≈ 20°)
                ╱               │
   ( bouton )  ╱    carte       │   ← USB-C à l'arrière
 ┌────────────╱                 │
 │  haut-parleur     [batterie] │   ← aération basse et haute
 └──────────────────────────────┘
   ▓▓▓▓▓ lest ▓▓▓▓▓      patins
```

- **Façade inclinée** : porte la carte par l'arrière, la lunette maintient le **cadre** de la dalle, jamais la zone tactile. Épaisseur de lunette au-dessus de la dalle **≤ 2 mm** pour que les zones A-D de QCM restent touchables jusqu'au bord.
- **Plan du dessus avant** : porte le bouton, centré sur la largeur, assez loin de l'écran pour qu'une main qui frappe ne masque pas la dalle (distance en paramètre). Épaisseur ≥ 4 mm avec nervures : le bouton est frappé.
- **Haut-parleur** : sur le fond ou un flanc, grille imprimée, **chambre arrière fermée** (meilleur grave, moins de vibrations du boîtier), loin du lest.
- **Câbles** : le câble de 42 cm du haut-parleur est trop long : un serre-câble ou une gorge le range.
- **Face arrière** (la plus haute, tournée vers les autres joueurs) : porte le **logo au centre** (§4.1), les trous d'aération hauts au-dessus, les trous bas et l'USB-C dans une bande basse sous le logo.
- **Encombrement estimé** : ≈ 160 (L) × 180 à 200 (P) × 90 à 110 (H) mm, à confirmer au modèle. Deux pièces au moins (corps, fond vissé), à confirmer au devis du service (§5.4).

### 4.1 Logo gravé sur la face arrière

Choix d'Olivier (2026-12-07) : le logo est sur la **face arrière**, **visible des autres joueurs** autour de la table. C'est la paroi la plus haute du pupitre (≈ 90 à 110 mm × 160 mm), qu'elle partage avec l'USB-C et l'aération :

```
 ┌──────────────────────────────┐
 │  ═══  ═══  ═══  ═══  ═══      │ ← aération haute (fentes)
 │                               │
 │        Buzz’ ● ’Live          │ ← logo, centré
 │                               │
 │  ═══  ═══  ═══  ═══     [USB] │ ← aération basse + USB-C en coin
 └──────────────────────────────┘
```

- Aucun trou ne traverse le logo ; marge ≥ 8 mm entre le logo et les fentes.

- **Logo** : la version **une ligne** des maquettes (`docs/mockups/mockup.css`, `.brand`) : « Buzz’ » en blanc, le **O = disque rouge cerclé de blanc** (le bouton), « ’Live » en or, police **Barlow Semi Condensed 800** (OFL, déjà dans `docs/mockups/fonts/`). L'écho et les lettres en désordre de « Buzz » sont **simplifiés** pour la gravure (traits trop fins à 0,4 mm de buse) : lettres pivotées gardées, écho supprimé ou réduit à un seul contour. À valider sur un rendu.
- **Taille** : ≈ 110 à 130 mm de large (une ligne) ou ≈ 70 mm (deux lignes), hauteur de lettre ≥ 10 mm, trait ≥ 0,8 mm (deux largeurs de buse). Paramètres.
- **Pas de SVG en tracés dans les dépôts** : le logo n'existe qu'en HTML et CSS (la session `docs(branding): add the Buzz'O'Live logo` proposée le 2026-11-09 n'a pas été faite). Le modèle le construit directement en CadQuery (texte depuis la police convertie en TTF, disque et anneau en géométrie) ; un SVG de référence reste une session à part si on en veut un pour d'autres usages.
- **Couleur** : fabrication par un service (B1). Méthodes possibles :

| Méthode | Imprimante | Rendu | Retenue par défaut |
|---|---|---|---|
| **Incrustation multicolore affleurante** : FDM multicolore PETG (offre « multicolor FDM » de Craftcloud, par exemple) | service | net, durable, 4 couleurs (violet, blanc, rouge, or) | **oui**, défaut |
| **Gravure en creux 0,8 mm + peinture** acrylique au pinceau ou au feutre | tout procédé monochrome (MJF ou SLS PA12 teinté, FDM une couleur) | couleurs fidèles, peinture faite par Olivier | repli si le multicolore est trop cher ou indisponible |
| Plaque logo séparée clipsée dans un logement | service | coque en procédé robuste monochrome, plaque seule en multicolore | option |
| PolyJet couleur | service | toutes les couleurs | **écarté** : fragile, ramollit vers 45-50 °C |

- La face arrière s'imprime **face logo sur le plateau** : la gravure ou l'incrustation tombe dans les premières couches, les plus nettes ; pas de support.

## 5. Contraintes

### 5.1 Thermique

- Carte et rétroéclairage : quelques watts au plus (2 A max à 5 V en pointe). Pas de ventilateur.
- **Aération en cheminée** (B9) : trous **bas** sous le fond (surélevé par les patins, ≥ 5 mm de garde) et dans la bande basse de la face arrière, trous **hauts** dans la bande haute de la face arrière, derrière la carte ; le centre de la face arrière est laissé au logo (§4.1). L'air frais entre en bas, l'air chaud sort en haut.
- **Forme des trous** : fentes de 2 mm de large ou trous ronds Ø 3 mm en nid d'abeille (paramètre), assez petits pour qu'un doigt d'enfant ou un objet n'atteigne pas la carte ; surface ouverte basse ≈ surface haute, ≥ 6 cm² chacune au départ (à ajuster si la carte chauffe à l'essai).
- Fentes **horizontales** sur les parois verticales : elles s'impriment sans support (ponts courts) ; éviter les trous ronds de plus de 5 mm sur une paroi verticale.
- **Aucun trou au-dessus de la carte ni sur le plan du bouton** : un verre renversé ne doit pas couler dessus. Le dessus et la façade restent pleins (sauf la grille du haut-parleur, qui n'est pas au-dessus de la carte).
- Les trous bas restent à distance de la batterie (option) et ne laissent pas voir de câble depuis l'avant.
- Matériau : **PETG recommandé** (tient ≈ 70-80 °C) plutôt que PLA (ramollit vers 55-60 °C, risqué au soleil ou en voiture). Q7.
- Batterie éloignée de la carte et de l'ampli.

### 5.2 Accès

| Élément | Accès |
|---|---|
| USB-C | arrière, sans ouvrir (B6) |
| RST, BOOT | trous d'épingle à l'arrière ou sous le fond, si leur position le permet ; sinon ouverture du fond |
| S1/S0 | réglé au montage, pas d'accès extérieur |
| microSD | aucun |
| Intérieur | fond vissé (inserts M3), sans démonter la façade |

### 5.3 Usage et robustesse

- Stable quand on frappe le bouton : centre de gravité bas (lest), patins.
- Bords arrondis (rayon en paramètre), rien de coupant pour les enfants.
- Pas de pièce collée qu'on ne peut pas remplacer : tout est vissé ou clipsé.

### 5.4 Fabrication par un service

- **Procédé recommandé** : FDM multicolore en **PETG** (tenue en température, robustesse, logo en couleur, §4.1). Repli : MJF ou SLS PA12 teinté (très robuste, une couleur) avec logo gravé et peint.
- **Fichiers à livrer** : **3MF** avec **un corps par couleur** (coque violette, et blanc, rouge, or du logo), plus **STEP** et **STL** par pièce. Le service lit les couleurs dans le 3MF ; à vérifier sur le devis.
- **Devis** : sur plusieurs services (Craftcloud compare des fabricants ; Sculpteo, Xometry, JLC3DP) ; le prix décidera entre multicolore et repli. Olivier commande en ligne à partir des fichiers ; le téléphone suffit peut-être, à vérifier selon le service.
- Pièces **imprimables sans support** autant que possible (face logo sur le plateau, fond à plat) : moins cher et plus net en FDM.
- Jeu d'assemblage en paramètre (0,3 mm par défaut, à ajuster à la tolérance annoncée par le service), parois ≥ 2,4 mm.
- **Une première commande d'essai** (un buzzer) avant les autres : les cotes « à mesurer » auront été vérifiées une fois.

## 6. Exigences sur le modèle (session de code suivante)

- CadQuery, un module de **paramètres** unique (cotes de pièces, « à mesurer » marquées comme telles), un fichier par pièce, une fonction d'assemblage pour vérifier les interférences.
- Exports **3MF** multicorps (couleurs, §5.4), **STL** (impression) et **STEP** (échange), générés par script, non commités (comme les WAV, décision #145).
- Un test Python minimal : le modèle se construit, les pièces tiennent dans le plateau, la zone active reste dégagée.
- **Lancement sans le PC d'Olivier** : le script tourne en cloud ; Olivier n'a qu'à ouvrir les fichiers (visionneuse) et les envoyer au service.

## 7. Mesures à faire à la réception (pied à coulisse)

1. Carte : encombrement avec et sans coque, épaisseur max, position de la zone active, trous de fixation, positions de l'USB-C, des HY2.0, de SPK, BAT, RST, BOOT, S1/S0, version, masse.
2. Haut-parleur : diamètre, profondeur, fixation.
3. Bouton : perçage, épaisseur de panneau, profondeur sous panneau, cosses.
4. Une photo de chaque face de la carte, pour placer les connecteurs.

Olivier peut les relever sans PC (pied à coulisse et photos depuis le téléphone).

## 8. Questions ouvertes

| # | Question | Recommandation / défaut |
|---|---|---|
| Q1 | ~~Imprimante ou service ?~~ | **Tranché** (2026-12-07) : fabrication par une entreprise (B1) ; volume d'impression à confirmer au devis |
| Q2 | Bouton 60 mm d'arcade ou 100 mm champignon ? Référence ? | 60 mm (B4) |
| Q3 | IO19 est-il libre et lisible avec le sélecteur sur MIC&SPK ? | À lire sur le schéma Elecrow ; repli I2C-OUT + extenseur |
| Q4 | Version de la carte reçue (v1.0, v1.1, v1.2) | À relever ; change le sélecteur et le rétroéclairage |
| Q5 | Masse de lest suffisante ? | 250 g, ajusté à l'essai |
| Q6 | USB-C direct ou rallonge à traversée de cloison ? | Rallonge : tolère l'imprécision des mesures |
| Q7 | PETG ou PLA, couleur ? | PETG |
| Q8 | Capacité de la batterie si l'option est prise | Non tranché, logement 103450 réservé |
| Q9 | Le même boîtier pour le CrowPanel Basic actuel ? | Non : Basic sans médias (#144), boîtier pour l'Advance seul |
| Q10 | Multicolore FDM PETG ou monochrome + peinture ? | Multicolore, sauf si le devis est trop cher |
| Q13 | Quel service ? | Comparer sur Craftcloud au moment du devis (prix, délai, livraison en France) |
| Q12 | Logo une ligne ou deux lignes (comme l'écran de démarrage) ? | Une ligne par défaut ; deux lignes possibles, la face arrière étant haute (paramètre) |

## 9. Hors périmètre

Le modèle lui-même (session suivante), la batterie active (gestion d'énergie, jauge), le micro, le module NFC (US-FW-022), une LED dans le bouton, plusieurs buzzers (attendent les deux Advance).

## Sources

- Fiche Elecrow : https://elecrow.com/wiki/CrowPanel_Advance_5.0-HMI_ESP32_AI_Display.html (connecteurs, broches, sélecteur S1/S0, alimentation)
- Craftcloud, procédés multicolores : https://craftcloud3d.com/en/material-guide/material-group/multicolor (FDM multicolore PLA, PETG, ABS ; PolyJet fragile, 45-50 °C)
- openelab : https://openelab.io/products/elecrow-crowpanel-advance-5-hmi-esp32-s3-ai-touch-screen (encombrement, zone active, températures)
- `docs/mockups/mockup.css` et `docs/mockups/start-01-init.html` (logo une ligne et deux lignes, couleurs, police)
- `docs/specs/JALON-images-et-sons.md` (décision #144 : cible Advance, I²S LRCLK 6 / BCLK 5 / DIN 4, microSD exclusive)
