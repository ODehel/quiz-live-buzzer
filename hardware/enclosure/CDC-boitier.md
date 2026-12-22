# Cahier des charges du boîtier du buzzer

> **Datation** : cadrage du 2026-12-06, session `docs(specs): frame the buzzer enclosure` (décision #146). Firmware à `main` (`00527df`, PR #199). **Aucune pièce n'est entre les mains d'Olivier** : ni le CrowPanel Advance 5.0, ni le haut-parleur, ni le bouton. Toute cote marquée **« à mesurer »** est inconnue et deviendra un paramètre du modèle, à relever au pied à coulisse à la réception. Rien n'est modélisé ni imprimé.
>
> **Mise à jour du 2026-12-07** (décision #149, session `docs(specs): settle the ergonomic choices of the buzzer enclosure`) : choix d'Olivier faits sur une maquette 3D indicative (three.js, hors dépôt). La forme passe du pupitre à la **borne**, le bouton devient un **interrupteur Ø 22 mm sous une coupole imprimée de 60 mm**. Les cotes de la maquette restent indicatives tant que les pièces ne sont pas mesurées.
>
> **Mise à jour du 2026-12-08** (décision #150, session `docs(specs): settle the enclosure layout and reinforcements`) : la **borne est la seule version retenue**, le pupitre est abandonné. USB-C sur la **paroi gauche**, interrupteur marche/arrêt sur la **paroi droite**, logo arrière avec « Buzz’ » **vibrant** (non simplifié), aération basse sur toute la largeur, renforts de la coque et protection de l'écran (§5.3). Choix faits sur la maquette 3D de la borne (three.js, hors dépôt).
>
> **Mise à jour du 2026-12-22** (décision #249) : les CrowPanel Advance 5.0 sont **reçues** (V1.5), ainsi que les haut-parleurs ; les cotes « à mesurer » ne sont pas encore relevées.

## 1. Objet

Un boîtier par buzzer, **imprimé en 3D**, qui loge la carte, le haut-parleur et le gros bouton rouge, pour jouer **posé sur une table et manipulé en famille** (on frappe le bouton, on touche l'écran en QCM, on se le passe, un verre peut se renverser à côté).

Le modèle est **écrit en code** (CadQuery, Python), versionné dans ce dossier et **paramétré** : chaque cote « à mesurer » est un paramètre nommé, pour qu'une mesure corrige le modèle sans le redessiner.

## 2. Choix retenus (Olivier, 2026-12-06, « go » sur les recommandations)

| # | Sujet | Choix | Écarté |
|---|---|---|---|
| B1 | Fabrication | Impression 3D **commandée à une entreprise** (service en ligne, choix d'Olivier du 2026-12-07) ; procédé recommandé : **FDM multicolore en PETG** (§5.4) | Imprimante personnelle, boîtier du commerce percé, découpe laser |
| B2 | Outil | **CadQuery** (Python) : vrai langage, paramètres typés, export STL et STEP | OpenSCAD (langage limité, pas de STEP), CAO à la souris (non versionnable) |
| B3 | Forme (révisée 2026-12-07, #149 ; seule version le 2026-12-08, #150) | **Borne**, seule version dessinée et maintenue : coupole de frappe **au sommet**, écran **couché à 45° de l'horizontale** sur la face avant, juste en dessous ; on frappe vers le bas, la main ne passe pas devant l'écran ; base lestée. Un **bourrelet arrondi** (Ø 8 mm, 4 mm de saillie) borde le haut de l'écran | Pupitre avec le bouton devant l'écran (la main part vers l'écran, boîtier de 225 mm de profondeur ; **abandonné** le 2026-12-08, plus de maquette ni de variante), écran à ≈ 20° de la verticale (jugé trop droit), visière vive en haut de l'écran (blessante), œillères latérales anti-triche (dangereuses et laides) |
| B4 | Bouton (révisé 2026-12-07, #149) | **Interrupteur champignon Ø 22 mm métal IP65** (fiche §3.3) **sous une coupole de frappe imprimée Ø 60 mm**, démontable par baïonnette, butée amortie, dôme gravé « Buzz’ » (§3.3) | Bouton d'arcade 60 mm (moins robuste), bouton industriel 60 mm à bloc de contact (≈ 40 à 50 mm sous le plan, cotes introuvables), interrupteur 22 mm seul (cible de 30,5 mm trop petite) |
| B5 | Batterie | **Option** : logement et passage du câble prévus, batterie non achetée ; candidate Li-Po protégée 5000 mAh ≈ 10 × 55 × 75 mm (§3.4) ; **interrupteur marche/arrêt** obligatoire si elle est montée (B10) | Batterie obligatoire, aucune place prévue |
| B6 | Accès (révisé 2026-12-08, #150) | **USB-C sur la paroi latérale gauche** (vue du joueur), en bas vers l'arrière (alimentation, flashage) : la face arrière reste au logo et à l'aération ; RST et BOOT par trous d'épingle ; S1/S0 réglé une fois au montage | USB-C sur la face arrière en coin bas (choix de #146, abandonné le 2026-12-08), façade démontable pour flasher |
| B7 | Dépôt | `quiz-live-buzzer`, dossier `hardware/enclosure/` | Dépôt dédié |
| B8 | Logo (demande d'Olivier, 2026-12-07 ; précisé 2026-12-08, #150) | **Logo Buzz'O'Live en relief sur la face arrière**, **centré sur sa plaque** : **gravé en creux** (rainures, ≈ 1 mm), fond de gravure en couleur, visible des autres joueurs ; **le logo du projet tel quel**, « Buzz’ » vibrant compris (§4.1) | Face avant côté joueur (précision d'Olivier du 2026-12-07), logo seulement peint à plat (refusé par Olivier), logo imprimé et collé, logo absent, logo simplifié sans la vibration (refusé le 2026-12-08) |
| B9 | Ventilation (demande d'Olivier, 2026-12-07) | **Trous d'aération** dessinés dans le modèle, en cheminée (§5.1) | Boîtier fermé, aération percée après coup |
| B10 | Marche/arrêt (2026-12-07, #149 ; déplacé 2026-12-08, #150) | **Interrupteur à bascule encastré sur la paroi latérale droite** (vue du joueur), en bas vers l'arrière, qui coupe la batterie de la carte : accessible sans retourner le buzzer, loin de la main qui frappe | Pas d'interrupteur (la batterie se vide dans la boîte), interrupteur sous le fond (choix de #149, abandonné le 2026-12-08 : il faut retourner le buzzer) |
| B11 | Son (2026-12-07, #149) | **Un seul haut-parleur, mono, sur une paroi latérale** (gauche), face vers l'extérieur, grille percée sur ce seul côté (asymétrie assumée) | Haut-parleur tourné vers la table (son étouffé), deux haut-parleurs ou stéréo (inaudible à 12 cm d'écart, carte mono, charge de 4 Ω sur l'ampli non garantie), grille miroir décorative |
| B12 | Renforts (2026-12-08, #150) | **Coque** : parois 3 mm, 4 périmètres, remplissage ≥ 40 %, angles arrondis ; **baïonnette** : ergots Ø 5 mm ; **écran** : en retrait de 2 mm derrière un cadre de la lunette, verre trempé 0,3 mm, joint mousse, carte tenue par le circuit (§5.3) | Parois de 2,4 mm (minimum du §5.4, jugé trop juste pour un buzzer frappé et manipulé), ergots Ø 3 mm (trop fragiles), dalle à fleur de la lunette sans protection |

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
| Version de la carte | **V1.5** (boîtier d'origine modifié en v1.2) | reçue le 2026-12-22 (Q4) |
| Masse | — | **à peser** |

### 3.2 Haut-parleur

8 Ω, 3 W, connecteur **JST-PH2.0 2 broches**, câble de 42 cm (lot Amazon). Il se branche tel quel sur `SPK`.

- **Position** (B11) : sur la **paroi gauche**, face vers l'extérieur, derrière une grille percée dans la paroi (19 trous Ø 3,2 mm dans la maquette) ; **jamais tourné vers le bas** : la table étouffe le son et résonne. Dans la borne, il se loge à l'arrière, sous le dessus, sans toucher la carte.

- Diamètre, profondeur, fixation (oreilles, trous ou collage) : **à mesurer**.
- La puissance réelle de l'ampli n'est pas publiée : le volume est une constante du firmware (décision #144, D5).

### 3.3 Gros bouton rouge : interrupteur Ø 22 mm et coupole de 60 mm

Choix d'Olivier (2026-12-07, #149) : l'interrupteur reste un composant du commerce robuste, une **coupole imprimée** de 60 mm l'enfonce.

**Interrupteur** (fiche du produit acheté, lot de 2 sur Amazon) :

| Donnée | Valeur | Statut |
|---|---|---|
| Type | poussoir champignon momentané, 1NO, métal chromé, tête rouge | fiche |
| Tête | Ø 30,5 mm | fiche |
| Hauteur totale | 35,5 mm, dont filetage 11 mm et bornes 6,5 mm | fiche |
| Perçage | Ø 22 mm recommandé | fiche |
| Électrique | 250 V 3 A, bornes à vis, fil Ø 2 mm max | fiche |
| Étanchéité, durée de vie | IP65, 500 000 cycles mécaniques, 10 000 électriques | fiche |
| Course de la tête, épaisseur de panneau admise | non données | **à mesurer** |

**Coupole de frappe** (dessinée dans le modèle, imprimée par le service) :

- **Ø 60 mm**, PETG, rouge ; **dôme gravé du mot « Buzz’ »** du logo (creux ≈ 0,8 mm, fond blanc, lisible depuis le joueur).
- Coulisse sur une **jupe guide** solidaire du dessus (jeu ≈ 0,4 mm, recouvrement ≥ 15 mm pour ne pas se coincer en frappe décentrée), course ≈ 3 mm, rappelée par un **ressort de compression** (≈ Ø 40 mm ext., longueur libre ≈ 30 mm, force à choisir à l'essai).
- Un **poussoir** interne appuie sur la tête de l'interrupteur ; la **butée** (anneau sur la jupe) encaisse les coups, jamais l'interrupteur.
- **Butée amortie** : joint torique ≈ Ø 57 × 2 mm (EPDM ou silicone) sur l'anneau : coup plus doux, moins de bruit, moins d'usure.
- **Démontable** : baïonnette à quart de tour, 3 ergots **Ø 5 mm** à 120° sur la jupe (§5.3), rainures en L dans la coupole ; les ergots servent aussi de butée haute. Coupole remplaçable sans ouvrir le boîtier.
- Douille ou tige métallique si le PETG s'use sur le PETG (à juger à l'essai).
- Course, force, bruit, coincement et tenue de la baïonnette aux coups : **à valider sur prototype** (Q14, Q16).

- **Câblage** : sur le Basic, le bouton est sur IO38. **L'Advance n'expose aucun GPIO libre de ce genre** : seulement des connecteurs. **Choix d'Olivier du 2026-12-09 : IO44**, RX de l'UART0, par la prise **UART0-IN (XH2.54-4P)** : microrupteur COM vers GND, NO vers IO44, tirage interne. Le port série du firmware ne reçoit plus rien (il ne reçoit rien aujourd'hui), il continue d'émettre sur IO43. **IO19 est écarté** : le haut-parleur exige le sélecteur S1/S0 sur MIC&SPK, position où IO19/IO20 vont au micro, et UART1-OUT n'est relié qu'en position « module sans fil » (wiki Elecrow). Repli : un extenseur d'E/S (PCF8574) sur I2C-OUT (IO15/IO16, le bus du tactile). **Ordre des broches**, lu sur le PCB (Eagle V1.5, identique au V1.3 en composants et liaisons), dos de la carte vers soi, texte à l'endroit, de gauche à droite : **GND, 5V_IN, IO43-TX0, IO44-RX0**. Le microrupteur va sur les deux broches extrêmes, rien sur 5V_IN ni IO43-TX0. **Constaté** le 2026-12-22 (Q3) : lu avec l'USB branché.
- Conséquence firmware : la broche du bouton est une **constante par carte** (`ButtonPins` de `lib/input/ButtonPin.h` : IO38 Basic, IO44 Advance), décision #201.
- Câble : un câble XH2.54-4P vers le microrupteur, à fabriquer ou acheter.

### 3.4 Autres pièces

| Pièce | Rôle | Cote |
|---|---|---|
| Câble USB-C, ou **rallonge USB-C à traversée de cloison** | alimentation et flashage | Q6 : la rallonge évite d'aligner le port de la carte au dixième près |
| Lest | stabilité quand on frappe le bouton | ≈ 200 à 300 g (paramètre), billes ou rondelles d'acier dans un logement du fond |
| Inserts thermo-insérés M3 + vis M3 | fermeture, fixation de la carte | longueurs à fixer au modèle |
| Patins silicone | antidérapant | Ø 10 à 12 mm, 4 pièces ; hauteur ≥ 5 mm pour l'aération du fond |
| Filaments | coque violette (proche `#5228d4`), et blanc, rouge, or si incrustation | selon Q10 |
| Peinture acrylique (option) | remplissage de la gravure | blanc, rouge, or |
| Batterie Li-Po 1S (option) | jeu sans fil | candidate : 3,7 V 5000 mAh protégée, JST-PH 2 mm, ≈ 10 × 55 × 75 mm (Soldered 5000 mAh ; format 105080 ≈ 10 × 50 × 80 équivalent), à plat au fond ; la carte demande PH2.0-2P, 3,7-4,2 V (forum Elecrow) ; **polarité du PH2.0 à vérifier** avant tout branchement ; autonomie non estimée (Q8) |
| Interrupteur marche/arrêt (B10) | couper la batterie | à bascule encastré, gabarit ≈ 19 × 13 mm, référence à choisir ; l'Advance en a-t-il déjà un ? (Q15) |
| Ressort, joint torique (§3.3) | rappel et amorti de la coupole | à choisir à l'essai |

## 4. Plan d'implantation

Vue de côté de la **borne** (avant = joueur à gauche, révisée le 2026-12-07, #149) :

```
                      ( coupole Ø 60 )
              ○ bourrelet ┌──────────┐
             ╱ écran 45°  │ interr.  │ ← dessus plein
            ╱   carte     │ [HP]→flanc│
   ┌───────╱              │          │ ← face arrière : logo, aération, USB-C
   │ rebord   [lest] [batterie]      │
   └─────────────────────────────────┘
     ▓ patins ▓
```

Vue de dessus (avant = joueur en bas) :

```
            arrière : logo, aération
        ┌──────────────────────────┐
 [USB-C]│ [HP]     ( coupole )     │[marche/arrêt]
 paroi  │                          │ paroi droite
 gauche │         écran 45°        │
        └──────────────────────────┘
                 joueur
```

- **Façade inclinée à 45°** : porte la carte par l'arrière, la lunette maintient le **cadre** de la dalle, jamais la zone tactile. Épaisseur de lunette au-dessus de la dalle **≤ 2 mm** pour que les zones A-D de QCM restent touchables jusqu'au bord. Un **cadre en saillie** de 2 mm entoure l'ouverture : l'écran est en retrait (§5.3). Un petit rebord avant (≈ 10 mm) laisse le bas de l'écran à portée de doigt.
- **Dessus** : porte la coupole (§3.3), centrée sur la largeur, derrière le haut de l'écran ; épaisseur ≥ 4 mm avec nervures, il encaisse les coups. Un **bourrelet arrondi** sépare le haut de l'écran de la coupole : aucune arête vive sous la main.
- **Haut-parleur** : sur la paroi gauche (B11), **chambre arrière fermée**, loin du lest et sans toucher la carte.
- **Lest et batterie** : à plat au fond, sous l'écran ; centre de gravité bas, la coupole en hauteur rend le basculement possible si l'on frappe vers l'arrière (Q14).
- **Câbles** : le câble de 42 cm du haut-parleur est trop long : un serre-câble ou une gorge le range.
- **Paroi gauche** : grille du haut-parleur (B11) et **USB-C** en bas vers l'arrière (B6) : découpe ≈ 12 × 7 mm, ≈ 25 mm de l'arrière et ≈ 14 mm du sol dans la maquette ; **position à mesurer** (elle dépend du port de la carte ou de la rallonge, Q6).
- **Paroi droite** : **interrupteur marche/arrêt** (B10) en bas vers l'arrière : découpe ≈ 19 × 13 mm, ≈ 20 mm de l'arrière et ≈ 30 mm du sol dans la maquette ; **référence et position à mesurer** (Q15).
- **Face arrière** (tournée vers les autres joueurs) : porte le **logo au centre** (§4.1), une grille d'aération haute au-dessus et une grille basse en dessous, **sur toute la largeur toutes les deux** ; plus aucun connecteur. Hauteur ≈ 87 mm : 3 rangées de fentes en haut et en bas.
- **Encombrement de la maquette** : ≈ 160 (L) × 155 (P) × 87 (H) mm sans la coupole (+ ≈ 37 mm de coupole), indicatif. Pièces : corps, fond vissé, coupole, jupe, à confirmer au devis du service (§5.4).

### 4.1 Logo gravé sur la face arrière

Choix d'Olivier (2026-12-07) : le logo est sur la **face arrière**, **visible des autres joueurs** autour de la table, **en relief** : gravé en creux (rainures de ≈ 1 mm), le fond de gravure en couleur, pas seulement peint à plat (#149). La face arrière (≈ 87 × 160 mm dans la borne) ne le partage plus qu'avec l'aération (USB-C sur la paroi gauche depuis #150) :

```
 ┌──────────────────────────────┐
 │  ═══  ═══  ═══  ═══  ═══     │ ← aération haute (fentes), toute la largeur
 │                              │
 │        Buzz’ ● ’Live         │ ← logo, centré sur la plaque
 │                              │
 │  ═══  ═══  ═══  ═══  ═══     │ ← aération basse, toute la largeur
 └──────────────────────────────┘
```

- Aucun trou ne traverse le logo ; marge ≥ 8 mm entre le logo et les fentes.

- **Logo** : la version **une ligne** des maquettes (`docs/mockups/mockup.css`, `.brand`, variante `.brand.box` en Barlow ; à l'écran le logo est en Oswald, décision #238) : « Buzz’ » en blanc, le **O = disque rouge cerclé de blanc** (le bouton), « ’Live » en or, police **Barlow Semi Condensed 800** (OFL, déjà dans `docs/mockups/fonts/`). **« Buzz’ » vibre comme dans `mockup.css`** (choix d'Olivier du 2026-12-08, #150) : lettres décalées et pivotées, écho gardé, gravé moins profond que les lettres (à mi-profondeur dans la maquette). Le logo n'est plus simplifié. **Risque** : les traits de l'écho peuvent descendre sous 0,8 mm (deux largeurs de buse de 0,4 mm) ; à vérifier sur le rendu du modèle et au devis (le service peut proposer une buse plus fine). Repli si le trait ne tient pas : écho épaissi, pas supprimé.
- **Centrage** : le logo est centré sur la plaque arrière, horizontalement et verticalement ; le centrage vertical se fait sur l'encre des lettres (haut des capitales au bas des lettres), pas sur la ligne de base.
- **Taille** : ≈ 120 mm de large dans une plaque de 130 × 30 mm (une ligne, maquette) ou ≈ 70 mm (deux lignes), hauteur de lettre ≥ 10 mm, trait ≥ 0,8 mm (deux largeurs de buse). Paramètres.
- **Pas de SVG en tracés dans les dépôts** : le logo n'existe qu'en HTML et CSS (la session `docs(branding): add the Buzz'O'Live logo` proposée le 2026-11-09 n'a pas été faite). Le modèle le construit directement en CadQuery (texte depuis la police convertie en TTF, disque et anneau en géométrie) ; un SVG de référence reste une session à part si on en veut un pour d'autres usages.
- **Couleur** : fabrication par un service (B1). Méthodes possibles :

| Méthode | Procédé | Rendu | Retenue par défaut |
|---|---|---|---|
| **Incrustation multicolore au fond de la gravure** (logo en creux, couleur au fond) : FDM multicolore PETG (offre « multicolor FDM » de Craftcloud, par exemple) | service | net, durable, 4 couleurs (violet, blanc, rouge, or) | **oui**, défaut |
| **Gravure en creux 0,8 mm + peinture** acrylique au pinceau ou au feutre | tout procédé monochrome (MJF ou SLS PA12 teinté, FDM une couleur) | couleurs fidèles, peinture faite par Olivier | repli si le multicolore est trop cher ou indisponible |
| Plaque logo séparée clipsée dans un logement | service | coque en procédé robuste monochrome, plaque seule en multicolore | option |
| PolyJet couleur | service | toutes les couleurs | **écarté** : fragile, ramollit vers 45-50 °C |

- La face arrière s'imprime **face logo sur le plateau** : la gravure ou l'incrustation tombe dans les premières couches, les plus nettes ; pas de support.

## 5. Contraintes

### 5.1 Thermique

- Carte et rétroéclairage : quelques watts au plus (2 A max à 5 V en pointe). Pas de ventilateur.
- **Aération en cheminée** (B9) : trous **bas** sous le fond (surélevé par les patins, ≥ 5 mm de garde) et dans la bande basse de la face arrière, trous **hauts** dans la bande haute de la face arrière, derrière la carte ; le centre de la face arrière est laissé au logo (§4.1). L'air frais entre en bas, l'air chaud sort en haut.
- **Grilles de la face arrière** (#150) : la basse a **la même largeur que la haute**, toute la largeur utile de la face ; dans la maquette, chacune fait 3 rangées × 5 fentes de 2 × 24 mm, soit ≈ 7,2 cm².
- **Forme des trous** : fentes de 2 mm de large ou trous ronds Ø 3 mm en nid d'abeille (paramètre), assez petits pour qu'un doigt d'enfant ou un objet n'atteigne pas la carte ; surface ouverte basse ≈ surface haute, ≥ 6 cm² chacune au départ (à ajuster si la carte chauffe à l'essai).
- Fentes **horizontales** sur les parois verticales : elles s'impriment sans support (ponts courts) ; éviter les trous ronds de plus de 5 mm sur une paroi verticale.
- **Aucun trou au-dessus de la carte ni sur le dessus qui porte la coupole** : un verre renversé ne doit pas couler dessus. Le dessus et la façade restent pleins (sauf la grille du haut-parleur, qui n'est pas au-dessus de la carte).
- Les trous bas restent à distance de la batterie (option) et ne laissent pas voir de câble depuis l'avant.
- Matériau : **PETG recommandé** (tient ≈ 70-80 °C) plutôt que PLA (ramollit vers 55-60 °C, risqué au soleil ou en voiture). Q7.
- Batterie éloignée de la carte et de l'ampli.

### 5.2 Accès

| Élément | Accès |
|---|---|
| USB-C | paroi gauche, sans ouvrir (B6) |
| RST, BOOT | trous d'épingle à l'arrière ou sous le fond, si leur position le permet ; sinon ouverture du fond |
| S1/S0 | réglé au montage, pas d'accès extérieur |
| microSD | aucun |
| Intérieur | fond vissé (inserts M3), sans démonter la façade |
| Marche/arrêt | interrupteur à bascule sur la paroi droite (B10) |
| Coupole | quart de tour, sans outil (§3.3) |

### 5.3 Usage et robustesse

- Stable quand on frappe la coupole : centre de gravité bas (lest), patins ; masse totale visée ≈ 600 g, à vérifier à l'essai.
- Bords arrondis (rayon en paramètre), rien de coupant pour les enfants.

**Renforts de la coque** (B12, #150) : un buzzer se frappe, se passe de main en main et tombe de la table.

| Élément | Exigence | Pourquoi |
|---|---|---|
| Parois | **3 mm** d'épaisseur (au lieu du minimum de 2,4 mm du §5.4) | une paroi frappée de côté ou tombée ne se fend pas |
| Impression | **4 périmètres**, **remplissage ≥ 40 %**, à demander au service sur le devis | en FDM, une pièce casse entre deux couches ; des périmètres pleins tiennent la paroi |
| Angles | extérieurs **arrondis** (R ≥ 5 mm dans la maquette, paramètre), congés à l'intérieur | une chute sur un coin ne casse pas d'arête, rien de coupant |
| Baïonnette | ergots **Ø 5 mm** (§3.3) | Ø 3 mm jugé trop fragile pour encaisser les coups et le quart de tour |
| Dessus | ≥ 4 mm, nervuré dessous (§4) | il porte la coupole et encaisse les frappes |

**Protection de l'écran** (B12, #150) :

- **Écran en retrait de 2 mm** : un cadre de la lunette dépasse de 2 mm autour de l'ouverture (≈ 3 mm de large dans la maquette) ; un objet posé à plat ou un coin de table ne touche pas la vitre.
- **Verre trempé de 0,3 mm** collé sur la dalle : le tactile capacitif fonctionne à travers ; il encaisse rayures et coups, et se remplace. Dimensions ≈ 110 × 67 mm, **référence à trouver** (5 pouces exacte ou à découper).
- **Joint mousse** (EPDM ou néoprène adhésif, ≈ 1 mm, cadre de ≈ 5 mm) entre la lunette et le bord de la dalle : les chocs de la coupole ne passent pas dans la vitre, et il arrête les éclaboussures. La carte recule de l'épaisseur du joint : à reporter au modèle.
- **La carte est tenue par son circuit** (vis ou pattes sur les trous de fixation), **jamais en serrant la vitre** contre la lunette. Trous de fixation **à mesurer** (§3.1).
- Le retrait ajoute une marche de 2 mm au bord de l'ouverture : l'accès du doigt aux zones A-D jusqu'au bord est à juger sur le prototype (Q14).
- Pas de pièce collée qu'on ne peut pas remplacer : tout est vissé ou clipsé.

### 5.4 Fabrication par un service

- **Procédé recommandé** : FDM multicolore en **PETG** (tenue en température, robustesse, logo en couleur, §4.1). Repli : MJF ou SLS PA12 teinté (très robuste, une couleur) avec logo gravé et peint.
- **Fichiers à livrer** : **3MF** avec **un corps par couleur** (coque violette, et blanc, rouge, or du logo), plus **STEP** et **STL** par pièce. Le service lit les couleurs dans le 3MF ; à vérifier sur le devis.
- **Devis** : sur plusieurs services (Craftcloud compare des fabricants ; Sculpteo, Xometry, JLC3DP) ; le prix décidera entre multicolore et repli. Olivier commande en ligne à partir des fichiers ; le téléphone suffit peut-être, à vérifier selon le service.
- Pièces **imprimables sans support** autant que possible (face logo sur le plateau, fond à plat, coupole dôme en haut) : moins cher et plus net en FDM.
- **Un prototype grossier de la borne** (PLA, sans finitions, écran posé dedans) avant la commande d'essai, pour juger Q14 et Q16 à la main.
- Jeu d'assemblage en paramètre (0,3 mm par défaut, à ajuster à la tolérance annoncée par le service), parois de 3 mm (§5.3 ; 2,4 mm est le minimum absolu), 4 périmètres et remplissage ≥ 40 % précisés à la commande.
- **Une première commande d'essai** (un buzzer) avant les autres : les cotes « à mesurer » auront été vérifiées une fois.

## 6. Exigences sur le modèle (session de code suivante)

- CadQuery, un module de **paramètres** unique (cotes de pièces, « à mesurer » marquées comme telles), un fichier par pièce, une fonction d'assemblage pour vérifier les interférences.
- Exports **3MF** multicorps (couleurs, §5.4), **STL** (impression) et **STEP** (échange), générés par script, non commités (comme les WAV, décision #145).
- Un test Python minimal : le modèle se construit, les pièces tiennent dans le plateau, la zone active reste dégagée.
- **Lancement sans le PC d'Olivier** : le script tourne en cloud ; Olivier n'a qu'à ouvrir les fichiers (visionneuse) et les envoyer au service.

## 7. Mesures à faire à la réception (pied à coulisse)

1. Carte : encombrement avec et sans coque, épaisseur max, position de la zone active, trous de fixation, positions de l'USB-C, des HY2.0, de SPK, BAT, RST, BOOT, S1/S0, version, masse.
2. Haut-parleur : diamètre, profondeur, fixation.
3. Interrupteur Ø 22 mm : course de la tête, épaisseur de panneau admise (filetage de 11 mm), cosses (§3.3).
4. Interrupteur marche/arrêt de la carte, s'il existe (Q15).
5. Une photo de chaque face de la carte, pour placer les connecteurs.
6. Rallonge USB-C à traversée de cloison et interrupteur marche/arrêt une fois choisis : gabarit de découpe et profondeur derrière la paroi (positions sur les parois gauche et droite, §4).
7. Verre trempé : épaisseur réelle et dimensions, pour la profondeur du retrait.

Olivier peut les relever sans PC (pied à coulisse et photos depuis le téléphone).

## 8. Questions ouvertes

| # | Question | Recommandation / défaut |
|---|---|---|
| Q1 | ~~Imprimante ou service ?~~ | **Tranché** (2026-12-07) : fabrication par une entreprise (B1) ; volume d'impression à confirmer au devis |
| Q2 | ~~Bouton 60 mm d'arcade ou 100 mm champignon ?~~ | **Tranché** (2026-12-07, #149) : interrupteur Ø 22 mm + coupole imprimée Ø 60 mm (B4, §3.3) |
| Q3 | IO44 (RX de l'UART0, prise UART0-IN) est-il lisible avec l'USB branché, et dans quel ordre sont les broches de la prise ? | **IO44 retenu** (2026-12-09, #201). **Ordre lu sur le PCB** (2026-12-22, #249) : GND, 5V_IN, IO43-TX0, IO44-RX0, de gauche à droite, dos vers soi. **USB branché : lu, constaté au smoke du 2026-12-22** (un appui, un `buzz`) : la sortie TXD du CH340K, reliée à cette ligne, est un « weak high » (75 kΩ, diode intégrée, d'après la fiche WCH) ; la broche de la prise est tirée au VIN (4,7 kΩ) derrière un convertisseur de niveau (BSS138), IO44 au 3,3 V (4,7 kΩ) : un contact vers la masse la tire au niveau bas. Repli PCF8574 sans objet |
| Q4 | ~~Version de la carte reçue (v1.0, v1.1, v1.2)~~ | **V1.5**, déduite du marquage (reçue le 2026-12-22, SKU DIS02050A-1, modèle AP066), câblée comme la V1.3 d'après les schémas d'Elecrow |
| Q5 | Masse de lest suffisante ? | 250 g, ajusté à l'essai |
| Q6 | USB-C direct ou rallonge à traversée de cloison ? | Rallonge : tolère l'imprécision des mesures |
| Q7 | PETG ou PLA, couleur ? | PETG |
| Q8 | Capacité de la batterie si l'option est prise | Candidate 5000 mAh (§3.4) ; autonomie à estimer quand la consommation de la carte sera mesurée |
| Q9 | Le même boîtier pour le CrowPanel Basic actuel ? | Non : Basic sans médias (#144), boîtier pour l'Advance seul |
| Q10 | Multicolore FDM PETG ou monochrome + peinture ? | Multicolore, sauf si le devis est trop cher |
| Q13 | Quel service ? | Comparer sur Craftcloud au moment du devis (prix, délai, livraison en France) |
| Q12 | Logo une ligne ou deux lignes (comme l'écran de démarrage) ? | Une ligne par défaut (la face arrière de la borne est plus basse) |
| Q14 | La borne se joue-t-elle bien : le poignet masque-t-il le haut de l'écran, bascule-t-elle à la frappe, les zones A-D sont-elles faciles d'accès malgré le retrait de 2 mm (§5.3) ? | Prototype grossier en PLA, écran posé dedans, cinq minutes de jeu |
| Q15 | L'Advance a-t-il déjà un interrupteur d'alimentation ? | À vérifier à la réception ; sinon B10 |
| Q16 | La baïonnette tient-elle aux coups sans se dévisser ? | À l'essai ; sinon cran de verrouillage |
| Q17 | Les traits fins de l'écho de « Buzz’ » tiennent-ils à l'impression ? | Vérifier l'épaisseur minimale sur le rendu du modèle et au devis ; sinon écho épaissi (§4.1) |

## 9. Hors périmètre

Le modèle lui-même (session suivante), la batterie active (gestion d'énergie, jauge), le micro, le module NFC (US-FW-022), une LED dans le bouton, plusieurs buzzers (attendent les deux Advance). **Écartés par Olivier le 2026-12-07** : tout dispositif anti-triche (œillères, ordre des réponses mélangé : « c'est un jeu »), la stéréo et un second haut-parleur, une coupole à la couleur de chaque joueur, des creux de préhension, un bandeau souple en TPU (non retenus pour l'instant). **Abandonné le 2026-12-08** : la forme pupitre (#150).

## Sources

- Fiche de l'interrupteur Ø 22 mm : capture de la page Amazon fournie par Olivier le 2026-12-07 (cotes du §3.3)
- Forum Elecrow, batterie des CrowPanel : https://forum.elecrow.com/discussion/26211/which-kind-of-battery-i-should-use-for-crowpanel-basic-and-advance-series-devices (PH2.0-2P, 3,7-4,2 V)
- Soldered, Li-ion 5000 mAh : https://soldered.com/product/li-ion-battery-5000mah-3-7v/ (10 × 55 × 75 mm, JST-PH 2 mm, protection)
- Fiche Elecrow : https://elecrow.com/wiki/CrowPanel_Advance_5.0-HMI_ESP32_AI_Display.html (connecteurs, broches, sélecteur S1/S0, alimentation)
- Craftcloud, procédés multicolores : https://craftcloud3d.com/en/material-guide/material-group/multicolor (FDM multicolore PLA, PETG, ABS ; PolyJet fragile, 45-50 °C)
- openelab : https://openelab.io/products/elecrow-crowpanel-advance-5-hmi-esp32-s3-ai-touch-screen (encombrement, zone active, températures)
- `docs/mockups/mockup.css` et `docs/mockups/start-01-init.html` (logo une ligne et deux lignes, couleurs, police)
- `docs/specs/JALON-images-et-sons.md` (décision #144 : cible Advance, I²S LRCLK 6 / BCLK 5 / DIN 4, microSD exclusive)
