#ifndef TOUCH_PANEL_PROFILE_H
#define TOUCH_PANEL_PROFILE_H

#include <cstdint>

// Le câblage du tactile GT911 d'une carte, en données : `Gt911TouchReader` le lit pour ouvrir le bus et remettre la puce à zéro.
struct TouchPanelProfile
{
    int sdaPin;
    int sclPin;
    uint8_t i2cAddress;
    bool resetThroughExpander; // vrai : le GT911 est remis à zéro par l'expandeur PCA9557 (Basic), faux : par la carte (Advance)
};

namespace TouchPanelProfiles
{
    // CrowPanel Basic 5.0 : le câblage de `Gt911TouchReader` avant ce profil.
    inline constexpr TouchPanelProfile Basic{19, 20, 0x5D, true};

    // CrowPanel Advance 5.0, révisions V1.2, V1.3 et V1.5 : github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480
    // (commit a4aed2f), `example/V1.2_and_V1.3/Arduino/lesson-03/BigInch_LVGL/LovyanGFX_Driver.h` : GT911 à 0x5D, SDA 15, SCL 16, `pin_rst = -1`.
    // Le bus est celui du contrôleur de la carte (0x30) : `main.cpp` construit `WireBoardController` avec ces broches, seule écriture de 15/16.
    inline constexpr TouchPanelProfile Advance{15, 16, 0x5D, false};
}

#endif
