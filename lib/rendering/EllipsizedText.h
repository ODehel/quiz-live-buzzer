#ifndef ELLIPSIZED_TEXT_H
#define ELLIPSIZED_TEXT_H

#include <string>
#include "GlyphFilter.h"
#include "TextMeasurer.h"
#include "Utf8.h"

// Un texte ramené à une largeur, sur une ligne : le nom du joueur du bandeau du haut (`TopBarName`, US-FW-009 CA-5), d'une ligne du classement (`RankingLayout`,
// US-FW-017 CA-3), d'une marche du podium (`PodiumLayout`, US-FW-018 CA-3) et de « X a buzzé » (`StatusBannerText`).
// Les codes que la police n'a pas y sont remplacés par un `?` avant la mesure (`GlyphFilter`, US-FW-008 CA-10) : `GfxScreen` dessine le bandeau et le classement sans `TextLayout`.
// Les largeurs sont celles du `TextMeasurer`, en pixels, à la taille de police donnée.
namespace EllipsizedText
{
    inline constexpr const char *Ellipsis = "…";

    // Un texte qui tient dans `width` est rendu entier (la limite est incluse). Sinon : le plus long début du texte qui tient avec « … », tel quel
    // (l'espace qui précède la coupure est gardée : « Jean-Baptiste … »). Un caractère UTF-8 n'est jamais coupé en deux.
    inline std::string Fit(const TextMeasurer &measurer, int size, const std::string &rawText, int width)
    {
        const std::string text = GlyphFilter::ReplaceCodesWithoutGlyph(rawText);
        if (measurer.Width(text, size) <= width)
            return text;
        const size_t count = Utf8::CharacterCount(text);
        size_t best = 0;
        for (size_t characters = 1; characters <= count; ++characters)
        {
            const size_t offset = Utf8::ByteOffsetOfCharacter(text, characters);
            if (measurer.Width(text.substr(0, offset) + Ellipsis, size) > width)
                break;
            best = offset;
        }
        return text.substr(0, best) + Ellipsis;
    }
}

#endif
