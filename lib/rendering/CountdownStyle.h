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

    // Le chrono sur le bandeau or allumé de « À toi ! » (US-FW-012 CA-8) : le blanc et le rose n'y sont pas lisibles ; l'encre, comme le texte du bandeau, puis le rouge dans les cinq dernières
    // secondes ; la part écoulée de l'anneau est l'encre éclaircie vers l'or.
    static CountdownStyle OnGold(const Countdown &countdown)
    {
        return {countdown.IsUrgent() ? Palette::Red : Palette::Ink, Palette::Mix(Palette::Ink, Palette::Gold, TrackPercentOnGold)};
    }

private:
    static constexpr int TrackPercentOnGold = 25;
};

#endif
