#ifndef ZONE_STYLE_H
#define ZONE_STYLE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include "Palette.h"

// Comment `GfxScreen` peint une zone des propositions (US-FW-011 CA-10, US-FW-013 CA-3 et CA-4, US-FW-015 CA-11 ; décisions #128 Q6, #129 S2, S4 et S9) : le choix se fait ici, le dessin ne fait que lire.
struct ZoneStyle
{
    bool filled;     // plein : la zone en évidence ; sinon, un cadre d'un trait
    uint32_t color;  // la couleur du cadre ou, si `filled`, du remplissage
    uint32_t text;   // la couleur du texte
    bool wrongFrame; // le cadre rouge de 6 px de la réponse fausse du joueur, à l'intérieur du cadre

    // `highlighted` : la zone en évidence (la zone choisie, ou la bonne réponse) ; `player` : la zone de la réponse fausse du joueur. `dimmedScreen` : l'écran de coupure,
    // où tout est estompé à 40 % (US-FW-015 CA-11) et où le cadre rouge n'est pas redessiné.
    static ZoneStyle For(size_t zone, std::optional<size_t> highlighted, std::optional<size_t> player, bool dimmedScreen)
    {
        if (highlighted == zone)
            return {true, Tint(Palette::Gold, dimmedScreen), Tint(Palette::Ink, dimmedScreen), false};
        // Une zone en évidence estompe les autres ; la zone du joueur reste blanche, c'est elle que le cadre rouge désigne.
        if (highlighted && !(player == zone && !dimmedScreen))
            return {false, Palette::Dimmed(Palette::White), Palette::Dimmed(Palette::White), false};
        const uint32_t white = Tint(Palette::White, dimmedScreen);
        return {false, white, white, !dimmedScreen && player == zone};
    }

private:
    static uint32_t Tint(uint32_t color, bool dimmed)
    {
        return dimmed ? Palette::Dimmed(color) : color;
    }
};

#endif
