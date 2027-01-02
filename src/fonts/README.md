# Polices de l'écran

Trois tailles d'Oswald Regular (corps 30, 38 et 48 px) au format `lgfx::GFXfont`, 1 bit par pixel, U+0020 à U+00FF (Latin-1) plus `Œ`, `œ`, `–`, `—`, `’`, `“`, `”`, `…` et `€`. `GfxScreen` les utilise : il mesure avec leurs largeurs réelles (`ReadFontMetrics`) et dessine avec la taille que choisit `TextLayout`.

| Fichier | Corps | Cap-height | Bitmaps | `yAdvance` |
|---|---|---|---|---|
| `OswaldRegular30.h` | 30 px | 24 px | 6 244 o | 44 px |
| `OswaldRegular38.h` | 38 px | 31 px | 9 647 o | 56 px |
| `OswaldRegular48.h` | 48 px | 39 px | 15 530 o | 71 px |

Les trois tables de glyphes pèsent 2 796 octets chacune (233 glyphes de 12 octets : 224 de Latin-1, puis `Œ`, `œ`, `–`, `—`, `’`, `“`, `”`, `…`, `€`), plus 42 octets de plages d'encodage (`lgfx::EncodeRange`, 7 plages de 6 octets : Latin-1, U+0152-U+0153, U+2013-U+2014, U+2019, U+201C-U+201D, U+2026, U+20AC).

## Polices VLW lissées (police dessinée, décision #141)

Les mêmes trois tailles en niveaux de gris (8 bits d'alpha), au format VLW de Processing, que `lgfx::LGFX_Device::loadFont(const uint8_t*)` lit. Ce sont les polices que `GfxScreen::UseFont` charge pour tous les écrans de l'env `esp32` ; le GFXfont 1 bit ne sert plus qu'à mesurer (`ReadFontMetrics`) et de repli si `loadFont` échoue.

| Fichier | Tableau | Octets |
|---|---|---|
| `OswaldRegular30Vlw.h` | `OswaldRegular30Vlw` | 72 063 |
| `OswaldRegular38Vlw.h` | `OswaldRegular38Vlw` | 104 869 |
| `OswaldRegular48Vlw.h` | `OswaldRegular48Vlw` | 163 538 |

**233 glyphes** comme le GFXfont (US-FW-008 CA-11) : U+0020-U+00FF, dont les contrôles U+007F-U+009F qui reçoivent le glyphe de `?`, plus `Œ œ – — ’ “ ” … €`. `Ÿ` n'y est pas (le GFXfont ne l'a pas non plus, `GlyphFilter` le remplace par `?`). Tout autre code est dessiné par LovyanGFX comme un cadre vide (vu au rendu sur PC, décision #280).

**Mêmes mesures que le GFXfont** : l'avance de chaque glyphe est celle du GFXfont (même chargement monochrome, `(advance.x + 32) >> 6`) ; l'en-tête reçoit la montée et la descente du GFXfont, ce qui donne à LovyanGFX (`maxAscent + maxDescent`) la même hauteur de ligne et la même ligne de base. `GfxFontMetrics` et `TextLayout` restent donc valables sans lecteur de métriques VLW. Un bitmap lissé qui dépasse l'enveloppe est rogné.

Régénérer (même source et mêmes commandes d'amont que ci-dessous) :

```bash
for s in 30 38 48; do
  python3 scripts/generate-vlw-font.py OswaldFont/fonts/ttf/Oswald-Regular.ttf $s OswaldRegular${s}Vlw src/fonts/OswaldRegular${s}Vlw.h
done
OSWALD_TTF=OswaldFont/fonts/ttf/Oswald-Regular.ttf python3 scripts/test_generate_vlw_font.py   # avances, ligne de base, jeu de glyphes
```

La CI fait de même : elle télécharge la police au commit épinglé de la section « Source », vérifie son SHA-256 et lance ces tests sans en ignorer aucun (décision #176).

## Licence

Oswald est publiée sous SIL Open Font License 1.1 (`OFL.txt`, copie de la licence du dépôt source). Les en-têtes générés sont des œuvres dérivées : la licence et la mention de copyright restent avec eux.

## Source

- Dépôt : `https://github.com/googlefonts/OswaldFont`, commit `89795261ac9eeb9aa8cd99f43982c4e4b0e53261`.
- Fichier : `fonts/ttf/Oswald-Regular.ttf`, SHA-256 `0d9980da817ee71ad9c34bb46950fcf15dd53e928031f39d2e11ae19178ab826`.

## Régénérer

```bash
pip install freetype-py
git clone https://github.com/googlefonts/OswaldFont
git -C OswaldFont checkout 89795261ac9eeb9aa8cd99f43982c4e4b0e53261
for s in 30 38 48; do
  python3 scripts/generate-gfx-font.py OswaldFont/fonts/ttf/Oswald-Regular.ttf $s OswaldRegular$s src/fonts/OswaldRegular$s.h
done
git diff --stat src/fonts   # vide si la version de FreeType rend les mêmes pixels
```

Puis régénérer la copie des largeurs des trois polices, que lisent les tests natifs :

```bash
for s in 30 38 48; do
  python3 scripts/extract-font-advances.py src/fonts/OswaldRegular$s.h OswaldRegular$s test/fixtures/OswaldRegular${s}Advances.h
done
git diff --stat test/fixtures   # vide si les largeurs n'ont pas changé
```

La sortie est déterministe pour une version de FreeType donnée ; les en-têtes actuels ont été générés avec `freetype-py` (FreeType 2.13.2).

## Ce que le script fait, et ne fait pas

- Rendu monochrome (`FT_LOAD_TARGET_MONO`), pas de lissage : à ces tailles, les bords sont crénelés.
- Un code absent de la police (les contrôles 0x7F à 0x9F) reçoit le glyphe de `?`, comme le suppose `ReadFontMetrics` (`lib/rendering/GfxFontMetrics.h`).
- `yAdvance` est la hauteur de ligne native d'Oswald (environ 1,48 em) : l'interligne se règle à l'affichage, pas ici.
- Hors Latin-1, seuls les codes de `EXTRA_CODES` ont un glyphe ; tout autre code est dessiné par LovyanGFX comme un blanc de 7 px avec le GFXfont, comme un cadre vide avec la police VLW. Les textes mis en page par `TextLayout` n'en contiennent plus : `GlyphFilter` les remplace par un `?` avant la mise en page (US-FW-008 CA-10, décision #75) ; ceux que `EllipsizedText` ramène à une largeur (les noms du bandeau du haut et du classement, dessinés sans `TextLayout`) non plus (décision #280).
