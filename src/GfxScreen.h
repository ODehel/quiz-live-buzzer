#ifndef GFX_SCREEN_H
#define GFX_SCREEN_H

#include "GfxFontMetrics.h"
#include "Overloaded.h"
#include "PodiumLayout.h"
#include "ProportionalTextMeasurer.h"
#include "Screen.h"
#include "ScreenModel.h"
#include "StatusBannerText.h"
#include "TextLayout.h"
#include "TopBarName.h"
#include "ZoneGrid.h"
#include "ZoneStyle.h"
#include "fonts/OswaldRegular30.h"
#include "fonts/OswaldRegular38.h"
#include "fonts/OswaldRegular48.h"
#include <cmath>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include <LovyanGFX.hpp>

class GfxScreen : public Screen
{
private:
    static const int margin = 10;            // px laissés libres sur chaque bord de la dalle ou de la zone
    static const size_t zoneCount = 4;       // zones A à D
    static const int topBarHeight = TopBar::Height; // hauteur du bandeau du haut, trait de séparation compris (60 px, partagée avec les zones tactiles)

    // Couleurs en RVB 888 (`uint32_t`) : LovyanGFX lit un `int` (comme `TFT_WHITE`) en RVB 565. Rouge, rose et gris sont des valeurs de maquette
    // (`mockup.css`), hors du monochrome des autres écrans (US-FW-015), jamais vues sur la dalle.
    static constexpr uint32_t colorWhite = 0xFFFFFF;
    static constexpr uint32_t colorBlack = 0x000000;
    static constexpr uint32_t colorDimmed = 0x666666; // le blanc à 40 %, pour le dernier écran atténué
    static constexpr uint32_t colorRed = 0xE8174F;    // `--wrong` : le bandeau de coupure
    static constexpr uint32_t colorPink = 0xFF8FA6;   // `--wrong-soft` : les icônes

    // L'écran de coupure (US-FW-015 CA-11) : le bandeau rouge de 60 px à y 60, à la place de l'en-tête ; le dernier écran atténué dessous.
    static const int lostBannerHeight = HeaderBand::Height;
    static const int attemptDotDiameter = 16;
    static const int attemptDotGap = 8;
    static const int attemptLabelGap = 12;   // entre « Tentative N/3 » et les points
    static const int attemptDotOutline = 2;  // épaisseur du contour d'un point non plein

    // « Hors jeu » (US-FW-015 CA-12) : une pile centrée de 362 px, dont les mesures viennent de la spec.
    static const int ringDiameter = 128;     // anneau : diamètre extérieur, trait de ringStroke
    static const int ringStroke = 9;
    static const int stackGap = 24;          // écart entre l'anneau, le titre et les deux lignes
    static const int titleBoxHeight = 62;    // boîte d'encre du titre en 48 px
    static const int lineBoxHeight = 50;     // boîte d'encre d'une ligne en 38 px
    static const int outOfGameStackHeight = ringDiameter + stackGap + titleBoxHeight + stackGap + lineBoxHeight + stackGap + lineBoxHeight;

    // Le cadenas de « Connexion refusée » (US-FW-015 CA-13), lu dans `fail-03-refused.html` (viewBox 36, échelle 128/36) : un corps plein de 46 × 34 px
    // aux coins arrondis (rayon 8 px) et, au-dessus, un arceau en arc (jambes de 27 px d'entraxe, demi-cercle de rayon 13,5 px, trait de 8 px, bouts ronds).
    // Les positions sont relatives au centre de l'anneau.
    static const int padlockBodyWidth = 46;
    static const int padlockBodyHeight = 34;
    static const int padlockBodyTop = -5;       // bord haut du corps, sous le centre de l'anneau : 16,5 − 18 en unités de la maquette
    static const int padlockBodyRadius = 8;
    static const int padlockShackleStroke = 8;
    static constexpr float padlockShackleLegX = 13.5f;  // axe de chaque jambe, de part et d'autre du centre
    static constexpr float padlockShackleCenterY = -14.2f; // centre du demi-cercle de l'arceau

    // Le podium (US-FW-018 CA-9) : l'en-tête de 60 px sous le bandeau du haut, les colonnes de `PodiumLayout` sur la ligne y 380. Le rayon des coins hauts des marches,
    // la taille du rang (38 px : la boîte d'encre de 50 px tient dans la plus basse marche, 60 px) et la forme de la couronne sont des choix de session : la spec ne les donne pas.
    // Le pied de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1, CA-15) : un disque blanc plein de 60 px, puis le libellé en 38 px, le groupe centré dans les 80 px du pied.
    // L'écart entre le disque et le libellé (24 px, la maquette `speed-01-open.html`) est un choix de session : la spec ne le donne pas.
    static const int openingDiscDiameter = 60;
    static const int openingDiscLabelGap = 24;
    static const int labelFontSize = 1; // Oswald 38 px, la taille des pieds (372 px pour « Appuie sur le bouton rouge », 293 px pour « Réponds à voix haute »)

    // Le bandeau d'état de la rapidité (US-FW-012 CA-8, CA-9, CA-15 ; décision #115) : un cadre blanc de 800 × 60 px, texte centré en 30 px sur une ligne, puis le titre retenu dans la même zone
    // que l'écran d'ouverture et, pour « À toi ! », le pied « Réponds à voix haute » en 38 px, centré seul, sans disque. L'épaisseur du trait (1 px, comme le trait sous l'en-tête de l'écran
    // d'ouverture et celui du bandeau du haut) et le retrait du cadre (`ZoneGrid::FrameInset`, le même que celui des zones de US-FW-011 : une seule constante) sont des choix de session : la spec ne les donne pas.
    static const int statusBannerFontSize = 2;   // Oswald 30 px, la taille mesurée par la spec (« À toi ! » : 64 px, « a buzzé » : 85 px avec son espace)

    static const int podiumHeaderHeight = HeaderBand::Height;
    static const int podiumNameFontSize = 2; // Oswald 30 px, la taille mesurée par `PodiumLayout` (comme `barFontSize`)
    static const int podiumRankFontSize = 1;
    static const int stepCornerRadius = 12;
    static const int crownWidth = 32;

    lgfx::LGFX_Device &lcd;
    const lgfx::GFXfont *fonts[3]; // de la plus grande taille (0) à la plus petite
    ProportionalTextMeasurer measurer;
    PodiumLayout podiumLayout;

public:
    GfxScreen(lgfx::LGFX_Device &lcd)
        : lcd(lcd),
          fonts{&OswaldRegular48, &OswaldRegular38, &OswaldRegular30},
          measurer({ReadFontMetrics(OswaldRegular48, QuizLineSpacingPercent),
                    ReadFontMetrics(OswaldRegular38, QuizLineSpacingPercent),
                    ReadFontMetrics(OswaldRegular30, QuizLineSpacingPercent)}),
          podiumLayout(measurer, podiumNameFontSize)
    {
    }

    // Un type d'écran, un dessin : le modèle dit quoi montrer, les méthodes privées savent comment.
    // Le bandeau du haut est dessiné au-dessus de chaque modèle d'écran quand il est visible (US-FW-009 CA-7) ; le contenu occupe la dalle moins 60 px.
    // `GfxScreen` ne retient aucun écran : les propositions et la zone choisie arrivent dans le modèle (`RetainingScreen`).
    void Display(const TopBar &topBar, const ScreenModel &screenModel) override
    {
        std::visit(Overloaded{
                       [](const ScreenUnchanged &) {},
                       [this, &topBar](const TextScreen &textScreen) { Show(topBar, textScreen.text.Plain()); },
                       [this, &topBar](const ZonesScreen &zonesScreen) { ShowZones(topBar, zonesScreen); },
                       [this, &topBar](const MarkedZonesScreen &markedZonesScreen)
                       { ShowZonesUnderHeader(topBar, markedZonesScreen.headerText.Plain(), markedZonesScreen.zoneTexts, markedZonesScreen.highlightedZone, markedZonesScreen.playerZone); },
                       [this, &topBar](const OutOfGameScreen &outOfGameScreen) { ShowOutOfGame(topBar, outOfGameScreen); },
                       [this, &topBar](const LoginRefusedScreen &loginRefusedScreen) { ShowLoginRefused(topBar, loginRefusedScreen); },
                       [this, &topBar](const ConnectionLostScreen &connectionLostScreen) { ShowConnectionLost(topBar, connectionLostScreen); },
                       [this, &topBar](const PodiumScreen &podiumScreen) { ShowPodium(topBar, podiumScreen); },
                       [this, &topBar](const SpeedOpeningScreen &speedOpeningScreen) { ShowSpeedOpening(topBar, speedOpeningScreen); },
                       [this, &topBar](const StatusBannerScreen &statusBannerScreen) { ShowStatusBanner(topBar, statusBannerScreen); },
                       [this, &topBar](const BuzzSentScreen &buzzSentScreen) { ShowBuzzSent(topBar, buzzSentScreen); },
                       [this, &topBar](const SpeedResultScreen &speedResultScreen) { ShowSpeedResult(topBar, speedResultScreen); }},
                   screenModel);
    }

private:
    void Show(const TopBar &topBar, const std::string &text)
    {
        lcd.fillScreen(TFT_BLACK); // efface l'écran (pas d'empilement)
        if (!topBar.visible)
        {
            DrawTextIn(text, 0, 0, lcd.width(), lcd.height());
            return;
        }
        DrawTopBar(topBar);
        DrawTextIn(text, 0, topBarHeight, lcd.width(), lcd.height() - topBarHeight);
    }

    // « Hors jeu » : la pile commune, avec le symbole marche/arrêt dans l'anneau.
    void ShowOutOfGame(const TopBar &topBar, const OutOfGameScreen &screen)
    {
        const int ringCenterY = DrawRingStack(topBar, screen.title, screen.cause, screen.wayOut);
        DrawPowerSymbol(lcd.width() / 2, ringCenterY);
    }

    // « Connexion refusée » (US-FW-015 CA-13) : la même pile, avec un cadenas dans l'anneau.
    void ShowLoginRefused(const TopBar &topBar, const LoginRefusedScreen &screen)
    {
        const int ringCenterY = DrawRingStack(topBar, screen.title, screen.cause, screen.wayOut);
        DrawPadlock(lcd.width() / 2, ringCenterY);
    }

    // Fond noir, bandeau du haut, puis la pile centrée dans le reste de la dalle : anneau rose `#ff8fa6` (vide), le titre en 48 px, la cause et la sortie
    // en 38 px, en blanc, une ligne chacun. Rend l'ordonnée du centre de l'anneau : le symbole s'y dessine ensuite.
    int DrawRingStack(const TopBar &topBar, const std::string &title, const std::string &cause, const std::string &wayOut)
    {
        lcd.fillScreen(TFT_BLACK);
        int areaTop = 0;
        if (topBar.visible)
        {
            DrawTopBar(topBar);
            areaTop = topBarHeight;
        }
        const int stackTop = areaTop + (lcd.height() - areaTop - outOfGameStackHeight) / 2;
        const int centerX = lcd.width() / 2;
        const int ringCenterY = stackTop + ringDiameter / 2;
        DrawRing(centerX, ringCenterY);

        const int titleTop = stackTop + ringDiameter + stackGap;
        const int causeTop = titleTop + titleBoxHeight + stackGap;
        const int wayOutTop = causeTop + lineBoxHeight + stackGap;
        lcd.setTextSize(1);
        lcd.setTextColor(colorWhite);
        lcd.setTextDatum(middle_center);
        lcd.setFont(fonts[0]);
        lcd.drawString(title.c_str(), centerX, titleTop + titleBoxHeight / 2);
        lcd.setFont(fonts[1]);
        lcd.drawString(cause.c_str(), centerX, causeTop + lineBoxHeight / 2);
        lcd.drawString(wayOut.c_str(), centerX, wayOutTop + lineBoxHeight / 2);
        return ringCenterY;
    }

    // L'anneau de 128 px (trait de 9 px), rose `#ff8fa6`, dessiné au pinceau plein (deux disques), sans dépendre du sens des angles de `fillArc`.
    void DrawRing(int centerX, int centerY)
    {
        const int outerRadius = ringDiameter / 2;
        lcd.fillCircle(centerX, centerY, outerRadius, colorPink);
        lcd.fillCircle(centerX, centerY, outerRadius - ringStroke, TFT_BLACK);
    }

    // Le symbole marche/arrêt de la maquette `fail-02-out.html` (viewBox 36, échelle 128/36) : un arc ouvert en haut (rayon 29 px, centre 3 px sous
    // celui de l'anneau, ouverture de 86°) et une barre verticale de 30 px qui part du haut du centre ; même trait que l'anneau, bouts ronds.
    // Dessinés au pinceau rond (des disques), sans dépendre du sens des angles de `fillArc`.
    void DrawPowerSymbol(int centerX, int centerY)
    {
        const uint32_t ringColor = colorPink;
        const int brushRadius = ringStroke / 2;
        const int arcRadius = 29;
        const int arcCenterY = centerY + 3;
        const float arcStartDegrees = 43.0f; // depuis la verticale, vers la droite, dans le sens des aiguilles d'une montre
        const float arcEndDegrees = 317.0f;
        const float degreesToRadians = 3.14159265f / 180.0f;
        for (float degrees = arcStartDegrees; degrees <= arcEndDegrees; degrees += 1.0f)
        {
            const float radians = degrees * degreesToRadians;
            lcd.fillCircle(centerX + static_cast<int>(lroundf(arcRadius * sinf(radians))),
                           arcCenterY - static_cast<int>(lroundf(arcRadius * cosf(radians))),
                           brushRadius, ringColor);
        }
        const int barTop = centerY - 30;
        lcd.fillRect(centerX - brushRadius, barTop, ringStroke, centerY - barTop, ringColor);
        lcd.fillCircle(centerX, barTop, brushRadius, ringColor);
        lcd.fillCircle(centerX, centerY, brushRadius, ringColor);
    }

    // Le cadenas de la maquette `fail-03-refused.html`, rose `#ff8fa6`, centré sur l'anneau : le corps plein (46 × 34 px, coins arrondis) et l'arceau
    // (deux jambes verticales jusqu'au centre du demi-cercle, puis le demi-cercle), au pinceau rond de 8 px. L'arceau est dessiné d'abord : le corps
    // recouvre le pied des jambes.
    void DrawPadlock(int centerX, int centerY)
    {
        const int brushRadius = padlockShackleStroke / 2;
        const float legTop = static_cast<float>(centerY) + padlockShackleCenterY;
        const float legBottom = static_cast<float>(centerY + padlockBodyTop);
        for (float y = legTop; y <= legBottom; y += 1.0f)
        {
            Brush(centerX - padlockShackleLegX, y, brushRadius, colorPink);
            Brush(centerX + padlockShackleLegX, y, brushRadius, colorPink);
        }
        const float degreesToRadians = 3.14159265f / 180.0f;
        for (float degrees = -90.0f; degrees <= 90.0f; degrees += 1.0f)
        {
            const float radians = degrees * degreesToRadians;
            Brush(centerX + padlockShackleLegX * sinf(radians), legTop - padlockShackleLegX * cosf(radians), brushRadius, colorPink);
        }
        lcd.fillRoundRect(centerX - padlockBodyWidth / 2, centerY + padlockBodyTop, padlockBodyWidth, padlockBodyHeight, padlockBodyRadius, colorPink);
    }

    // Le nom du joueur à gauche, « Buzz’O’Live » au centre, la liaison à droite, un trait dessous ; en petite police, sur une seule ligne.
    // Un nom plus large que la colonne de gauche est tronqué par « … » avant d'être dessiné (US-FW-009 CA-5, `TopBarName`) : il ne touche pas le titre.
    // La taille mesurée (2) est celle de la police choisie ci-dessous (`fonts[2]`, Oswald 30 px).
    void DrawTopBar(const TopBar &topBar)
    {
        const int barFontSize = 2;
        lcd.setFont(fonts[barFontSize]);
        lcd.setTextSize(1);
        lcd.setTextColor(colorWhite);
        const int middle = (topBarHeight - 1) / 2;
        lcd.setTextDatum(middle_left);
        const std::string shownName = TopBarName::Fit(measurer, barFontSize, topBar.playerName, lcd.width());
        lcd.drawString(shownName.c_str(), TopBarName::Margin, middle);
        lcd.setTextDatum(middle_center);
        lcd.drawString(TopBarName::Title, lcd.width() / 2, middle);
        DrawLinkIcon(topBar.linkCut);
        lcd.drawFastHLine(0, topBarHeight - 1, lcd.width(), colorWhite);
    }

    // Un point du pinceau rond : le trait de l'icône est une suite de disques (comme `DrawPowerRing`), sans dépendre du sens des angles de `fillArc`.
    void Brush(float x, float y, int radius, uint32_t color)
    {
        lcd.fillCircle(static_cast<int>(lroundf(x)), static_cast<int>(lroundf(y)), radius, color);
    }

    // Un arc de la maquette (courbe de Bézier quadratique P0, P1, P2 en coordonnées de l'icône, mises à l'échelle) tracé au pinceau rond.
    void BrushQuadratic(float originX, float originY, float scale, float x0, float y0, float x1, float y1, float x2, float y2, int radius, uint32_t color)
    {
        const int steps = 24;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / steps;
            const float u = 1.0f - t;
            Brush(originX + scale * (u * u * x0 + 2 * u * t * x1 + t * t * x2),
                  originY + scale * (u * u * y0 + 2 * u * t * y1 + t * t * y2), radius, color);
        }
    }

    // L'icône de liaison de la maquette (`qcm-02-choices.html`, viewBox 24 × 18, mise à l'échelle 1,5 : 36 × 27 px, à droite du bandeau, marge de 10 px) :
    // trois arcs et un point. « Liée » : blanche. « Coupée » : arcs et point atténués à 55 %, barrée d'un trait plein, en rose `#ff8fa6`
    // (US-FW-009 CA-8 dit « rouge » ; la maquette et la géométrie de US-FW-015 donnent ce rose aux icônes).
    void DrawLinkIcon(bool cut)
    {
        const float scale = 1.5f;
        const float originX = static_cast<float>(lcd.width() - margin) - 24 * scale;
        const float originY = (static_cast<float>(topBarHeight - 1) - 18 * scale) / 2;
        const uint32_t strongColor = cut ? colorPink : colorWhite;
        const uint32_t waveColor = cut ? lcd.color888(0x8C, 0x4E, 0x5B) : colorWhite; // 55 % du rose sur noir
        const int waveRadius = 2;
        BrushQuadratic(originX, originY, scale, 2, 6.5f, 12, -1.5f, 22, 6.5f, waveRadius, waveColor);
        BrushQuadratic(originX, originY, scale, 5.5f, 10.5f, 12, 5, 18.5f, 10.5f, waveRadius, waveColor);
        BrushQuadratic(originX, originY, scale, 9, 14, 12, 11.5f, 15, 14, waveRadius, waveColor);
        Brush(originX + 12 * scale, originY + 16.6f * scale, waveRadius, waveColor);
        if (!cut)
            return;
        const int strikeRadius = 2;
        const int steps = 24;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / steps;
            Brush(originX + scale * (3 + 18 * t), originY + scale * (1.5f + 15.5f * t), strikeRadius, strongColor);
        }
    }

    // Le podium : fond noir, bandeau du haut, l'en-tête centré à 30 px (800 × 60 px), puis les colonnes (US-FW-018 CA-9). La bande de 100 px du bas reste vide.
    void ShowPodium(const TopBar &topBar, const PodiumScreen &screen)
    {
        ClearAndDrawTopBar(topBar);
        DrawTextIn(screen.title, 0, topBarHeight, lcd.width(), podiumHeaderHeight);
        DrawPodiumColumns(screen.rows, colorWhite);
    }

    // Les colonnes posées par `PodiumLayout`, de la couleur `color` (blanc, ou gris pour la coupure) : la marche aux coins hauts arrondis, le rang en noir
    // au centre de la marche, le score puis le nom au-dessus, centrés, et la couronne au-dessus du nom de la première.
    void DrawPodiumColumns(const std::vector<PodiumRow> &rows, uint32_t color)
    {
        for (const PodiumColumn &column : podiumLayout.Compute(rows))
        {
            DrawStep(column, color);
            DrawTextIn(column.score, column.x, column.scoreTop, column.width, PodiumLayout::ScoreBoxHeight, color);
            DrawTextIn(column.name, column.x, column.nameTop, column.width, PodiumLayout::NameBoxHeight, color);
            if (column.crowned)
                DrawCrown(column.x + column.width / 2, column.crownTop, color);
        }
    }

    // `fillRoundRect` arrondit les quatre coins : la marche est dessinée plus haute du rayon, puis le pied est recouvert de noir sous la ligne des marches.
    void DrawStep(const PodiumColumn &column, uint32_t color)
    {
        lcd.fillRoundRect(column.x, column.stepTop, column.width, column.stepHeight + stepCornerRadius, stepCornerRadius, color);
        lcd.fillRect(column.x, PodiumLayout::BandBottom, column.width, stepCornerRadius, TFT_BLACK);
        lcd.setFont(fonts[podiumRankFontSize]);
        lcd.setTextSize(1);
        lcd.setTextColor(colorBlack);
        lcd.setTextDatum(middle_center);
        lcd.drawString(column.rank.c_str(), column.x + column.width / 2, column.stepTop + column.stepHeight / 2);
    }

    // La couronne de 32 × 28 px : un bandeau plein en bas et trois pointes (deux aux bords, une au centre) ; `top` est le haut de la boîte de 28 px.
    void DrawCrown(int centerX, int top, uint32_t color)
    {
        const int left = centerX - crownWidth / 2;
        const int right = centerX + crownWidth / 2;
        const int bandTop = top + 16;
        const int bottom = top + PodiumLayout::CrownHeight;
        lcd.fillRect(left, bandTop, crownWidth, bottom - bandTop, color);
        lcd.fillTriangle(left, top + 2, left, bandTop, left + 12, bandTop, color);
        lcd.fillTriangle(centerX - 8, bandTop, centerX, top, centerX + 8, bandTop, color);
        lcd.fillTriangle(right, top + 2, right, bandTop, right - 12, bandTop, color);
    }

    // La coupure : fond noir, bandeau du haut (liaison barrée), le dernier écran atténué sous le bandeau rouge, puis le bandeau.
    // Quand la coupure est déjà à l'écran (`bannerOnly`), seul le bandeau est repeint : ni le bandeau du haut ni le contenu n'ont changé.
    void ShowConnectionLost(const TopBar &topBar, const ConnectionLostScreen &screen)
    {
        if (!screen.bannerOnly)
        {
            lcd.fillScreen(TFT_BLACK);
            DrawTopBar(topBar);
            DrawDimmed(screen.dimmed);
        }
        DrawLostBanner(screen);
    }

    // Le dernier écran, redessiné en gris sous le bandeau du haut et celui de coupure (de y 120 à la fin de la dalle) : le texte plein écran,
    // ou les propositions à leur place (zone en évidence : remplissage gris, texte noir), ou les colonnes du podium sans leur en-tête, ou le titre d'un écran de rapidité,
    // seul, dans la zone de 800 x 280 px de l'écran vivant (US-FW-015 CA-2, décision #115), ou la réponse attendue d'un résultat de rapidité, seule, dans la zone de 800 x 300 px de l'écran vivant (décision #118 Q2). Le texte d'en-tête d'un résultat n'est pas redessiné : le bandeau rouge prend la place de l'en-tête.
    void DrawDimmed(const DimmedScreen &dimmed)
    {
        const int top = topBarHeight + lostBannerHeight;
        const int height = lcd.height() - top;
        if (!dimmed.podium.empty())
            DrawPodiumColumns(dimmed.podium, colorDimmed);
        else if (!dimmed.zoneTexts.empty())
            DrawZones(dimmed.zoneTexts, top, height, dimmed.highlightedZone, std::nullopt, true);
        else if (!dimmed.text.empty())
            DrawTextIn(dimmed.text, 0, top, lcd.width(), height, colorDimmed);
        else if (!dimmed.title.empty())
            DrawTextIn(dimmed.title, 0, top, lcd.width(), DimmedScreen::TitleZoneHeight, colorDimmed); // la zone du titre de l'écran vivant, sans recentrage dans la bande
        else if (!dimmed.answer.empty())
            DrawTextIn(dimmed.answer, 0, top + SpeedResultScreen::LabelHeight, lcd.width(), height - SpeedResultScreen::LabelHeight, colorDimmed); // la zone de la réponse de l'écran vivant (800 x 300 px), le libellé n'est pas redessiné
    }

    // Le bandeau rouge de 800 × 60 px à y 60 : « Connexion perdue » à gauche (x 10), « Tentative N/3 » puis trois points de 16 px espacés de 8 px
    // à droite (N pleins, les autres en contour), le tout en 38 px blanc.
    void DrawLostBanner(const ConnectionLostScreen &screen)
    {
        lcd.fillRect(0, topBarHeight, lcd.width(), lostBannerHeight, colorRed);
        const int middle = topBarHeight + lostBannerHeight / 2;
        DrawLeftAlignedBandText(screen.title, middle);

        const int radius = attemptDotDiameter / 2;
        const int dotsWidth = screen.attemptCount * attemptDotDiameter + (screen.attemptCount - 1) * attemptDotGap;
        const int dotsLeft = lcd.width() - margin - dotsWidth;
        for (int i = 0; i < screen.attemptCount; ++i)
        {
            const int centerX = dotsLeft + i * (attemptDotDiameter + attemptDotGap) + radius;
            lcd.fillCircle(centerX, middle, radius, colorWhite);
            if (i >= screen.attempt)
                lcd.fillCircle(centerX, middle, radius - attemptDotOutline, colorRed);
        }
        lcd.setTextDatum(middle_right);
        lcd.drawString(screen.attemptLabel.c_str(), dotsLeft - attemptLabelGap, middle);
    }

    // Fond noir, puis le bandeau du haut s'il est visible. Rend le haut de la place du contenu : 60 px sous le bandeau, 0 sans lui (US-FW-009 CA-7).
    int ClearAndDrawTopBar(const TopBar &topBar)
    {
        lcd.fillScreen(TFT_BLACK);
        if (!topBar.visible)
            return 0;
        DrawTopBar(topBar);
        return topBarHeight;
    }

    // L'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1, CA-5, CA-15) : sous le bandeau du haut, l'en-tête de 60 px (« Question N » à gauche, sans chrono : décision #99)
    // séparé de la bande par un trait, la zone du titre (800 x 280 px, texte centré) puis le pied de 80 px. Les hauteurs sont celles de `SpeedOpeningScreen`, partagées
    // avec les écrans qui porteront la même zone du titre (« À toi ! », « X a buzzé »).
    void ShowSpeedOpening(const TopBar &topBar, const SpeedOpeningScreen &screen)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawRuledHeader(screen.headerText, headerTop);
        const int titleTop = headerTop + SpeedOpeningScreen::HeaderHeight;
        DrawTextIn(screen.title, 0, titleTop, lcd.width(), SpeedOpeningScreen::TitleZoneHeight);
        DrawOpeningFooter(screen.footerText, titleTop + SpeedOpeningScreen::TitleZoneHeight);
    }

    // L'en-tête de 60 px qui commence à `top` : son texte à gauche en 38 px, puis un trait de 1 px sur sa dernière ligne, qui le sépare de la bande (décision #118 : un trait
    // seulement quand rien de cadré n'est dessous, soit l'écran d'ouverture et « Buzz envoyé »).
    void DrawRuledHeader(const std::string &text, int top)
    {
        DrawLeftAlignedBandText(text, top + HeaderBand::Height / 2);
        lcd.drawFastHLine(0, top + HeaderBand::Height - 1, lcd.width(), colorWhite);
    }

    // « Buzz envoyé » (US-FW-012 CA-6, CA-15, décision #118) : sous le bandeau du haut, l'en-tête de 60 px avec son trait, sans chrono (décision #99), puis dans la bande restante le disque blanc plein
    // de 120 px au-dessus du libellé en 38 px. Le groupe (disque, écart, ligne du libellé) est centré sur la hauteur de la bande, le disque et le libellé sur la largeur de la dalle ;
    // la taille du libellé (celle des pieds), l'écart et ce centrage sont des choix de session (la spec ne donne que les 120 px). Le titre n'est pas redessiné.
    void ShowBuzzSent(const TopBar &topBar, const BuzzSentScreen &screen)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawRuledHeader(screen.headerText, headerTop);
        const int bandTop = headerTop + HeaderBand::Height;
        const int labelHeight = measurer.LineHeight(BuzzSentScreen::LabelFontSize);
        const int groupHeight = BuzzSentScreen::DiscDiameter + BuzzSentScreen::DiscLabelGap + labelHeight;
        const int groupTop = bandTop + (lcd.height() - bandTop - groupHeight) / 2;
        const int centerX = lcd.width() / 2;
        lcd.fillCircle(centerX, groupTop + BuzzSentScreen::DiscDiameter / 2, BuzzSentScreen::DiscDiameter / 2, colorWhite);
        DrawFooterLabel(screen.waitingText, BuzzSentScreen::LabelFontSize, centerX, groupTop + BuzzSentScreen::DiscDiameter + BuzzSentScreen::DiscLabelGap + labelHeight / 2, middle_center);
    }

    // Le bandeau d'état de la rapidité : sous le bandeau du haut, le cadre de 800 × 60 px portant le texte centré (le nom, tronqué par « … » s'il ne tient pas avec la partie fixe, puis
    // la partie fixe : `StatusBannerText`), la zone du titre de 800 x 280 px au même endroit que sur l'écran d'ouverture, puis le pied de 80 px s'il y en a un : « X a buzzé » laisse
    // les 80 px du bas vides. Le texte du bandeau tient sur une ligne, donc `DrawTextIn` le place en 30 px dans les 40 px utiles de la bande de 60 px (comme l'en-tête du podium).
    void ShowStatusBanner(const TopBar &topBar, const StatusBannerScreen &screen)
    {
        const int bannerTop = ClearAndDrawTopBar(topBar);
        DrawStatusBanner(StatusBannerText::Fit(measurer, statusBannerFontSize, screen.name, screen.text, lcd.width()), bannerTop);
        const int titleTop = bannerTop + StatusBannerScreen::BannerHeight;
        DrawTextIn(screen.title, 0, titleTop, lcd.width(), StatusBannerScreen::TitleZoneHeight);
        if (!screen.footerText.empty())
            DrawStatusFooter(screen.footerText, titleTop + StatusBannerScreen::TitleZoneHeight);
    }

    // Le bandeau d'état de 60 px qui commence à `top` : le cadre blanc de 800 × 60 px (trait de 1 px, retrait de `ZoneGrid::FrameInset`) et le texte centré dessus, en 30 px sur une ligne.
    void DrawStatusBanner(const std::string &text, int top)
    {
        lcd.drawRect(ZoneGrid::FrameInset, top + ZoneGrid::FrameInset, lcd.width() - 2 * ZoneGrid::FrameInset, HeaderBand::Height - 2 * ZoneGrid::FrameInset, colorWhite);
        DrawTextIn(text, 0, top, lcd.width(), HeaderBand::Height);
    }

    // Le résultat d'une question de rapidité (US-FW-013 CA-7 à CA-9, CA-11, CA-14) : sous le bandeau du haut, le bandeau d'état de 60 px (le même dessin que celui de la rapidité : cadre blanc, texte centré
    // en 30 px sur une ligne), le libellé « Bonne réponse » centré dans 800 x 60 px (30 px, une ligne), puis la réponse attendue centrée dans le reste (800 x 300 px, la plus grande taille qui tient).
    // Ni chrono, ni bouton, ni titre. Le texte du bandeau et le libellé tiennent sur une ligne en 30 px parce que `DrawTextIn` les place dans une boîte de 780 x 40 px (`SpeedResultLayoutTest`).
    void ShowSpeedResult(const TopBar &topBar, const SpeedResultScreen &screen)
    {
        const int bannerTop = ClearAndDrawTopBar(topBar);
        DrawStatusBanner(screen.bannerText, bannerTop);
        const int labelTop = bannerTop + SpeedResultScreen::BannerHeight;
        DrawTextIn(screen.answerLabel, 0, labelTop, lcd.width(), SpeedResultScreen::LabelHeight);
        const int answerTop = labelTop + SpeedResultScreen::LabelHeight;
        DrawTextIn(screen.answer, 0, answerTop, lcd.width(), lcd.height() - answerTop);
    }

    // Le pied de « À toi ! » : le libellé seul, sans disque, centré sur la largeur de la dalle et sur la hauteur du pied.
    void DrawStatusFooter(const std::string &label, int top)
    {
        DrawFooterLabel(label, labelFontSize, lcd.width() / 2, top + StatusBannerScreen::FooterHeight / 2, middle_center);
    }

    // Le pied : le disque blanc plein à gauche du libellé, sur une ligne, le groupe centré sur la dalle et sur la hauteur du pied.
    void DrawOpeningFooter(const std::string &label, int top)
    {
        const int middleY = top + SpeedOpeningScreen::FooterHeight / 2;
        const int groupWidth = openingDiscDiameter + openingDiscLabelGap + measurer.Width(label, labelFontSize);
        const int groupLeft = (lcd.width() - groupWidth) / 2;
        lcd.fillCircle(groupLeft + openingDiscDiameter / 2, middleY, openingDiscDiameter / 2, colorWhite);
        DrawFooterLabel(label, labelFontSize, groupLeft + openingDiscDiameter + openingDiscLabelGap, middleY, middle_left);
    }

    // Le libellé d'un pied ou celui de « Buzz envoyé », en blanc, dans la police `fontSize` (38 px pour les deux : « Appuie sur le bouton rouge » : 372 px, « Réponds à voix haute » : 293 px), ancré en (x, y) selon `datum`.
    void DrawFooterLabel(const std::string &label, int fontSize, int x, int y, lgfx::textdatum_t datum)
    {
        lcd.setFont(fonts[fontSize]);
        lcd.setTextSize(1);
        lcd.setTextColor(colorWhite);
        lcd.setTextDatum(datum);
        lcd.drawString(label.c_str(), x, y);
    }

    // Sous le bandeau du haut, l'en-tête de 60 px (« Question N » à gauche, sans chrono : décision #99), puis une zone par texte en grille 2x2 dans la bande restante :
    // A en haut à gauche, B en haut à droite, C en bas à gauche, D en bas à droite (`ZoneGrid`, le même découpage que les zones tactiles de `TappableZonesScreen`).
    // Au-delà de quatre textes, les suivants ne sont pas dessinés.
    void ShowZones(const TopBar &topBar, const ZonesScreen &screen)
    {
        ShowZonesUnderHeader(topBar, screen.headerText, screen.zoneTexts, std::nullopt, std::nullopt);
    }

    // La mise en page de la question, reprise par l'appui local (« Question N »), l'accusé (« Réponse enregistrée ») et le résultat d'une question à choix multiples (l'en-tête sur une ligne) :
    // mêmes bandeau du haut, en-tête de 60 px et zones de 400 x 180 px au même endroit, donc sans saut (US-FW-011 CA-12, US-FW-013 CA-5, décision #118) ; la zone `highlightedZone` est en or plein,
    // les autres estompées, la zone `playerZone` porte le cadre rouge (US-FW-013 CA-4, `ZoneStyle`). Remplace les décisions #16 et #17 pour ces écrans.
    void ShowZonesUnderHeader(const TopBar &topBar, const std::string &headerText, const std::vector<std::string> &zoneTexts, std::optional<size_t> highlightedZone, std::optional<size_t> playerZone)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawQuestionHeader(headerText, headerTop);
        const int areaTop = headerTop + ZonesScreen::HeaderHeight;
        DrawZones(zoneTexts, areaTop, lcd.height() - areaTop, highlightedZone, playerZone);
    }

    // Le texte de l'en-tête, centré dans les 60 px qui commencent à `top`.
    void DrawQuestionHeader(const std::string &text, int top)
    {
        DrawLeftAlignedBandText(text, top + ZonesScreen::HeaderHeight / 2);
    }

    // Le texte d'un bandeau de 60 px (en-tête des propositions, bandeau de coupure) : 38 px blanc, aligné à gauche (marge de 10 px), centré sur `middleY`.
    // Laisse le datum à `middle_left` : l'appelant le change s'il dessine d'autres textes.
    void DrawLeftAlignedBandText(const std::string &text, int middleY)
    {
        lcd.setFont(fonts[1]);
        lcd.setTextSize(1);
        lcd.setTextColor(colorWhite);
        lcd.setTextDatum(middle_left);
        lcd.drawString(text.c_str(), margin, middleY);
    }

    // Dessine les zones dans la bande (top, areaHeight), sans effacer l'écran : le cadre de chacune est calculé par `ZoneGrid` (retrait de 2 px), sa peinture par `ZoneStyle` (zone en évidence pleine,
    // autres estompées, cadre rouge de la réponse fausse). `dimmedScreen` : l'écran de coupure, tout estompé.
    void DrawZones(const std::vector<std::string> &zoneTexts, int top, int areaHeight, std::optional<size_t> highlightedZone, std::optional<size_t> playerZone, bool dimmedScreen = false)
    {
        const ZoneGrid grid(lcd.width(), top, areaHeight);
        for (size_t i = 0; i < zoneTexts.size() && i < zoneCount; ++i)
        {
            const ZoneRect zone = grid.At(i);
            const ZoneRect frame = grid.FrameAt(i);
            const ZoneStyle style = ZoneStyle::For(i, highlightedZone, playerZone, dimmedScreen);
            if (style.filled)
                lcd.fillRect(frame.x, frame.y, frame.width, frame.height, style.color);
            else
                lcd.drawRect(frame.x, frame.y, frame.width, frame.height, style.color);
            if (style.wrongFrame)
                DrawWrongFrame(grid.WrongFrameAt(i));
            DrawTextIn(zoneTexts[i], zone.x, zone.y, zone.width, zone.height, style.text);
        }
    }

    // Le cadre rouge de 6 px (décision #129 S2) : un rectangle rouge plein, puis son intérieur repeint de la couleur du fond.
    void DrawWrongFrame(const ZoneRect &outer)
    {
        const int stroke = ZoneGrid::WrongFrameStroke;
        lcd.fillRect(outer.x, outer.y, outer.width, outer.height, colorRed);
        lcd.fillRect(outer.x + stroke, outer.y + stroke, outer.width - 2 * stroke, outer.height - 2 * stroke, TFT_BLACK);
    }

    // Dessine le texte, centré dans le rectangle (x, y, width, height), sans effacer l'écran.
    void DrawTextIn(const std::string &text, int x, int y, int width, int height, uint32_t color = colorWhite)
    {
        const TextLayout layout(measurer, width - 2 * margin, height - 2 * margin);
        const TextLines placed = layout.Compute(text); // taille et lignes

        lcd.setFont(fonts[placed.size]);
        lcd.setTextSize(1);
        lcd.setTextColor(color);
        lcd.setTextDatum(middle_center); // point d'ancrage = centre de la boîte d'encre de la police, sur chaque ligne
        const int lineHeight = measurer.LineHeight(placed.size); // pas entre deux lignes (pas fontHeight(), qui couvre tous les glyphes)
        const int count = static_cast<int>(placed.lines.size());
        const int top = y + (height - lineHeight * count) / 2; // bloc de lignes centré verticalement
        for (int i = 0; i < count; ++i)
            lcd.drawString(placed.lines[i].c_str(),
                           x + width / 2,                         // x = centre horizontal du rectangle
                           top + lineHeight * i + lineHeight / 2); // y = centre de la ligne i
    }
};

#endif
