#ifndef ZONE_STYLE_H
#define ZONE_STYLE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include "BlinkPhase.h"
#include "Palette.h"
#include "ZoneGrid.h"

// Comment `GfxScreen` peint une carte des propositions (US-FW-011 CA-2 et CA-10, US-FW-013 CA-3 et CA-4, US-FW-015 CA-11 ; décisions #128 Q6, #129 S2, S4, S5 et S9) : le choix se fait ici, le dessin ne fait que lire.
// Une carte est un aplat (blanc, or ou estompé) portant une pastille ronde à la lettre de la zone, puis le texte de la proposition.
struct ZoneStyle
{
    uint32_t card;      // le fond de la carte
    uint32_t text;      // la couleur du texte de la proposition
    uint32_t badge;     // le fond de la pastille
    uint32_t badgeText; // la couleur de la lettre
    char letter;        // la lettre de la pastille : celle de la position de la zone (le texte n'a plus de préfixe « A : »)
    bool wrongFrame;    // le cadre rouge de 6 px de la réponse fausse du joueur, à l'intérieur de la carte

    // `highlighted` : la zone en évidence (la zone choisie, ou la bonne réponse) ; `player` : la zone de la réponse fausse du joueur. `dimmedScreen` : l'écran de coupure,
    // où tout est estompé à 40 % (US-FW-015 CA-11) et où le cadre rouge n'est pas redessiné. `phase` : celle du clignotement de la zone en évidence (US-FW-016 CA-9) ; à la phase
    // éteinte, elle est une carte blanche vive, comme une proposition d'une question ouverte (choix d'Olivier du 2026-12-14). L'écran statique est l'état allumé.
    static ZoneStyle For(size_t zone, std::optional<size_t> highlighted, std::optional<size_t> player, bool dimmedScreen, BlinkPhase phase = BlinkPhase::Lit)
    {
        const char letter = static_cast<char>('A' + zone);
        // Éteinte, la zone en évidence est peinte comme si aucune zone ne l'était.
        if (highlighted == zone && phase == BlinkPhase::Off)
            return For(zone, std::nullopt, player, dimmedScreen);
        // La maquette inverse la pastille de la carte en évidence (`.card.hit .badge` : fond encre, lettre or).
        if (highlighted == zone)
            return {Palette::DimmedIf(Palette::Gold, dimmedScreen), Palette::DimmedIf(Palette::Ink, dimmedScreen), Palette::DimmedIf(Palette::Ink, dimmedScreen),
                    Palette::DimmedIf(Palette::Gold, dimmedScreen), letter, false};
        // Une zone en évidence estompe les autres, pastille comprise ; la zone du joueur reste vive, c'est elle que le cadre rouge désigne.
        const bool dimmed = dimmedScreen || (highlighted && player != zone);
        return {Palette::DimmedIf(Palette::White, dimmed), Palette::DimmedIf(Palette::Ink, dimmed), Palette::DimmedIf(LetterColor(zone), dimmed), Palette::DimmedIf(Palette::Ink, dimmed),
                letter, !dimmedScreen && player == zone};
    }

private:
    static uint32_t LetterColor(size_t zone)
    {
        constexpr uint32_t colors[] = {Palette::LetterA, Palette::LetterB, Palette::LetterC, Palette::LetterD};
        return colors[zone % ZoneGrid::ZoneCount];
    }
};

#endif
