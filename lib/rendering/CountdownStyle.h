#ifndef COUNTDOWN_STYLE_H
#define COUNTDOWN_STYLE_H

#include <cstdint>
#include "Countdown.h"
#include "Palette.h"

// Comment `GfxScreen` peint le chrono d'une question (US-FW-011 CA-7).
struct CountdownStyle
{
    uint32_t remaining; // le texte et la part de l'anneau qui reste
    uint32_t track;     // la part écoulée de l'anneau

    static CountdownStyle For(const Countdown &countdown)
    {
        return {countdown.IsUrgent() ? Palette::Pink : Palette::White, Palette::CountdownTrack};
    }
};

#endif
