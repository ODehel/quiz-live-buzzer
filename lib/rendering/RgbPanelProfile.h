#ifndef RGB_PANEL_PROFILE_H
#define RGB_PANEL_PROFILE_H

#include <array>

// Le câblage et les timings du bus RGB d'une dalle, en données : `src/Lgfx.h` les recopie dans la configuration de LovyanGFX.
struct RgbPanelProfile
{
    std::array<int, 16> dataPins; // B0-B4, G0-G5, R0-R4 : `pin_d0` à `pin_d15`
    int dataEnablePin;
    int vsyncPin;
    int hsyncPin;
    int pixelClockPin;
};

namespace RgbPanelProfiles
{
    // CrowPanel Basic 5.0 : le câblage de `LGFX` dans `src/main.cpp` avant son déplacement.
    inline constexpr RgbPanelProfile Basic{
        {8, 3, 46, 9, 1, 5, 6, 7, 15, 16, 4, 45, 48, 47, 21, 14},
        40, 41, 39, 0};
}

#endif
