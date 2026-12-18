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
    // `quiz_buzzer_NN` donne la couleur N : les deux derniers chiffres du compte.
    inline std::optional<uint32_t> ForAccount(const std::string &account)
    {
        const int number = std::stoi(account.substr(account.size() - 2));
        return Palette::PlayerColors[static_cast<size_t>(number - 1)];
    }
}

#endif
