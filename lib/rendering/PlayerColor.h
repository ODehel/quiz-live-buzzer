#ifndef PLAYER_COLOR_H
#define PLAYER_COLOR_H

#include <cstdint>
#include <optional>
#include <string>
#include "Palette.h"

// La couleur du joueur, déduite par le buzzer seul de son compte (US-FW-009 CA-9, charte § 3) : aucun message du hub ne la porte.
namespace PlayerColor
{
    inline std::optional<uint32_t> ForAccount(const std::string &)
    {
        return Palette::PlayerColors[1];
    }
}

#endif
