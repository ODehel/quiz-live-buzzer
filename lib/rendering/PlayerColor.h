#ifndef PLAYER_COLOR_H
#define PLAYER_COLOR_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "Palette.h"

// La couleur du joueur, déduite par le buzzer seul de son compte (US-FW-009 CA-9, charte § 3) : aucun message du hub ne la porte.
namespace PlayerColor
{
    // Le préfixe des comptes que le hub crée (`quiz_buzzer_01` à `quiz_buzzer_10`, seed du hub).
    inline constexpr const char *AccountPrefix = "quiz_buzzer_";

    // `quiz_buzzer_NN` (deux chiffres exactement, de 01 à 10) donne la couleur N ; tout autre compte, aucune (constat reporté de US-FW-009 CA-9).
    inline std::optional<uint32_t> ForAccount(const std::string &account)
    {
        const std::string prefix = AccountPrefix;
        if (account.size() != prefix.size() + 2 || account.compare(0, prefix.size(), prefix) != 0)
            return std::nullopt;
        const int tens = account[prefix.size()] - '0';
        const int units = account[prefix.size() + 1] - '0';
        if (units < 0 || units > 9)
            return std::nullopt;
        // Une dizaine qui n'est pas un chiffre donne un nombre négatif ou d'au moins 100 : la borne ci-dessous l'écarte.
        const int number = tens * 10 + units;
        if (number < 1 || number > static_cast<int>(Palette::PlayerColors.size()))
            return std::nullopt;
        return Palette::PlayerColors[static_cast<size_t>(number - 1)];
    }
}

#endif
