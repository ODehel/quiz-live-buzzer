#ifndef GFX_SCREEN_H
#define GFX_SCREEN_H

#include "BannerStyle.h"
#include "ChoiceCardLayout.h"
#include "ColoredText.h"
#include "ConfigurationLayout.h"
#include "CountdownLayout.h"
#include "CountdownStyle.h"
#include "GameIntroLayout.h"
#include "GfxFontMetrics.h"
#include "GfxFonts.h"
#include "Overloaded.h"
#include "Palette.h"
#include "PhotoDisplay.h"
#include "PhotoLayout.h"
#include "PodiumLayout.h"
#include "ProportionalTextMeasurer.h"
#include "QuestionTitleLayout.h"
#include "RankingLayout.h"
#include "ReliefButton.h"
#include "RegionRedrawer.h"
#include "Ring.h"
#include "Screen.h"
#include "ScreenModel.h"
#include "StatusBannerStyle.h"
#include "StatusBannerText.h"
#include "TextArea.h"
#include "TextLayout.h"
#include "TopBarName.h"
#include "WaitingSymbol.h"
#include "ZoneGrid.h"
#include "ZoneStyle.h"
#include "fonts/OswaldRegular30.h"
#include "fonts/OswaldRegular38.h"
#include "fonts/OswaldRegular48.h"
#include "fonts/OswaldRegular30Vlw.h"
#include "fonts/OswaldRegular38Vlw.h"
#include "fonts/OswaldRegular48Vlw.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include <LovyanGFX.hpp>

class GfxScreen : public Screen, public RegionRedrawer, public PhotoDisplay
{
private:
    static constexpr size_t zoneCount = ZoneGrid::ZoneCount; // zones A à D (constexpr : `std::min` lit sa référence, une `static const` sans définition ne lie pas)
    static const int cardRadius = 20;        // coins des cartes de propositions (2,5 u de la maquette : `.card`)
    static const int choiceFrameRadius = cardRadius - 1; // coins extérieurs du cadre du choix : son rectangle est celui de la carte, retiré d'un pixel
    static const int topBarHeight = TopBar::Height; // hauteur du bandeau du haut, trait de séparation compris (60 px, partagée avec les zones tactiles)

    // Les couleurs sont celles de `Palette` (RVB 888 : un `uint32_t`, que LovyanGFX range en RVB 565) ; le choix par rôle est fait en `lib/` (`ZoneStyle`, `BannerStyle`, `PodiumColumn`).
    // Seule teinte calculée ici : les ondes de la liaison coupée, le rose à 55 % sur le bandeau du haut (US-FW-009 CA-8, `#9d5694`).
    static constexpr uint32_t colorWaves = Palette::Mix(Palette::Pink, Palette::TopBar, 55);

    // La coche de « Validé » et de « Buzz envoyé » : le tracé de la maquette (viewBox 24, `M4 12.5l5 5L20 6.5`, bouts ronds) mis à l'échelle sur 30 px, au pinceau rond de 4 px, à 12 px du texte.
    // Ces trois mesures sont des choix de session : la maquette la dessine dans un bandeau de 128 px, pas dans les 60 px gardés (décision #128 Q2).
    static const int checkSize = 30;
    static const int checkGap = 12;
    static const int checkBrushRadius = 2;

    // Le bouton enfoncé de « Buzz envoyé » (décision #129 S7) : le disque rouge plat de `BuzzSentScreen::DiscDiameter`, l'anneau blanc de 8 px (1 u de la maquette) puis le halo or de 12 px (jusqu'à 2,5 u).
    static const int pressedRingStroke = 8;
    static const int pressedHaloStroke = 12;

    // L'écran de coupure (US-FW-015 CA-11) : le bandeau rouge de 60 px à y 60 (`ConnectionLostScreen::BannerHeight`), à la place de l'en-tête ; le dernier écran atténué dessous (`ConnectionLostScreen::DimmedTop`).
    static const int attemptDotDiameter = 16;
    static const int attemptDotGap = 8;
    static const int attemptLabelGap = 12;   // entre « Tentative N/3 » et les points
    static const int attemptDotOutline = 2;  // épaisseur du contour d'un point non plein

    // « Hors jeu » (US-FW-015 CA-12) : une pile centrée (362 px avec ses deux lignes), dont les mesures viennent de la spec. D3 et D4 (décision #128) la reprennent avec une seule ligne, l'anneau or : 288 px.
    static const int stackGap = 24;          // écart entre l'anneau, le titre et les deux lignes
    static const int titleBoxHeight = 62;    // boîte d'encre du titre en 48 px
    static const int lineBoxHeight = 50;     // boîte d'encre d'une ligne en 38 px
    // « Trop tard » (décision #128 Q3) : le même anneau et le même titre en 48 px, sans les deux lignes.
    static const int timeUpStackHeight = Ring::Diameter + stackGap + titleBoxHeight;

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
    // Le pied de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1, CA-15) : le bouton rouge en relief (`ReliefButton`, disque de 60 px), puis le libellé en 38 px, le groupe centré sur la largeur de la dalle
    // et le bouton centré sur la hauteur des 80 px du pied. L'écart entre le disque et le libellé (24 px, la maquette `speed-01-open.html`) est un choix de session : la spec ne le donne pas ; l'anneau et l'ombre le mordent de 5 px.
    static const int openingDiscLabelGap = 24;
    static const int labelFontSize = 1; // Oswald 38 px, la taille des pieds (372 px pour « Appuie sur le bouton rouge », 293 px pour « Réponds à voix haute »)

    // Le bandeau d'état de la rapidité (US-FW-012 CA-8, CA-9, CA-15 ; décision #115) : un aplat de 800 × 60 px (`StatusBannerStyle`), texte centré en 30 px sur une ligne, puis le titre retenu dans la même zone
    // que l'écran d'ouverture et, pour « À toi ! », le pied « Réponds à voix haute » en 38 px lavande, centré seul, sans disque. Le cadre blanc de 1 px est retiré : le bandeau est plein (décisions #128 Q1 et Q6).
    static const int statusBannerFontSize = GfxFonts::Oswald30; // Oswald 30 px, la taille mesurée par la spec (« À toi ! » : 64 px, « a buzzé » : 85 px avec son espace)

    static const int podiumHeaderHeight = HeaderBand::Height;
    static const int podiumNameFontSize = GfxFonts::Oswald30; // Oswald 30 px, la taille mesurée par `PodiumLayout` (comme `barFontSize`)
    static const int podiumRankFontSize = 1;
    // Le classement intermédiaire (US-FW-017 CA-9) : l'en-tête de 60 px comme celui du podium, puis les lignes de `RankingLayout` (76 px de haut, coins de 16 px), tout en 30 px (Oswald, la plus petite police).
    static const int rankingFontSize = GfxFonts::Oswald30;
    static const int countdownFontSize = 1; // Oswald 38 px, la taille de « Question N » (US-FW-011 CA-7)
    static const int rankingRowRadius = 16; // 2 u de la maquette (`.row`)
    static const int stepCornerRadius = 12;
    static const int crownWidth = 32;

    lgfx::LGFX_Device &lcd;
    const lgfx::GFXfont *fonts[3]; // de la plus grande taille (0) à la plus petite : mesure et repli si le VLW ne se charge pas
    const uint8_t *smoothFonts[3]; // les mêmes tailles, en VLW lissé : la police dessinée
    int loadedSmoothFont = -1;     // taille dont le VLW est chargé dans `lcd`, -1 si c'est un GFXfont
    ProportionalTextMeasurer measurer;
    PodiumLayout podiumLayout;
    RankingLayout rankingLayout;
    CountdownLayout countdownLayout;

public:
    GfxScreen(lgfx::LGFX_Device &lcd)
        : lcd(lcd),
          fonts{&OswaldRegular48, &OswaldRegular38, &OswaldRegular30},
          smoothFonts{OswaldRegular48Vlw, OswaldRegular38Vlw, OswaldRegular30Vlw},
          measurer({ReadFontMetrics(OswaldRegular48, QuizLineSpacingPercent),
                    ReadFontMetrics(OswaldRegular38, QuizLineSpacingPercent),
                    ReadFontMetrics(OswaldRegular30, QuizLineSpacingPercent)}),
          podiumLayout(measurer, podiumNameFontSize),
          rankingLayout(measurer, rankingFontSize),
          countdownLayout(measurer, countdownFontSize)
    {
    }

    // Un type d'écran, un dessin : le modèle dit quoi montrer, les méthodes privées savent comment.
    // Le bandeau du haut est dessiné au-dessus de chaque modèle d'écran (US-FW-009 CA-7) ; le contenu occupe la dalle moins 60 px.
    // `GfxScreen` ne retient aucun écran : les propositions et la zone choisie arrivent dans le modèle (`RetainingScreen`).
    // La photo d'une question (US-FW-020 CA-9) : sous le bandeau du haut, qui reste ; le fond noir efface l'attente « Question N », le cadre blanc se pose, puis la photo, recadrée au centre,
    // se décode dans la fenêtre qu'il laisse (zone de découpe de LovyanGFX). L'en-tête, lu avant (`JpegHeader`), a déjà refusé ce que le décodeur ne lit pas (progressif, composantes, échantillonnage) et `PhotoLoader` une réponse coupée : le décodage ne rate plus que sur des données corrompues au milieu du fichier, qui laissent le cadre et du fond sans l'attente (dette).
    bool ShowPhoto(const uint8_t *jpeg, size_t size, const JpegSize &photoSize) override
    {
        const PhotoPlacement placement = PhotoLayout::For(photoSize, lcd.width(), lcd.height());
        lcd.fillRect(0, topBarHeight, lcd.width(), lcd.height() - topBarHeight, Palette::Background);
        lcd.fillRect(placement.frameX, placement.frameY, placement.frameWidth, placement.frameHeight, Palette::White);
        lcd.setClipRect(placement.windowX, placement.windowY, placement.windowWidth, placement.windowHeight);
        const bool drawn = lcd.drawJpg(jpeg, static_cast<uint32_t>(size), placement.originX, placement.originY, 0, 0, 0, 0, placement.scale, placement.scale);
        lcd.clearClipRect();
        return drawn;
    }

    void Display(const TopBar &topBar, const ScreenModel &screenModel) override
    {
        std::visit(Overloaded{
                       [](const ScreenUnchanged &) {},
                       [this, &topBar](const TextScreen &textScreen) { Show(topBar, textScreen.text); },
                       [this, &topBar](const QuestionTitleScreen &titleScreen) { ShowQuestionTitle(topBar, titleScreen); },
                       [this, &topBar](const ZonesScreen &zonesScreen) { ShowZones(topBar, zonesScreen); },
                       [this, &topBar](const MarkedZonesScreen &markedZonesScreen) { ShowMarkedZones(topBar, markedZonesScreen); },
                       [this, &topBar](const OutOfGameScreen &outOfGameScreen) { ShowOutOfGame(topBar, outOfGameScreen); },
                       [this, &topBar](const LoginRefusedScreen &loginRefusedScreen) { ShowLoginRefused(topBar, loginRefusedScreen); },
                       [this, &topBar](const ConnectionLostScreen &connectionLostScreen) { ShowConnectionLost(topBar, connectionLostScreen); },
                       [this, &topBar](const PodiumScreen &podiumScreen) { ShowPodium(topBar, podiumScreen); },
                       [this, &topBar](const SpeedOpeningScreen &speedOpeningScreen) { ShowSpeedOpening(topBar, speedOpeningScreen); },
                       [this, &topBar](const StatusBannerScreen &statusBannerScreen) { ShowStatusBanner(topBar, statusBannerScreen); },
                       [this, &topBar](const BuzzSentScreen &buzzSentScreen) { ShowBuzzSent(topBar, buzzSentScreen); },
                       [this, &topBar](const SpeedResultScreen &speedResultScreen) { ShowSpeedResult(topBar, speedResultScreen); },
                       [this, &topBar](const TimeUpScreen &timeUpScreen) { ShowTimeUp(topBar, timeUpScreen); },
                       [this, &topBar](const WaitingScreen &waitingScreen) { ShowWaiting(topBar, waitingScreen); },
                       [this, &topBar](const GameIntroScreen &gameIntroScreen) { ShowGameIntro(topBar, gameIntroScreen); },
                       [this, &topBar](const RankingScreen &rankingScreen) { ShowRanking(topBar, rankingScreen); },
                       [this, &topBar](const ConfigurationScreen &configurationScreen) { ShowConfiguration(topBar, configurationScreen); },
                       [this, &topBar](const PairingScreen &pairingScreen) { ShowPairing(topBar, pairingScreen); }},
                   screenModel);
    }

    // Le redessin de la zone en évidence (US-FW-016 CA-8). Au vote, seule la marque du choix change : le cadre et l'étiquette (décision #248). Au résultat, toute la carte change de couleur : sa cellule, sous l'en-tête,
    // et la bande de `ZoneGrid::ChoiceTagOverhang` px au-dessus d'elle, où déborde l'étiquette « Ton choix » (l'en-tête pour une carte du haut, le bas de la carte du dessus pour une carte du bas).
    void RedrawHighlightedZone(const MarkedZonesScreen &screenModel, BlinkPhase phase) override
    {
        const size_t shown = std::min(screenModel.zoneTexts.size(), zoneCount);
        if (!screenModel.highlightedZone || *screenModel.highlightedZone >= shown)
            return;
        const size_t zone = *screenModel.highlightedZone;
        const ZoneGrid grid = ZonesUnderHeader();
        if (screenModel.highlightedIsChoice)
        {
            RedrawChoiceFrame(grid, zone, ZoneStyle::For(zone, MarksOf(screenModel), false, phase));
            RedrawZonesRegion(grid, ChoiceTagOf(grid, zone), screenModel, phase);
            return;
        }
        const ZoneRect cell = grid.At(zone);
        RedrawZonesRegion(grid, {cell.x, cell.y - ZoneGrid::ChoiceTagOverhang, cell.width, cell.height + ZoneGrid::ChoiceTagOverhang}, screenModel, phase);
    }

    // Le redessin du chrono (US-FW-011 CA-15, US-FW-016 CA-8), sous découpe et dans l'ordre de l'écran complet, comme celui de la zone : le fond de l'en-tête, le chrono, puis l'étiquette « Ton choix » de la carte B,
    // qui passe devant lui à la phase allumée. Ni le texte de l'en-tête ni les cartes ne sont dans sa région (`CountdownLayout`).
    void RedrawCountdown(const ZonesScreen &screenModel) override
    {
        RedrawCountdownUnderTags(screenModel.countdown, ZoneMarks{}, BlinkPhase::Lit);
    }

    void RedrawCountdown(const MarkedZonesScreen &screenModel, BlinkPhase phase) override
    {
        RedrawCountdownUnderTags(screenModel.countdown, MarksOf(screenModel), phase);
    }

    // Le chrono de l'en-tête de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-3) : même région, sous découpe, que celui des propositions ; le fond de l'en-tête (`#4a27d6`), puis le chrono.
    // Ni le texte « Question N », ni le trait du bas (hors de la région), ni le titre ni le pied ne sont repeints.
    void RedrawCountdown(const SpeedOpeningScreen &screenModel) override
    {
        if (!screenModel.countdown)
            return;
        const ZoneRect region = countdownLayout.Compute(*screenModel.countdown).region;
        lcd.setClipRect(region.x, region.y, region.width, region.height);
        DrawHeaderBand(topBarHeight);
        DrawCountdown(*screenModel.countdown);
        lcd.clearClipRect();
    }

    // Le redessin du bandeau d'état de 800 × 60 px, sous le bandeau du haut (US-FW-016 CA-8, CA-9) : le fond de la phase, puis le texte (et la coche de « Validé ») ; ni `fillScreen`, ni le titre, ni le pied.
    // Le `fillRect` du fond couvre tout le bandeau : le texte de la phase d'avant n'y survit pas.
    void RedrawBanner(const StatusBannerScreen &screenModel, BlinkPhase phase) override
    {
        DrawStatusBannerOf(screenModel, topBarHeight, StatusBannerStyle::For(screenModel, phase));
    }

    void RedrawBanner(const SpeedResultScreen &screenModel, BlinkPhase phase) override
    {
        DrawResultBanner(screenModel, topBarHeight, phase);
    }

private:
    // Repeint `region` du fond puis de ce qu'elle contient, dans l'ordre de l'écran complet, sous un rectangle de découpe : l'en-tête et son chrono à sa valeur courante, les cartes qui la touchent
    // (la zone dans la phase `phase`, `ZoneStyle`, CA-9 ; `phase` ne change que la zone qui clignote, les voisines sont telles qu'elles sont), puis les étiquettes, dont celle d'une voisine qui déborde dans la cellule.
    // Ni `fillScreen`, ni le bandeau du haut, ni rien hors de la région : la dalle n'a qu'un tampon d'image, un écran noir entier y passerait. Le fond est repeint d'abord pour que les bords lissés
    // ne se mélangent pas à ceux de la phase d'avant ; un pixel de la région est donc repeint, jamais « corrigé ».
    void RedrawZonesRegion(const ZoneGrid &grid, const ZoneRect &region, const MarkedZonesScreen &screenModel, BlinkPhase phase)
    {
        const size_t shown = std::min(screenModel.zoneTexts.size(), zoneCount);
        const ZoneMarks marks = MarksOf(screenModel);
        lcd.setClipRect(region.x, region.y, region.width, region.height);
        lcd.fillRect(region.x, region.y, region.width, region.height, Palette::Background);
        if (region.y < HeaderBand::Bottom)
            DrawQuestionHeader(screenModel.headerText, screenModel.countdown, topBarHeight);
        const ChoiceCardPlacement placement = PlaceChoiceCards(grid, screenModel.zoneTexts, shown);
        for (size_t i = 0; i < shown; ++i)
        {
            if (grid.At(i).Intersects(region))
                DrawZone(grid, placement, screenModel.zoneTexts[i], ZoneStyle::For(i, marks, false, phase), i);
        }
        for (size_t i = 0; i < shown; ++i)
            DrawChoiceTagIfMarked(grid, i, ZoneStyle::For(i, marks, false, phase));
        lcd.clearClipRect();
    }

    // Le cadre du choix de la carte `index`, sans l'intérieur de la carte : ses quatre bords droits, écrits une seule fois, de la couleur du cadre ou, sans marque, de celle de la carte ; puis ses quatre coins arrondis,
    // chacun sous découpe et repeint du fond d'abord, pour que ses bords lissés ne se mélangent pas à ceux de la phase d'avant.
    void RedrawChoiceFrame(const ZoneGrid &grid, size_t index, const ZoneStyle &style)
    {
        const ZoneRect frame = grid.ChoiceFrameAt(index);
        const int stroke = ZoneGrid::ChoiceFrameStroke;
        const int corner = choiceFrameRadius;
        const int right = frame.x + frame.width;
        const int bottom = frame.y + frame.height;
        const uint32_t color = style.choiceMark ? style.choiceMark->color : style.card;
        for (int y : {frame.y, bottom - stroke})
            lcd.fillRect(frame.x + corner, y, frame.width - 2 * corner, stroke, color);
        for (int x : {frame.x, right - stroke})
            lcd.fillRect(x, frame.y + corner, stroke, frame.height - 2 * corner, color);
        for (int y : {frame.y, bottom - corner})
            for (int x : {frame.x, right - corner})
            {
                lcd.setClipRect(x, y, corner, corner);
                lcd.fillRect(x, y, corner, corner, Palette::Background);
                DrawCard(grid, style, index);
            }
        lcd.clearClipRect();
    }

    // Le point unique de choix de la police de la taille `size` (0 = 48 px, 1 = 38 px, 2 = 30 px) : le VLW lissé (8 bits d'alpha, 233 glyphes, avances du GFXfont, décision #141).
    // `loadFont` relit l'en-tête du tableau en flash et alloue cinq petites tables (PSRAM d'abord), le tout libéré par le `loadFont` ou le `setFont` suivant. Le dessin
    // enchaîne les tailles par texte, pas par glyphe : on ne recharge que si la taille change. Si le chargement échoue, repli sur le GFXfont 1 bit de la même taille.
    void UseFont(int size)
    {
        if (loadedSmoothFont == size)
            return;
        loadedSmoothFont = lcd.loadFont(smoothFonts[size]) ? size : -1;
        if (loadedSmoothFont < 0)
            lcd.setFont(fonts[size]);
    }

    void Show(const TopBar &topBar, const ColoredText &text)
    {
        lcd.fillScreen(Palette::Background); // efface l'écran (pas d'empilement)
        DrawTopBar(topBar);
        DrawTextIn(text, 0, topBarHeight, lcd.width(), lcd.height() - topBarHeight);
    }

    // L'écran du titre d'une question (US-FW-011 CA-1, décision #129 S6) : sous le bandeau du haut, la pastille « Question N » (or, texte en encre, coins ronds) au-dessus du titre blanc centré ; le groupe est
    // centré en hauteur dans la dalle, les positions viennent de `QuestionTitleLayout`.
    void ShowQuestionTitle(const TopBar &topBar, const QuestionTitleScreen &screen)
    {
        const int bandTop = ClearAndDrawTopBar(topBar);
        const QuestionTitleLayout layout(measurer, lcd.width(), lcd.height() - bandTop);
        const QuestionTitlePlacement placement = layout.Place(screen.label, screen.title);
        const ZoneRect &pill = placement.pill;
        lcd.fillRoundRect(pill.x, bandTop + pill.y, pill.width, pill.height, pill.height / 2, Palette::Gold);
        UseFont(placement.pillFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(Palette::Ink);
        lcd.setTextDatum(middle_center);
        lcd.drawString(screen.label.c_str(), pill.x + pill.width / 2, bandTop + pill.y + pill.height / 2);
        DrawTextIn(screen.title, placement.title.x, bandTop + placement.title.y, placement.title.width, placement.title.height);
    }

    // « Trop tard » (US-FW-011 CA-9, US-FW-012 CA-12, décision #128 Q3) : sous le bandeau du haut, l'en-tête de 60 px avec son trait (comme l'écran d'ouverture), puis le groupe de l'anneau vide et du libellé en 48 px,
    // centré dans la bande restante (360 px avec le bandeau du haut). Ni zones ni chrono.
    void ShowTimeUp(const TopBar &topBar, const TimeUpScreen &screen)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawRuledHeader(screen.headerText, headerTop);
        const int areaTop = HeaderBand::Bottom;
        DrawTimeUpGroup(screen.text, areaTop, lcd.height() - areaTop, false);
    }

    // L'anneau vide et le libellé en 48 px sous lui, le groupe centré dans la bande (areaTop, areaHeight). `dimmed` : la coupure, chaque teinte estompée, à la même place que l'écran vivant.
    void DrawTimeUpGroup(const std::string &text, int areaTop, int areaHeight, bool dimmed)
    {
        DrawRingAndTitle(areaTop + (areaHeight - timeUpStackHeight) / 2, text, Palette::Pink, dimmed);
    }

    // L'anneau vide de `Ring::Diameter` dont le haut est à `stackTop`, puis le titre en 48 px blanc dans sa boîte de `titleBoxHeight` sous lui, centrés sur la largeur de la dalle : le début commun de la pile de « Hors jeu », de « Trop tard » et de D3 et D4.
    // Rend l'ordonnée du centre de l'anneau. Laisse la police et la couleur du titre : l'appelant les change s'il dessine d'autres textes.
    int DrawRingAndTitle(int stackTop, const std::string &title, uint32_t ringColor, bool dimmed = false)
    {
        const int centerX = lcd.width() / 2;
        const int ringCenterY = stackTop + Ring::Diameter / 2;
        DrawRing(centerX, ringCenterY, ringColor, dimmed);
        lcd.setTextSize(1);
        lcd.setTextDatum(middle_center);
        UseFont(0);
        lcd.setTextColor(Palette::DimmedIf(Palette::White, dimmed));
        lcd.drawString(title.c_str(), centerX, stackTop + Ring::Diameter + stackGap + titleBoxHeight / 2);
        return ringCenterY;
    }

    // « Hors jeu » : la pile commune, avec le symbole marche/arrêt dans l'anneau.
    void ShowOutOfGame(const TopBar &topBar, const OutOfGameScreen &screen)
    {
        const int ringCenterY = DrawRingStack(topBar, screen.title, {screen.cause, screen.wayOut}, Palette::Pink);
        DrawPowerSymbol(lcd.width() / 2, ringCenterY);
    }

    // « Connexion refusée » (US-FW-015 CA-13) : la même pile, avec un cadenas dans l'anneau.
    void ShowLoginRefused(const TopBar &topBar, const LoginRefusedScreen &screen)
    {
        const int ringCenterY = DrawRingStack(topBar, screen.title, {screen.cause, screen.wayOut}, Palette::Pink);
        DrawPadlock(lcd.width() / 2, ringCenterY);
    }

    // L'écran d'appairage (US-FW-024 CA-8) : fond violet, bandeau du haut, puis une pile de trois lignes centrée dans le reste de la dalle : le titre blanc et le nom du buzzer or en 48 px,
    // la consigne lavande en 38 px ; les boîtes et l'écart de la pile de « Hors jeu ».
    void ShowPairing(const TopBar &topBar, const PairingScreen &screen)
    {
        const int bandTop = ClearAndDrawTopBar(topBar);
        const int stackHeight = 2 * titleBoxHeight + lineBoxHeight + 2 * stackGap;
        const int titleTop = bandTop + (lcd.height() - bandTop - stackHeight) / 2;
        const int nameTop = titleTop + titleBoxHeight + stackGap;
        const int instructionTop = nameTop + titleBoxHeight + stackGap;
        DrawCenteredLine(screen.title, 0, Palette::White, titleTop + titleBoxHeight / 2);
        DrawCenteredLine(screen.buzzerName, 0, Palette::Gold, nameTop + titleBoxHeight / 2);
        DrawCenteredLine(screen.instruction, 1, Palette::Lavender, instructionTop + lineBoxHeight / 2);
    }

    // Une ligne centrée sur la largeur de la dalle et sur `centerY`, dans la taille `fontSize`.
    void DrawCenteredLine(const std::string &line, int fontSize, uint32_t color, int centerY)
    {
        UseFont(fontSize);
        lcd.setTextSize(1);
        lcd.setTextDatum(middle_center);
        lcd.setTextColor(color);
        lcd.drawString(line.c_str(), lcd.width() / 2, centerY);
    }

    // D6 (US-FW-022 CA-5, CA-6) : fond violet, bandeau du haut, puis « Configuration » en Oswald 48 blanc et la carte blanche du QR (coins de 20 px), sur une ligne centrée (`ConfigurationLayout`).
    // Le QR est celui de `qrcode` (LovyanGFX 1.3.0) dans le carré de 248 px de la carte : modules noirs sur blanc, niveau de correction bas, plus petite version qui contient la chaîne,
    // module entier centré dans le carré. Sans chaîne (CA-2) : le titre seul, centré comme un écran de texte. Ni engrenage, ni anneau, ni couleur (constat 6).
    void ShowConfiguration(const TopBar &topBar, const ConfigurationScreen &screen)
    {
        if (!screen.qrText)
        {
            Show(topBar, ColoredText(screen.title));
            return;
        }
        const int bandTop = ClearAndDrawTopBar(topBar);
        const ConfigurationPlacement placement = ConfigurationLayout(measurer, lcd.width(), lcd.height() - bandTop).Place(screen.title);
        UseFont(ConfigurationLayout::TitleFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(Palette::White);
        lcd.setTextDatum(middle_left);
        lcd.drawString(screen.title.c_str(), placement.titleX, bandTop + placement.titleCenterY);
        const ZoneRect &card = placement.card;
        lcd.fillSmoothRoundRect(card.x, bandTop + card.y, card.width, card.height, ConfigurationLayout::CardRadius, Palette::White);
        const ZoneRect &qr = placement.qr;
        lcd.qrcode(screen.qrText->c_str(), qr.x, bandTop + qr.y, qr.width, 1);
    }

    // D4 et D3 (US-FW-019 CA-8, US-FW-010 CA-4, décision #128) : la pile de « Hors jeu » avec une seule ligne, en lavande, sous le titre ; l'anneau or `#ffd23f`, et dedans l'horloge ou le triangle de lecture (`WaitingSymbol`).
    void ShowWaiting(const TopBar &topBar, const WaitingScreen &screen)
    {
        const int ringCenterY = DrawRingStack(topBar, screen.title, {screen.subtitle}, Palette::Gold);
        DrawSymbolOf(screen.symbol, lcd.width() / 2, ringCenterY);
    }

    // D5 (US-FW-019 CA-8, décision #137 D4) : fond violet, bandeau du haut, puis la pile de D4 sans l'anneau, centrée dans le reste de la dalle (`DrawGameIntroStack`) ; ni anneau, ni capsule, ni horloge.
    void ShowGameIntro(const TopBar &topBar, const GameIntroScreen &screen)
    {
        DrawGameIntroStack(ClearAndDrawTopBar(topBar), screen, false);
    }

    // Le nom du quiz en blanc, puis, `stackGap` dessous, « N questions » en 38 px lavande dans sa boîte de `lineBoxHeight`, la pile centrée dans la bande qui va de `areaTop` à la fin de la dalle :
    // `GameIntroLayout` place l'une et l'autre. Le nom est dans la plus grande taille qui garde chaque mot entier (US-FW-008 CA-2, CA-3) : 48 px sur une ou, au pire (40 « W », coupés à la lettre), deux lignes,
    // sans rognage ; un seul mot trop large pour 48 px, en 38 px. `DrawTextIn` reprend la même mise en page : la boîte a la hauteur des lignes de la taille dessinée, l'écart de 24 px est gardé.
    // `dimmed` : la coupure, chaque teinte estompée, à la même place que l'écran vivant (pas de saut) ; la pile (202 px au pire pour les 40 caractères que le hub envoie, US-008 CA-3 : 40 « W ») ne touche pas le bandeau rouge, qui s'arrête à y 120.
    // La borne laissée au nom par `GameIntroLayout` est plus haute (326 px, pile de 400 px) : seul un nom au-delà de ces 40 caractères, d'une pile de plus de 300 px, passerait sous ce bandeau.
    void DrawGameIntroStack(int areaTop, const GameIntroScreen &screen, bool dimmed)
    {
        static_assert(GameIntroLayout::NameCountGap == stackGap && GameIntroLayout::CountBoxHeight == lineBoxHeight, "D5 reprend l'écart et la boîte de ligne de la pile de D4");
        const GameIntroPlacement placement = GameIntroLayout(measurer, lcd.width(), lcd.height() - areaTop).Place(screen.quizName);
        DrawTextIn(screen.quizName, placement.name.x, areaTop + placement.name.y, placement.name.width, placement.name.height, Palette::DimmedIf(Palette::White, dimmed));

        UseFont(1);
        lcd.setTextSize(1);
        lcd.setTextDatum(middle_center);
        lcd.setTextColor(Palette::DimmedIf(Palette::Lavender, dimmed));
        lcd.drawString(screen.questionCountLabel.c_str(), lcd.width() / 2, areaTop + placement.countCenterY);
    }

    // Fond violet, bandeau du haut, puis la pile centrée dans le reste de la dalle (`DrawCenteredStack`) : l'anneau vide de la couleur `ringColor`, le titre en 48 px blanc, puis une ligne en 38 px lavande (décision #128 Q5)
    // par élément de `lines` (la cause et la sortie de « Hors jeu » ; le sous-titre de D3 et D4). Rend l'ordonnée du centre de l'anneau : le symbole s'y dessine ensuite.
    int DrawRingStack(const TopBar &topBar, const std::string &title, const std::vector<std::string> &lines, uint32_t ringColor)
    {
        lcd.fillScreen(Palette::Background);
        DrawTopBar(topBar);
        return DrawCenteredStack(topBarHeight, title, lines, ringColor);
    }

    // La pile de l'anneau (anneau, titre, lignes) centrée dans la bande qui va de `areaTop` à la fin de la dalle ; rend l'ordonnée du centre de l'anneau. `dimmed` : la coupure, chaque teinte estompée.
    int DrawCenteredStack(int areaTop, const std::string &title, const std::vector<std::string> &lines, uint32_t ringColor, bool dimmed = false)
    {
        const int stackHeight = Ring::Diameter + stackGap + titleBoxHeight + static_cast<int>(lines.size()) * (stackGap + lineBoxHeight);
        const int stackTop = areaTop + (lcd.height() - areaTop - stackHeight) / 2;
        const int centerX = lcd.width() / 2;
        const int ringCenterY = DrawRingAndTitle(stackTop, title, ringColor, dimmed);

        UseFont(1);
        lcd.setTextColor(Palette::DimmedIf(Palette::Lavender, dimmed));
        int lineTop = stackTop + Ring::Diameter + stackGap + titleBoxHeight + stackGap;
        for (const std::string &line : lines)
        {
            lcd.drawString(line.c_str(), centerX, lineTop + lineBoxHeight / 2);
            lineTop += lineBoxHeight + stackGap;
        }
        return ringCenterY;
    }

    // Le symbole dans l'anneau de `kind` : le haut-parleur de « Écoute bien ! » (US-FW-020 CA-2), ou l'horloge et le triangle de lecture de D3 et D4 (un `WaitingSymbol::Shape` de trois points).
    void DrawSymbolOf(WaitingSymbol::Kind kind, int centerX, int centerY, bool dimmed = false)
    {
        if (kind == WaitingSymbol::Kind::Speaker)
            DrawSpeakerSymbol(centerX, centerY, dimmed);
        else
            DrawWaitingSymbol(centerX, centerY, WaitingSymbol::ShapeOf(kind), dimmed);
    }

    // Le haut-parleur or de « Écoute bien ! » (`WaitingSymbol::Speaker`, points relatifs au centre de l'anneau) : le caisson plein et le cône plein, cernés d'un pinceau rond de `BodyStroke` pour arrondir leurs angles, puis les deux ondes,
    // chacune une ligne brisée de trois points au pinceau rond de `WaveStroke`. `dimmed` : la coupure, l'or estompé.
    void DrawSpeakerSymbol(int centerX, int centerY, bool dimmed)
    {
        const uint32_t gold = Palette::DimmedIf(Palette::Gold, dimmed);
        const auto &box = WaitingSymbol::Speaker::Box;
        const auto &cone = WaitingSymbol::Speaker::Cone;
        lcd.fillRect(centerX + box[0].x, centerY + box[0].y, box[1].x - box[0].x, box[1].y - box[0].y, gold);
        lcd.fillTriangle(centerX + cone[0].x, centerY + cone[0].y, centerX + cone[1].x, centerY + cone[1].y, centerX + cone[2].x, centerY + cone[2].y, gold);
        lcd.fillTriangle(centerX + cone[0].x, centerY + cone[0].y, centerX + cone[2].x, centerY + cone[2].y, centerX + cone[3].x, centerY + cone[3].y, gold);
        const int bodyBrush = WaitingSymbol::Speaker::BodyStroke / 2;
        const std::array<WaitingSymbol::Point, 6> outline = {{box[0], {box[1].x, box[0].y}, cone[1], cone[2], {box[1].x, box[1].y}, {box[0].x, box[1].y}}};
        for (size_t i = 0; i < outline.size(); ++i)
        {
            const WaitingSymbol::Point &from = outline[i];
            const WaitingSymbol::Point &to = outline[(i + 1) % outline.size()];
            BrushSegment(static_cast<float>(centerX + from.x), static_cast<float>(centerY + from.y), static_cast<float>(centerX + to.x), static_cast<float>(centerY + to.y), bodyBrush, gold);
        }
        const int waveBrush = WaitingSymbol::Speaker::WaveStroke / 2;
        for (const std::array<WaitingSymbol::Point, 3> &wave : WaitingSymbol::Speaker::Waves)
        {
            for (size_t i = 0; i + 1 < wave.size(); ++i)
                BrushSegment(static_cast<float>(centerX + wave[i].x), static_cast<float>(centerY + wave[i].y), static_cast<float>(centerX + wave[i + 1].x), static_cast<float>(centerY + wave[i + 1].y), waveBrush, gold);
        }
    }

    // Le symbole de D3 et D4, or, au pinceau rond de `strokeWidth` (une ligne brisée ouverte, ou un polygone plein cerné du même trait), les points relatifs au centre de l'anneau.
    // `dimmed` : la coupure, l'or estompé.
    void DrawWaitingSymbol(int centerX, int centerY, const WaitingSymbol::Shape &shape, bool dimmed = false)
    {
        const uint32_t gold = Palette::DimmedIf(Palette::Gold, dimmed);
        const std::array<WaitingSymbol::Point, 3> &points = shape.points;
        const int brushRadius = shape.strokeWidth / 2;
        if (shape.filled)
            lcd.fillTriangle(centerX + points[0].x, centerY + points[0].y, centerX + points[1].x, centerY + points[1].y, centerX + points[2].x, centerY + points[2].y, gold);
        const size_t edgeCount = shape.filled ? points.size() : points.size() - 1;
        for (size_t i = 0; i < edgeCount; ++i)
        {
            const WaitingSymbol::Point &from = points[i];
            const WaitingSymbol::Point &to = points[(i + 1) % points.size()];
            BrushSegment(static_cast<float>(centerX + from.x), static_cast<float>(centerY + from.y), static_cast<float>(centerX + to.x), static_cast<float>(centerY + to.y), brushRadius, gold);
        }
    }

    // L'anneau de 128 px (trait de 9 px), de la couleur `ringColor` (rose `#ff8fa6` pour « Hors jeu », « Connexion refusée » et « Trop tard », or `#ffd23f` pour D3 et D4), dessiné au pinceau plein (deux disques, le second de la couleur du fond), sans dépendre du sens des angles de `fillArc`.
    void DrawRing(int centerX, int centerY, uint32_t ringColor, bool dimmed = false)
    {
        lcd.fillCircle(centerX, centerY, Ring::Diameter / 2, Palette::DimmedIf(ringColor, dimmed));
        lcd.fillCircle(centerX, centerY, Ring::InnerRadius, Palette::Background);
    }

    // Le symbole marche/arrêt de la maquette `fail-02-out.html` (viewBox 36, échelle 128/36) : un arc ouvert en haut (rayon 29 px, centre 3 px sous
    // celui de l'anneau, ouverture de 86°) et une barre verticale de 30 px qui part du haut du centre ; même trait que l'anneau, bouts ronds.
    // Dessinés au pinceau rond (des disques), sans dépendre du sens des angles de `fillArc`.
    void DrawPowerSymbol(int centerX, int centerY)
    {
        const uint32_t ringColor = Palette::Pink;
        const int brushRadius = Ring::Stroke / 2;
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
        lcd.fillRect(centerX - brushRadius, barTop, Ring::Stroke, centerY - barTop, ringColor);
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
            Brush(centerX - padlockShackleLegX, y, brushRadius, Palette::Pink);
            Brush(centerX + padlockShackleLegX, y, brushRadius, Palette::Pink);
        }
        const float degreesToRadians = 3.14159265f / 180.0f;
        for (float degrees = -90.0f; degrees <= 90.0f; degrees += 1.0f)
        {
            const float radians = degrees * degreesToRadians;
            Brush(centerX + padlockShackleLegX * sinf(radians), legTop - padlockShackleLegX * cosf(radians), brushRadius, Palette::Pink);
        }
        lcd.fillRoundRect(centerX - padlockBodyWidth / 2, centerY + padlockBodyTop, padlockBodyWidth, padlockBodyHeight, padlockBodyRadius, Palette::Pink);
    }

    // Le nom du joueur à gauche, « Buzz’O’Live » au centre, la liaison à droite, sur le fond `#25107f` sans trait (US-FW-009 CA-6) ; en petite police, sur une seule ligne.
    // Un nom plus large que la colonne de gauche est tronqué par « … » avant d'être dessiné (US-FW-009 CA-5, `TopBarName`) : il ne touche pas le titre.
    // Quand le joueur a une couleur, une pastille pleine de cette couleur est devant le nom, contre la marge, centrée en hauteur comme lui (US-FW-009 CA-9, `TopBarName::NameLeft`) ;
    // comme le nom, elle n'est pas atténuée sur l'écran de coupure.
    // La taille mesurée est celle de la police choisie ci-dessous (`GfxFonts::Oswald30`, Oswald 30 px).
    void DrawTopBar(const TopBar &topBar)
    {
        const int barFontSize = GfxFonts::Oswald30;
        lcd.fillRect(0, 0, lcd.width(), topBarHeight, Palette::TopBar);
        const int middle = (topBarHeight - 1) / 2;
        // Un `fillSmoothCircle` de rayon r couvre 2r + 1 px : la pastille de 18 px est un `fillSmoothRoundRect` carré aux coins de 9 px.
        if (topBar.playerColor)
            lcd.fillSmoothRoundRect(TextArea::Margin, middle - TopBarName::DotDiameter / 2, TopBarName::DotDiameter, TopBarName::DotDiameter, TopBarName::DotDiameter / 2, *topBar.playerColor);
        UseFont(barFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(Palette::White);
        lcd.setTextDatum(middle_left);
        const std::string shownName = TopBarName::Fit(measurer, barFontSize, topBar, lcd.width());
        lcd.drawString(shownName.c_str(), TopBarName::NameLeft(topBar), middle);
        lcd.setTextDatum(middle_center);
        lcd.drawString(TopBarName::Title, lcd.width() / 2, middle);
        DrawLinkIcon(topBar.linkCut);
    }

    // Un point du pinceau rond : le trait de l'icône est une suite de disques (comme `DrawPowerRing`), sans dépendre du sens des angles de `fillArc`.
    void Brush(float x, float y, int radius, uint32_t color)
    {
        lcd.fillCircle(static_cast<int>(lroundf(x)), static_cast<int>(lroundf(y)), radius, color);
    }

    // Un trait droit de (x0, y0) à (x1, y1) au pinceau rond, d'un point par pixel de long.
    void BrushSegment(float x0, float y0, float x1, float y1, int radius, uint32_t color)
    {
        const int steps = static_cast<int>(lroundf(hypotf(x1 - x0, y1 - y0))) + 1;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / steps;
            Brush(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, radius, color);
        }
    }

    // La coche de la maquette (`M4 12.5l5 5L20 6.5`, viewBox 24) sur `checkSize` px, dont le bord gauche est à `left`, centrée sur `middleY`.
    void DrawCheck(int left, int middleY, uint32_t color)
    {
        const float scale = static_cast<float>(checkSize) / 24;
        const float originX = static_cast<float>(left);
        const float originY = static_cast<float>(middleY) - checkSize / 2.0f;
        BrushSegment(originX + 4 * scale, originY + 12.5f * scale, originX + 9 * scale, originY + 17.5f * scale, checkBrushRadius, color);
        BrushSegment(originX + 9 * scale, originY + 17.5f * scale, originX + 20 * scale, originY + 6.5f * scale, checkBrushRadius, color);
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
    // trois arcs et un point. « Liée » : blanche. « Coupée » : arcs et point atténués à 55 % (`colorWaves`), barrée d'un trait plein, en rose `#ff8fa6`
    // (US-FW-009 CA-8 dit « rouge » ; la maquette et la géométrie de US-FW-015 donnent ce rose aux icônes).
    void DrawLinkIcon(bool cut)
    {
        const float scale = 1.5f;
        const float originX = static_cast<float>(lcd.width() - TextArea::Margin) - 24 * scale;
        const float originY = (static_cast<float>(topBarHeight - 1) - 18 * scale) / 2;
        const uint32_t strongColor = cut ? Palette::Pink : Palette::White;
        const uint32_t waveColor = cut ? colorWaves : Palette::White;
        const int waveRadius = 2;
        BrushQuadratic(originX, originY, scale, 2, 6.5f, 12, -1.5f, 22, 6.5f, waveRadius, waveColor);
        BrushQuadratic(originX, originY, scale, 5.5f, 10.5f, 12, 5, 18.5f, 10.5f, waveRadius, waveColor);
        BrushQuadratic(originX, originY, scale, 9, 14, 12, 11.5f, 15, 14, waveRadius, waveColor);
        Brush(originX + 12 * scale, originY + 16.6f * scale, waveRadius, waveColor);
        if (!cut)
            return;
        BrushSegment(originX + scale * 3, originY + scale * 1.5f, originX + scale * 21, originY + scale * 17, 2, strongColor);
    }

    // Le podium : fond violet, bandeau du haut, l'en-tête centré à 30 px sur `#4a27d6` (800 × 60 px, sans trait), puis les colonnes (US-FW-018 CA-9). La bande de 100 px du bas reste vide.
    void ShowPodium(const TopBar &topBar, const PodiumScreen &screen)
    {
        ClearAndDrawTopBar(topBar);
        DrawHeaderBand(topBarHeight);
        DrawTextIn(screen.title, 0, topBarHeight, lcd.width(), podiumHeaderHeight);
        DrawPodiumColumns(screen.rows, false);
    }

    // Les colonnes posées par `PodiumLayout`, estompées à la coupure (`dimmed`) : la marche aux coins hauts arrondis de la couleur de sa place (or, argent, orange), le rang en encre
    // au centre de la marche, le score en or puis le nom en blanc au-dessus, centrés, et la couronne en or au-dessus du nom de la première.
    void DrawPodiumColumns(const std::vector<RankingRow> &rows, bool dimmed)
    {
        for (const PodiumColumn &column : podiumLayout.Compute(rows))
        {
            DrawStep(column, dimmed);
            DrawTextIn(column.score, column.x, column.scoreTop, column.width, PodiumLayout::ScoreBoxHeight, Palette::DimmedIf(Palette::Gold, dimmed));
            DrawTextIn(column.name, column.x, column.nameTop, column.width, PodiumLayout::NameBoxHeight, Palette::DimmedIf(Palette::White, dimmed));
            if (column.crowned)
                DrawCrown(column.x + column.width / 2, column.crownTop, Palette::DimmedIf(Palette::Gold, dimmed));
        }
    }

    // `fillRoundRect` arrondit les quatre coins : la marche est dessinée plus haute du rayon, puis le pied est recouvert de la couleur du fond sous la ligne des marches.
    void DrawStep(const PodiumColumn &column, bool dimmed)
    {
        lcd.fillRoundRect(column.x, column.stepTop, column.width, column.stepHeight + stepCornerRadius, stepCornerRadius, Palette::DimmedIf(column.stepColor, dimmed));
        lcd.fillRect(column.x, PodiumLayout::BandBottom, column.width, stepCornerRadius, Palette::Background);
        UseFont(podiumRankFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(Palette::DimmedIf(Palette::Ink, dimmed));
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

    // Le classement intermédiaire : fond violet, bandeau du haut, l'en-tête centré à 30 px sur `#4a27d6` (800 × 60 px, sans trait, comme celui du podium), puis les lignes (US-FW-017 CA-9).
    void ShowRanking(const TopBar &topBar, const RankingScreen &screen)
    {
        ClearAndDrawTopBar(topBar);
        DrawHeaderBand(topBarHeight);
        DrawTextIn(screen.title, 0, topBarHeight, lcd.width(), HeaderBand::Height);
        DrawRankingRows(screen, false);
    }

    // Les lignes posées par `RankingLayout`, estompées à la coupure (`dimmed`) : le fond de ligne translucide aux coins de 16 px, le cercle de rang (or, argent, orange ou neutre) avec le rang du hub en encre ou en blanc,
    // le nom en blanc à gauche et le score en or à droite, tout en 30 px. Les formes sont lissées (`fillSmooth...`, décision #139).
    void DrawRankingRows(const RankingScreen &screen, bool dimmed)
    {
        UseFont(rankingFontSize);
        lcd.setTextSize(1);
        for (const RankingRowBox &row : rankingLayout.Compute(screen))
        {
            lcd.fillSmoothRoundRect(row.x, row.top, row.width, row.height, rankingRowRadius, Palette::DimmedIf(Palette::RankingRow, dimmed));
            // Un `fillSmoothCircle` de rayon r couvre 2r + 1 px : le cercle de 34 px est un `fillSmoothRoundRect` carré aux coins de 17 px.
            const int circleRadius = RankingLayout::CircleDiameter / 2;
            lcd.fillSmoothRoundRect(row.circleCenterX - circleRadius, row.circleCenterY - circleRadius, RankingLayout::CircleDiameter, RankingLayout::CircleDiameter, circleRadius, Palette::DimmedIf(row.circleColor, dimmed));
            const int middleY = row.top + row.height / 2;
            lcd.setTextColor(Palette::DimmedIf(row.rankColor, dimmed));
            lcd.setTextDatum(middle_center);
            lcd.drawString(row.rank.c_str(), row.circleCenterX, middleY);
            lcd.setTextColor(Palette::DimmedIf(Palette::White, dimmed));
            lcd.setTextDatum(middle_left);
            lcd.drawString(row.name.c_str(), row.nameX, middleY);
            lcd.setTextColor(Palette::DimmedIf(Palette::Gold, dimmed));
            lcd.setTextDatum(middle_right);
            lcd.drawString(row.score.c_str(), row.scoreRight, middleY);
        }
    }

    // La coupure : fond violet, bandeau du haut (liaison barrée), le dernier écran atténué sous le bandeau rouge, puis le bandeau.
    // Quand la coupure est déjà à l'écran (`bannerOnly`), seul le bandeau est repeint : ni le bandeau du haut ni le contenu n'ont changé.
    void ShowConnectionLost(const TopBar &topBar, const ConnectionLostScreen &screen)
    {
        if (!screen.bannerOnly)
        {
            lcd.fillScreen(Palette::Background);
            DrawTopBar(topBar);
            DrawDimmed(screen.dimmed);
        }
        DrawLostBanner(screen);
    }

    // Le dernier écran, redessiné estompé (chaque teinte à 40 % sur le fond : le blanc devient `#977ee5`, US-FW-015 CA-11) sous le bandeau du haut et celui de coupure (de y 120 à la fin de la dalle) : le texte plein écran,
    // ou les propositions à leur place (zone en évidence : or et encre estompés, sans cadre rouge), ou les colonnes du podium sans leur en-tête, ou les lignes du classement intermédiaire, ou le titre d'un écran de rapidité,
    // seul, dans la zone de 800 x 280 px de l'écran vivant (US-FW-015 CA-2, décision #115), ou la réponse attendue d'un résultat de rapidité, seule, dans la zone de 800 x 300 px de l'écran vivant (`SpeedResultScreen::AnswerTop`, y 180 : décision #118 Q2). Le texte d'en-tête d'un résultat n'est pas redessiné : le bandeau rouge prend la place de l'en-tête.
    void DrawDimmed(const DimmedScreen &dimmed)
    {
        const int top = ConnectionLostScreen::DimmedTop; // sous le bandeau du haut et le bandeau rouge : y 120, le haut de la zone du titre de l'écran vivant
        const int height = lcd.height() - top;
        const uint32_t dimmedWhite = Palette::DimmedWhite;
        if (!dimmed.podium.empty())
            DrawPodiumColumns(dimmed.podium, true);
        else if (dimmed.ranking)
            DrawRankingRows(*dimmed.ranking, true); // les lignes à leur place de l'écran vivant (sous y 128), sous le bandeau rouge qui s'arrête à y 120 : pas de saut
        else if (!dimmed.zoneTexts.empty())
            DrawZones(ZoneGrid(lcd.width(), top, height), dimmed.zoneTexts, ZoneMarks{dimmed.highlightedZone}, true); // la zone retenue en or estompé, vote ou résultat (dette), sans marque
        else if (dimmed.gameIntro)
            DrawGameIntroStack(topBarHeight, *dimmed.gameIntro, true); // D5 à la place de l'écran vivant, centrée sous le bandeau du haut seul, sans recentrage sous le bandeau rouge : pas de saut
        else if (dimmed.waiting)
            DrawDimmedWaiting(*dimmed.waiting); // la pile de D3 et D4 à la place de l'écran vivant, sans recentrage sous le bandeau rouge : pas de saut
        else if (dimmed.timeUp)
            DrawTimeUpGroup(dimmed.text, top, height, true); // l'anneau vide et le libellé, dans la bande de l'écran vivant (sous l'en-tête de 60 px, remplacé par le bandeau rouge) : pas de saut
        else if (!dimmed.text.empty())
            DrawTextIn(dimmed.text, 0, top, lcd.width(), height, dimmedWhite);
        else if (!dimmed.title.empty())
            DrawTextIn(dimmed.title, 0, top, lcd.width(), DimmedScreen::TitleZoneHeight, dimmedWhite); // la zone du titre de l'écran vivant, sans recentrage dans la bande
        else if (!dimmed.answer.empty())
            DrawTextIn(dimmed.answer, 0, SpeedResultScreen::AnswerTop, lcd.width(), lcd.height() - SpeedResultScreen::AnswerTop, dimmedWhite); // la zone de la réponse de l'écran vivant (y 180, 800 x 300 px), sous le bandeau rouge ; le libellé n'est pas redessiné
    }

    // D3 et D4 à la coupure (US-FW-015 CA-2, décision #135) : la pile de `ShowWaiting` (anneau or, symbole, titre, sous-titre), chaque teinte estompée. La pile est centrée dans la bande sous le bandeau du haut seul (`topBarHeight`),
    // comme sur l'écran vivant, et non sous le bandeau rouge : l'anneau reste à y 126 à 254 (centre (400, 190)), le titre et le sous-titre à leur place. Le bandeau rouge (y 60 à 120) est peint ensuite et ne la touche pas (6 px d'écart).
    void DrawDimmedWaiting(const WaitingScreen &waiting)
    {
        const int ringCenterY = DrawCenteredStack(topBarHeight, waiting.title, {waiting.subtitle}, Palette::Gold, true);
        DrawSymbolOf(waiting.symbol, lcd.width() / 2, ringCenterY, true);
    }

    // Le bandeau rouge de 800 × 60 px à y 60 : « Connexion perdue » à gauche (x 10), « Tentative N/3 » puis trois points de 16 px espacés de 8 px
    // à droite (N pleins, les autres en contour), le tout en 38 px blanc.
    void DrawLostBanner(const ConnectionLostScreen &screen)
    {
        lcd.fillRect(0, topBarHeight, lcd.width(), ConnectionLostScreen::BannerHeight, Palette::Red);
        const int middle = topBarHeight + ConnectionLostScreen::BannerHeight / 2;
        DrawLeftAlignedBandText(screen.title, middle);

        const int radius = attemptDotDiameter / 2;
        const int dotsWidth = screen.attemptCount * attemptDotDiameter + (screen.attemptCount - 1) * attemptDotGap;
        const int dotsLeft = lcd.width() - TextArea::Margin - dotsWidth;
        for (int i = 0; i < screen.attemptCount; ++i)
        {
            const int centerX = dotsLeft + i * (attemptDotDiameter + attemptDotGap) + radius;
            lcd.fillCircle(centerX, middle, radius, Palette::White);
            if (i >= screen.attempt)
                lcd.fillCircle(centerX, middle, radius - attemptDotOutline, Palette::Red);
        }
        lcd.setTextDatum(middle_right);
        lcd.drawString(screen.attemptLabel.c_str(), dotsLeft - attemptLabelGap, middle);
    }

    // Fond violet, puis le bandeau du haut. Rend le haut de la place du contenu : 60 px, sous le bandeau (US-FW-009 CA-7).
    int ClearAndDrawTopBar(const TopBar &topBar)
    {
        lcd.fillScreen(Palette::Background);
        DrawTopBar(topBar);
        return topBarHeight;
    }

    // L'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1, CA-5, CA-15) : sous le bandeau du haut, l'en-tête de 60 px (« Question N » à gauche ; le chrono de US-FW-012 CA-3 n'y est pas encore dessiné, voir DEBTS.md)
    // séparé de la bande par un trait, la zone du titre (800 x 280 px, texte centré) puis le pied de 80 px. Les hauteurs sont celles de `SpeedOpeningScreen`, partagées
    // avec les écrans qui porteront la même zone du titre (« À toi ! », « X a buzzé »).
    void ShowSpeedOpening(const TopBar &topBar, const SpeedOpeningScreen &screen)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawRuledHeader(screen.headerText, headerTop);
        if (screen.countdown)
            DrawCountdown(*screen.countdown);
        const int titleTop = HeaderBand::Bottom;
        DrawTextIn(screen.title, 0, titleTop, lcd.width(), SpeedOpeningScreen::TitleZoneHeight);
        DrawOpeningFooter(screen.footerText, titleTop + SpeedOpeningScreen::TitleZoneHeight);
    }

    // L'en-tête de 60 px qui commence à `top`, sur `#4a27d6` : son texte à gauche en 38 px, puis un trait de 1 px sur sa dernière ligne, qui le sépare de la bande (décision #118 : un trait
    // seulement quand rien de cadré n'est dessous, soit l'écran d'ouverture et « Buzz envoyé »). Le trait reste blanc : la décision #128 ne le retire que du bandeau du haut.
    void DrawRuledHeader(const ColoredText &text, int top)
    {
        DrawHeaderBand(top);
        DrawLeftAlignedBandText(text, top + HeaderBand::Height / 2);
        DrawHeaderRule(top);
    }

    // Le fond sobre `#4a27d6` d'une bande de 60 px qui commence à `top` : en-têtes, en-tête du podium.
    void DrawHeaderBand(int top)
    {
        lcd.fillRect(0, top, lcd.width(), HeaderBand::Height, Palette::Header);
    }

    void DrawHeaderRule(int top)
    {
        lcd.drawFastHLine(0, top + HeaderBand::Height - 1, lcd.width(), Palette::White);
    }

    // « Buzz envoyé » (US-FW-012 CA-6, CA-15, décisions #118 et #129 S7) : sous le bandeau du haut, l'en-tête de 60 px sur `#4a27d6` avec son trait, « Buzz envoyé » en or précédé d'une coche (le chrono figé de US-FW-012 CA-3 n'y est pas encore dessiné, voir DEBTS.md),
    // puis dans la bande restante le bouton enfoncé de 120 px (disque rouge plat, anneau blanc, halo or) au-dessus du libellé en 38 px lavande. Le groupe (bouton, écart, ligne du libellé) est centré sur la hauteur de la bande,
    // le bouton et le libellé sur la largeur de la dalle ; la taille du libellé (celle des pieds), l'écart et ce centrage sont des choix de session (la spec ne donne que les 120 px). Le titre n'est pas redessiné.
    void ShowBuzzSent(const TopBar &topBar, const BuzzSentScreen &screen)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawHeaderBand(headerTop);
        const int headerMiddle = headerTop + HeaderBand::Height / 2;
        DrawCheck(TextArea::Margin, headerMiddle, Palette::Gold);
        DrawLeftAlignedBandText(ColoredText{{screen.headerText, Palette::Gold}}, headerMiddle, TextArea::Margin + checkSize + checkGap);
        if (screen.countdown)
            DrawCountdown(*screen.countdown);
        DrawHeaderRule(headerTop);
        const int bandTop = HeaderBand::Bottom;
        const int labelHeight = measurer.LineHeight(BuzzSentScreen::LabelFontSize);
        const int groupHeight = BuzzSentScreen::DiscDiameter + BuzzSentScreen::DiscLabelGap + labelHeight;
        const int groupTop = bandTop + (lcd.height() - bandTop - groupHeight) / 2;
        const int centerX = lcd.width() / 2;
        DrawPressedButton(centerX, groupTop + BuzzSentScreen::DiscDiameter / 2);
        DrawFooterLabel(screen.waitingText, BuzzSentScreen::LabelFontSize, centerX, groupTop + BuzzSentScreen::DiscDiameter + BuzzSentScreen::DiscLabelGap + labelHeight / 2, middle_center, Palette::Lavender);
    }

    // Le bouton enfoncé (décision #129 S7) : le halo or, l'anneau blanc, puis le disque rouge plat, du plus grand au plus petit rayon. Pas de reflet ni d'ombre portée : c'est le bouton en relief (`DrawReliefButton`).
    void DrawPressedButton(int centerX, int centerY)
    {
        const int discRadius = BuzzSentScreen::DiscDiameter / 2;
        lcd.fillCircle(centerX, centerY, discRadius + pressedRingStroke + pressedHaloStroke, Palette::Gold);
        lcd.fillCircle(centerX, centerY, discRadius + pressedRingStroke, Palette::White);
        lcd.fillCircle(centerX, centerY, discRadius, Palette::Red);
    }

    // Le bandeau d'état de la rapidité : sous le bandeau du haut, le bandeau de 800 × 60 px portant le texte centré (le nom, tronqué par « … » s'il ne tient pas avec la partie fixe, puis
    // la partie fixe : `StatusBannerText`), la zone du titre de 800 x 280 px au même endroit que sur l'écran d'ouverture, puis le pied de 80 px s'il y en a un : « X a buzzé » laisse
    // les 80 px du bas vides. Le texte du bandeau tient sur une ligne, donc `DrawTextIn` le place en 30 px dans les 40 px utiles de la bande de 60 px (comme l'en-tête du podium).
    // `StatusBannerStyle` choisit tout : « À toi ! » or allumé en encre, titre blanc, pied lavande ; « X a buzzé » sobre, nom or, titre estompé.
    void ShowStatusBanner(const TopBar &topBar, const StatusBannerScreen &screen)
    {
        const StatusBannerStyle style = StatusBannerStyle::For(screen);
        const int bannerTop = ClearAndDrawTopBar(topBar);
        DrawStatusBannerOf(screen, bannerTop, style);
        const int titleTop = bannerTop + StatusBannerScreen::BannerHeight;
        DrawTextIn(screen.title, 0, titleTop, lcd.width(), StatusBannerScreen::TitleZoneHeight, style.title);
        if (!screen.footerText.empty())
            DrawStatusFooter(screen.footerText, titleTop + StatusBannerScreen::TitleZoneHeight, style.footer);
    }

    // Le bandeau de « À toi ! » ou de « X a buzzé » dans le style `style` (sa phase comprise) : le nom tronqué, puis la partie fixe.
    // Avec son temps (« X a buzzé », US-FW-012 CA-9, décision #246 ; « À toi ! », CA-8, décision #261) : le chrono tenu à droite du bandeau, comme dans l'en-tête ; le texte se centre et le nom se tronque dans la place à sa gauche (de 0 au bord gauche de l'anneau).
    void DrawStatusBannerOf(const StatusBannerScreen &screen, int top, const StatusBannerStyle &style)
    {
        const int textWidth = screen.countdown ? countdownLayout.Compute(*screen.countdown).region.x : lcd.width();
        DrawStatusBanner(StatusBannerText::Colored(measurer, statusBannerFontSize, screen.name, screen.text, textWidth, style.name, style.banner.text), top, style.banner, textWidth);
        if (screen.countdown)
            DrawCountdown(*screen.countdown, style.countdownOnGold);
    }

    // Le bandeau d'un résultat de rapidité peint selon le verdict et la phase de son clignotement.
    void DrawResultBanner(const SpeedResultScreen &screen, int top, BlinkPhase phase)
    {
        const BannerStyle bannerStyle = BannerStyle::For(screen.verdict, phase);
        DrawStatusBanner(ColoredText{{screen.bannerText, bannerStyle.text}}, top, bannerStyle, lcd.width());
    }

    // Le bandeau d'état de 60 px qui commence à `top` : le fond est celui de `style` (`BannerStyle`), le texte, dont chaque segment porte sa couleur, est centré en 30 px sur une ligne ; avec une coche (« Validé »),
    // le groupe coche, écart et texte est centré sur la largeur de la dalle, le texte d'une seule couleur, celle de `style`.
    // `textWidth` : la place du texte, de 0 à ce bord ; la dalle entière, sauf quand un chrono tient la droite du bandeau.
    void DrawStatusBanner(const ColoredText &banner, int top, const BannerStyle &style, int textWidth)
    {
        lcd.fillRect(0, top, lcd.width(), HeaderBand::Height, style.background);
        if (!style.check)
        {
            DrawTextIn(banner, 0, top, textWidth, HeaderBand::Height);
            return;
        }
        const std::string text = banner.Plain();
        const int groupWidth = checkSize + checkGap + measurer.Width(text, statusBannerFontSize);
        const int groupLeft = (lcd.width() - groupWidth) / 2;
        const int middleY = top + HeaderBand::Height / 2;
        DrawCheck(groupLeft, middleY, style.text);
        UseFont(statusBannerFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(style.text);
        lcd.setTextDatum(middle_left);
        lcd.drawString(text.c_str(), groupLeft + checkSize + checkGap, middleY);
    }

    // Le résultat d'une question de rapidité (US-FW-013 CA-7 à CA-9, CA-11, CA-14) : sous le bandeau du haut, le bandeau d'état de 60 px (le même dessin que celui de la rapidité, peint selon le verdict :
    // or avec une coche, rouge, ou sobre), le libellé « Bonne réponse » en lavande centré dans 800 x 60 px (30 px, une ligne), puis la réponse attendue en blanc centrée dans le reste (800 x 300 px, la plus grande taille qui tient).
    // Ni chrono, ni bouton, ni titre. Le texte du bandeau et le libellé tiennent sur une ligne en 30 px parce que `DrawTextIn` les place dans une boîte de 780 x 40 px (`SpeedResultLayoutTest`).
    void ShowSpeedResult(const TopBar &topBar, const SpeedResultScreen &screen)
    {
        const int bannerTop = ClearAndDrawTopBar(topBar);
        DrawResultBanner(screen, bannerTop, BlinkPhase::Lit);
        const int answerZoneHeight = lcd.height() - SpeedResultScreen::AnswerTop; // y 180, la zone que garde la réponse atténuée à la coupure
        const int labelTop = SpeedResultScreen::LabelTop(answerZoneHeight, TextBlockHeight(ColoredText{{screen.answer, Palette::White}}, lcd.width(), answerZoneHeight)); // le libellé juste au-dessus de la réponse
        DrawTextIn(screen.answerLabel, 0, labelTop, lcd.width(), SpeedResultScreen::LabelHeight, Palette::Lavender);
        DrawTextIn(screen.answer, 0, SpeedResultScreen::AnswerTop, lcd.width(), answerZoneHeight);
    }

    // Le pied de « À toi ! » : le libellé seul, en lavande (décision #128 Q5), sans disque, centré sur la largeur de la dalle et sur la hauteur du pied.
    void DrawStatusFooter(const std::string &label, int top, uint32_t color)
    {
        DrawFooterLabel(label, labelFontSize, lcd.width() / 2, top + StatusBannerScreen::FooterHeight / 2, middle_center, color);
    }

    // Le pied : le bouton rouge en relief à gauche du libellé, sur une ligne, le groupe centré sur la largeur de la dalle ; le bouton (anneau et ombre compris) est centré sur la hauteur du pied, le libellé sur le disque.
    void DrawOpeningFooter(const std::string &label, int top)
    {
        const int middleY = top + ReliefButton::CenterYIn(SpeedOpeningScreen::FooterHeight);
        const int groupWidth = ReliefButton::DiscDiameter + openingDiscLabelGap + measurer.Width(label, labelFontSize);
        const int groupLeft = (lcd.width() - groupWidth) / 2;
        DrawReliefButton(groupLeft + ReliefButton::DiscDiameter / 2, middleY);
        DrawFooterLabel(label, labelFontSize, groupLeft + ReliefButton::DiscDiameter + openingDiscLabelGap, middleY, middle_left);
    }

    // Le bouton en relief (décision #129 S7) : les disques de `ReliefButton::Layers`, du fond vers le dessus (ombre, anneau blanc, disque rouge, reflet), chacun à son décalage du centre du disque.
    void DrawReliefButton(int centerX, int centerY)
    {
        for (const ReliefButton::Circle &layer : ReliefButton::Layers())
            lcd.fillCircle(centerX + layer.dx, centerY + layer.dy, layer.radius, layer.color);
    }

    // Le libellé d'un pied ou celui de « Buzz envoyé », de la couleur `color` (blanc par défaut), dans la police `fontSize` (38 px pour les deux : « Appuie sur le bouton rouge » : 372 px, « Réponds à voix haute » : 293 px), ancré en (x, y) selon `datum`.
    void DrawFooterLabel(const std::string &label, int fontSize, int x, int y, lgfx::textdatum_t datum, uint32_t color = Palette::White)
    {
        UseFont(fontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(color);
        lcd.setTextDatum(datum);
        lcd.drawString(label.c_str(), x, y);
    }

    // Sous le bandeau du haut, l'en-tête de 60 px (« Question N » à gauche, le chrono à droite : US-FW-011 CA-3), puis une zone par texte en grille 2x2 dans la bande restante :
    // A en haut à gauche, B en haut à droite, C en bas à gauche, D en bas à droite (`ZoneGrid`, le même découpage que les zones tactiles de `TappableZonesScreen`).
    // Au-delà de quatre textes, les suivants ne sont pas dessinés.
    void ShowZones(const TopBar &topBar, const ZonesScreen &screen)
    {
        ShowZonesUnderHeader(topBar, screen.headerText, screen.zoneTexts, ZoneMarks{}, screen.countdown);
    }

    // La question après la réponse. Au vote, la question est déjà à l'écran : seuls la marque du choix et, à l'accusé, l'en-tête sont repeints (US-FW-011 CA-12, US-FW-016 CA-8, décision #252) ;
    // ni `fillScreen`, ni le bandeau du haut, ni l'intérieur des cartes. `RetainingScreen` en décide. La marque est repeinte allumée : c'est la phase d'un écran qui vient d'être affiché.
    void ShowMarkedZones(const TopBar &topBar, const MarkedZonesScreen &screen)
    {
        switch (screen.redraw)
        {
        case MarkedZonesRedraw::WholeScreen:
            ShowZonesUnderHeader(topBar, screen.headerText, screen.zoneTexts, MarksOf(screen), screen.countdown);
            break;
        case MarkedZonesRedraw::MarkAndHeader:
            RedrawZonesRegion(ZonesUnderHeader(), HeaderTextRegion(screen.countdown), screen, BlinkPhase::Lit);
            RedrawHighlightedZone(screen, BlinkPhase::Lit);
            break;
        case MarkedZonesRedraw::Mark:
            RedrawHighlightedZone(screen, BlinkPhase::Lit);
            break;
        }
    }

    // L'en-tête sans son chrono, qui ne change pas : tout ce qui est à sa gauche, ou toute la largeur s'il n'y en a pas.
    ZoneRect HeaderTextRegion(const std::optional<Countdown> &countdown) const
    {
        return {0, topBarHeight, countdown ? countdownLayout.Compute(*countdown).region.x : lcd.width(), HeaderBand::Height};
    }

    // La mise en page de la question, reprise par l'appui local (« Question N »), l'accusé (« Réponse enregistrée ») et le résultat d'une question à choix multiples (l'en-tête sur une ligne) :
    // mêmes bandeau du haut, en-tête de 60 px et zones de 400 x 180 px au même endroit, donc sans saut (US-FW-011 CA-12, US-FW-013 CA-5, décision #118) ; au vote la zone choisie est une carte blanche à son cadre
    // et à son étiquette, au résultat la bonne réponse est en or, les autres estompées, et la zone du joueur porte son cadre et son étiquette (US-FW-013 CA-4, `ZoneStyle`). Remplace les décisions #16 et #17 pour ces écrans.
    void ShowZonesUnderHeader(const TopBar &topBar, const ColoredText &headerText, const std::vector<std::string> &zoneTexts, const ZoneMarks &marks,
                              const std::optional<Countdown> &countdown)
    {
        const int headerTop = ClearAndDrawTopBar(topBar);
        DrawQuestionHeader(headerText, countdown, headerTop);
        DrawZones(ZonesUnderHeader(), zoneTexts, marks);
    }

    // Ce que le modèle marque sur les cartes : la zone en évidence, que c'est un choix ou la bonne réponse, la zone du joueur et la marque de sa couleur (blanche hors des dix comptes du hub).
    static ZoneMarks MarksOf(const MarkedZonesScreen &screenModel)
    {
        return {screenModel.highlightedZone, screenModel.highlightedIsChoice, screenModel.playerZone, ChoiceMark::For(screenModel.playerColor)};
    }

    // L'en-tête de 60 px qui commence à `top`, sur `#4a27d6` : son texte à gauche, sans trait (les cadres des zones en tiennent lieu, décision #118), et le chrono à droite, si l'écran en a un.
    void DrawQuestionHeader(const ColoredText &text, const std::optional<Countdown> &countdown, int top)
    {
        DrawHeaderBand(top);
        DrawLeftAlignedBandText(text, top + ZonesScreen::HeaderHeight / 2);
        if (countdown)
            DrawCountdown(*countdown);
    }

    // Le chrono (US-FW-011 CA-7), à la place de `CountdownLayout` et dans les couleurs de `CountdownStyle` : la piste de l'anneau, la part qui reste (depuis le haut, dans le sens horaire), puis « N s ».
    // `onGold` : sur le bandeau or allumé de « À toi ! », là où le blanc ne se lit pas (`CountdownStyle::OnGold`).
    void DrawCountdown(const Countdown &countdown, bool onGold = false)
    {
        constexpr float topAngle = 270.0f; // LovyanGFX compte les angles depuis la droite, dans le sens horaire
        const CountdownBox box = countdownLayout.Compute(countdown);
        const CountdownStyle style = onGold ? CountdownStyle::OnGold(countdown) : CountdownStyle::For(countdown);
        const auto drawArc = [this, &box](float sweep, uint32_t color)
        { lcd.fillArc(box.ringCenterX, box.ringCenterY, CountdownLayout::RingRadius, CountdownLayout::RingInnerRadius, topAngle, topAngle + sweep, color); };
        drawArc(360.0f, style.track);
        if (countdown.RemainingShare() > 0.0f)
            drawArc(360.0f * countdown.RemainingShare(), style.remaining);
        UseFont(countdownFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(style.remaining);
        lcd.setTextDatum(middle_right);
        lcd.drawString(box.text.c_str(), box.textRight, box.ringCenterY);
    }

    void RedrawCountdownUnderTags(const std::optional<Countdown> &countdown, const ZoneMarks &marks, BlinkPhase phase)
    {
        if (!countdown)
            return;
        const ZoneRect region = countdownLayout.Compute(*countdown).region;
        lcd.setClipRect(region.x, region.y, region.width, region.height);
        DrawHeaderBand(topBarHeight);
        DrawCountdown(*countdown);
        const ZoneGrid grid = ZonesUnderHeader();
        for (size_t i = 0; i < zoneCount; ++i)
            if (ChoiceTagOf(grid, i).Intersects(region))
                DrawChoiceTagIfMarked(grid, i, ZoneStyle::For(i, marks, false, phase));
        lcd.clearClipRect();
    }

    // Le texte d'un bandeau de 60 px (en-tête des propositions, bandeau de coupure) : 38 px, aligné à gauche (marge de 10 px, ou `left`), centré sur `middleY`, chaque morceau de sa couleur
    // (les lettres d'un résultat MCQ ne sont pas de la couleur du reste, décision #129 S3). Laisse le datum à `middle_left` : l'appelant le change s'il dessine d'autres textes.
    void DrawLeftAlignedBandText(const ColoredText &text, int middleY, int left = TextArea::Margin)
    {
        UseFont(1);
        lcd.setTextSize(1);
        lcd.setTextDatum(middle_left);
        const ColoredText drawn = text.WithoutMissingGlyphs();
        for (const TextSegment &piece : drawn.Segments())
        {
            lcd.setTextColor(piece.color);
            lcd.drawString(piece.text.c_str(), left, middleY);
            left += lcd.textWidth(piece.text.c_str());
        }
    }

    // Les zones de la question, sous le bandeau du haut et l'en-tête : le même découpage pour le dessin de l'écran et le redessin de la zone qui clignote.
    ZoneGrid ZonesUnderHeader()
    {
        const int areaTop = HeaderBand::Bottom;
        return ZoneGrid(lcd.width(), areaTop, lcd.height() - areaTop);
    }

    // Dessine les cartes de `grid`, sans effacer l'écran : la carte de chacune est calculée par `ZoneGrid` (retrait de 2 px), sa peinture par `ZoneStyle` (carte blanche, or pour la bonne réponse,
    // autres estompées, cadre du choix du joueur), la pastille et la place du texte par `ChoiceCardLayout` (une seule pastille pour les quatre cartes). `dimmedScreen` : l'écran de coupure, tout estompé.
    // Les étiquettes sont dessinées après TOUTES les cartes : celle d'une carte du bas déborde sur la carte du dessus et doit passer devant elle.
    void DrawZones(const ZoneGrid &grid, const std::vector<std::string> &zoneTexts, const ZoneMarks &marks, bool dimmedScreen = false)
    {
        const size_t shown = std::min(zoneTexts.size(), zoneCount);
        const ChoiceCardPlacement placement = PlaceChoiceCards(grid, zoneTexts, shown);
        for (size_t i = 0; i < shown; ++i)
            DrawZone(grid, placement, zoneTexts[i], ZoneStyle::For(i, marks, dimmedScreen), i);
        for (size_t i = 0; i < shown; ++i)
            DrawChoiceTagIfMarked(grid, i, ZoneStyle::For(i, marks, dimmedScreen));
    }

    // Une seule taille de pastille pour les cartes affichées : celle que `ChoiceCardLayout` choisit pour l'ensemble de leurs textes.
    ChoiceCardPlacement PlaceChoiceCards(const ZoneGrid &grid, const std::vector<std::string> &zoneTexts, size_t shown)
    {
        const ZoneRect firstZone = grid.At(0);
        return ChoiceCardLayout(measurer, firstZone.width, firstZone.height).Place(std::vector<std::string>(zoneTexts.begin(), zoneTexts.begin() + shown));
    }

    // La carte de la zone `index` : son aplat et le cadre du choix s'il y a lieu (`DrawCard`), la pastille et le texte.
    void DrawZone(const ZoneGrid &grid, const ChoiceCardPlacement &placement, const std::string &text, const ZoneStyle &style, size_t index)
    {
        const ZoneRect zone = grid.At(index);
        DrawCard(grid, style, index);
        DrawBadge(zone, placement, style);
        DrawTextIn(ColoredText{{text, style.text}}, zone.x + placement.text.x, zone.y + placement.text.y, placement.text.width, placement.text.height, LinePreference::FewestLines);
    }

    void DrawCard(const ZoneGrid &grid, const ZoneStyle &style, size_t index)
    {
        const ZoneRect frame = grid.FrameAt(index);
        lcd.fillSmoothRoundRect(frame.x, frame.y, frame.width, frame.height, cardRadius, style.card);
        if (style.choiceMark)
            DrawChoiceFrame(grid.ChoiceFrameAt(index), style.card, style.choiceMark->color);
    }

    // La pastille ronde de la carte de `zone` et sa lettre, centrée, dans la police que `ChoiceCardLayout` a choisie pour la taille de la pastille.
    void DrawBadge(const ZoneRect &zone, const ChoiceCardPlacement &placement, const ZoneStyle &style)
    {
        const ZoneRect &badge = placement.badge;
        const int radius = badge.width / 2;
        const int centerX = zone.x + badge.x + radius;
        const int centerY = zone.y + badge.y + radius;
        lcd.fillSmoothCircle(centerX, centerY, radius, style.badge);
        UseFont(placement.badgeFontSize);
        lcd.setTextSize(1);
        lcd.setTextColor(style.badgeText);
        lcd.setTextDatum(middle_center);
        lcd.drawString(std::string(1, style.letter).c_str(), centerX, centerY);
    }

    // Le cadre de 6 px du choix du joueur : un anneau de sa couleur aux coins arrondis posé sur la carte, dont l'intérieur est repeint de la couleur de la carte.
    void DrawChoiceFrame(const ZoneRect &outer, uint32_t cardColor, uint32_t frameColor)
    {
        const int stroke = ZoneGrid::ChoiceFrameStroke;
        lcd.fillSmoothRoundRect(outer.x, outer.y, outer.width, outer.height, choiceFrameRadius, frameColor);
        lcd.fillSmoothRoundRect(outer.x + stroke, outer.y + stroke, outer.width - 2 * stroke, outer.height - 2 * stroke, choiceFrameRadius - stroke, cardColor);
    }

    // La place de l'étiquette « Ton choix » de la carte `index`, la largeur du libellé calculée sans charger sa police.
    ZoneRect ChoiceTagOf(const ZoneGrid &grid, size_t index) const
    {
        return grid.ChoiceTagAt(index, measurer.Width(ChoiceMark::TagLabel, GfxFonts::Oswald30));
    }

    // L'étiquette « Ton choix » de la carte `index` si son style porte la marque : une pilule de la couleur du joueur à cheval sur le bord haut de la carte (`ZoneGrid::ChoiceTagAt`), le libellé
    // en 30 px (la plus petite police embarquée) centré dedans, de l'encre de la marque.
    void DrawChoiceTagIfMarked(const ZoneGrid &grid, size_t index, const ZoneStyle &style)
    {
        if (!style.choiceMark)
            return;
        UseFont(GfxFonts::Oswald30);
        lcd.setTextSize(1);
        const ZoneRect tag = ChoiceTagOf(grid, index);
        lcd.fillSmoothRoundRect(tag.x, tag.y, tag.width, tag.height, tag.height / 2, style.choiceMark->color);
        lcd.setTextColor(style.choiceMark->ink);
        lcd.setTextDatum(middle_center);
        lcd.drawString(ChoiceMark::TagLabel, tag.x + tag.width / 2, tag.y + tag.height / 2);
    }

    // Taille et lignes que `DrawTextIn` choisit pour ce texte (déjà filtré des glyphes absents) dans un rectangle de `width` x `height` : le seul calcul, partagé par le dessin et la mesure du bloc.
    TextLines PlaceText(const ColoredText &drawn, int width, int height, LinePreference preference)
    {
        const TextLayout layout(measurer, width - 2 * TextArea::Margin, height - 2 * TextArea::Margin);
        return layout.Compute(drawn.Plain(), preference);
    }

    // La hauteur du bloc de lignes que `DrawTextIn` dessine pour ce texte : le nombre de lignes fois le pas de la police choisie.
    int TextBlockHeight(const ColoredText &text, int width, int height)
    {
        const TextLines placed = PlaceText(text.WithoutMissingGlyphs(), width, height, LinePreference::LargestSize);
        return measurer.LineHeight(placed.size) * static_cast<int>(placed.lines.size());
    }

    // Dessine un texte d'une seule couleur, centré dans le rectangle (x, y, width, height), sans effacer l'écran.
    void DrawTextIn(const std::string &text, int x, int y, int width, int height, uint32_t color = Palette::White)
    {
        DrawTextIn(ColoredText{{text, color}}, x, y, width, height);
    }

    // Dessine le texte, centré dans le rectangle (x, y, width, height), sans effacer l'écran : `TextLayout` choisit la taille (la plus grande, ou le moins de lignes pour une carte de proposition) et coupe les lignes sur le texte brut, `Split` rend les morceaux
    // de chaque ligne, dessinés l'un après l'autre à partir du bord gauche de la ligne centrée.
    void DrawTextIn(const ColoredText &text, int x, int y, int width, int height, LinePreference preference = LinePreference::LargestSize)
    {
        const ColoredText drawn = text.WithoutMissingGlyphs(); // les lignes de `TextLayout` sont celles du texte filtré
        const TextLines placed = PlaceText(drawn, width, height, preference); // taille et lignes
        const std::vector<std::vector<TextSegment>> pieces = drawn.Split(placed.lines);

        UseFont(placed.size);
        lcd.setTextSize(1);
        lcd.setTextDatum(middle_left);
        const int lineHeight = measurer.LineHeight(placed.size); // pas entre deux lignes (pas fontHeight(), qui couvre tous les glyphes)
        const int count = static_cast<int>(pieces.size());
        const int top = y + (height - lineHeight * count) / 2; // bloc de lignes centré verticalement
        for (int i = 0; i < count; ++i)
        {
            int lineWidth = 0;
            for (const TextSegment &piece : pieces[i])
                lineWidth += lcd.textWidth(piece.text.c_str());
            int left = x + (width - lineWidth) / 2; // la ligne centrée sur le rectangle
            const int middle = top + lineHeight * i + lineHeight / 2; // y = centre de la ligne i
            for (const TextSegment &piece : pieces[i])
            {
                lcd.setTextColor(piece.color);
                lcd.drawString(piece.text.c_str(), left, middle);
                left += lcd.textWidth(piece.text.c_str());
            }
        }
    }
};

#endif
