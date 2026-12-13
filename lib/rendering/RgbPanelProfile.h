#ifndef RGB_PANEL_PROFILE_H
#define RGB_PANEL_PROFILE_H

#include <array>
#include <cstdint>

// Le câblage et les timings du bus RGB d'une dalle, en données : `src/Lgfx.h` les recopie dans la configuration de LovyanGFX.
struct RgbPanelProfile
{
    std::array<int, 16> dataPins; // B0-B4, G0-G5, R0-R4 : `pin_d0` à `pin_d15`
    int dataEnablePin;
    int vsyncPin;
    int hsyncPin;
    int pixelClockPin;
    uint32_t writeFrequencyHz;
    bool hsyncPolarity;
    int hsyncFrontPorch;
    int hsyncPulseWidth;
    int hsyncBackPorch;
    bool vsyncPolarity;
    int vsyncFrontPorch;
    int vsyncPulseWidth;
    int vsyncBackPorch;
    bool pixelClockActiveNegative;
    bool dataEnableIdleHigh;
    bool pixelClockIdleHigh;
    int width;
    int height;
};

namespace RgbPanelProfiles
{
    // CrowPanel Basic 5.0 : le câblage de `LGFX` dans `src/main.cpp` avant son déplacement.
    inline constexpr RgbPanelProfile Basic{
        {8, 3, 46, 9, 1, 5, 6, 7, 15, 16, 4, 45, 48, 47, 21, 14},
        40, 41, 39, 0,
        15000000,
        false, 8, 4, 43,
        false, 8, 4, 12,
        true, false, false,
        800, 480};

    // CrowPanel Advance 5.0, révisions V1.2 et V1.3 : github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 (commit a4aed2f),
    // `example/V1.2_and_V1.3/PlatformIO/include/LovyanGFX_Driver.h` : 18 MHz, polarités 1, impulsions 4, porches 8. `pclk_active_neg` et `de_idle_high`
    // n'y sont pas écrits : valeurs par défaut de LovyanGFX 1.3.0 (1 et 0), `pclk_active_neg` 1 aussi dans `src/main.cpp` de l'exemple (pilote ESP-IDF).
    // Le `use_psram = 1` de l'exemple n'est pas repris : LovyanGFX 1.3.0 le dit « unimplemented », le défaut (2) est celui du Basic.
    inline constexpr RgbPanelProfile Advance{
        {21, 47, 48, 45, 38, 9, 10, 11, 12, 13, 14, 7, 17, 18, 3, 46},
        42, 41, 40, 39,
        18000000,
        true, 8, 4, 8,
        true, 8, 4, 8,
        true, false, true,
        800, 480};
}

#endif
