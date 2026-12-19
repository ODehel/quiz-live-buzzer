#ifndef CHOICE_MARK_H
#define CHOICE_MARK_H

#include <cstdint>
#include <optional>
#include "Contrast.h"
#include "Palette.h"

// La marque du choix du joueur (charte § 3, décision #238) : le cadre épais de la carte et l'étiquette « Ton choix » sont de la couleur du joueur ; le texte de l'étiquette est de l'encre foncée
// ou du blanc, celui des deux qui contraste le plus avec cette couleur (blanc sur la couleur 10, dont l'encre ne passerait qu'à 3,7).
struct ChoiceMark
{
    uint32_t color; // le cadre et le fond de l'étiquette
    uint32_t ink;   // le texte de l'étiquette

    // Le libellé de l'étiquette (US-FW-011 CA-10) : on tutoie (charte § 8).
    static constexpr const char *TagLabel = "Ton choix";

    // Sans couleur de joueur (compte hors de `quiz_buzzer_01` à `quiz_buzzer_10`, jamais en partie : US-FW-009 CA-9), la marque est blanche.
    static ChoiceMark For(std::optional<uint32_t> playerColor)
    {
        const uint32_t color = playerColor.value_or(Palette::White);
        const bool whiteReadsBetter = Contrast::Ratio(Palette::White, color) > Contrast::Ratio(Palette::Ink, color);
        return {color, whiteReadsBetter ? Palette::White : Palette::Ink};
    }
};

#endif
