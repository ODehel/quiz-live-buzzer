#ifndef BOUNCE_TRIAL_ESP_RGB_SIGNALS_H
#define BOUNCE_TRIAL_ESP_RGB_SIGNALS_H

#include <array>
#include <cstddef>
#include "RgbPanelProfile.h"

// Les signaux d'une dalle RGB dans les termes du pilote de l'ESP-IDF (`esp_lcd_rgb_panel_config_t`), pour qu'il pilote les mêmes registres que LovyanGFX à partir du même profil.
// Lu dans LovyanGFX 1.3.0 (`Bus_RGB.inl`, `Bus_RGB::init`) et dans ESP-IDF 5.5.4 (`esp_lcd_panel_rgb.c`, `rgb_panel_init` ; `hal/esp32s3/lcd_ll.h`).
struct EspRgbSignals
{
    std::array<int, 16> dataPins; // `data_gpio_nums` : la broche de chaque ligne de données
    bool hsyncIdleLow;
    bool vsyncIdleLow;
    bool dataEnableIdleHigh;
    bool pixelClockActiveNegative; // `lcd_ck_out_edge`
    bool pixelClockIdleHigh;       // `lcd_ck_idle_edge`
};

inline EspRgbSignals EspRgbSignalsOf(const RgbPanelProfile &profile)
{
    // LovyanGFX range les pixels octet fort d'abord : l'octet de poids faible du mot relu porte R et le haut de G, d'où l'échange des deux moitiés.
    constexpr size_t swappedByte = 8;
    EspRgbSignals signals{};
    for (size_t pin = 0; pin < profile.dataPins.size(); ++pin)
        signals.dataPins[pin ^ swappedByte] = profile.dataPins[pin];
    signals.hsyncIdleLow = !profile.hsyncPolarity;
    signals.vsyncIdleLow = !profile.vsyncPolarity;
    signals.dataEnableIdleHigh = profile.dataEnableIdleHigh;
    // LovyanGFX écrit `pclk_idle_high` dans `lcd_ck_out_edge`, laisse `lcd_ck_idle_edge` à 0 et ne lit pas `pclk_active_neg`.
    signals.pixelClockActiveNegative = profile.pixelClockIdleHigh;
    signals.pixelClockIdleHigh = false;
    return signals;
}

#endif
