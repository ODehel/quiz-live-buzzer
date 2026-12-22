#ifndef BOARD_PANEL_H
#define BOARD_PANEL_H

#include "RgbPanelProfile.h"

// La dalle de la carte : le CrowPanel Advance quand l'env `esp32-advance` (`boards/advance/platformio.ini`) définit `BOARD_CROWPANEL_ADVANCE`, le Basic sinon (et dans les tests natifs).
// Source unique : `src/Lgfx.h` (Basic) et `src/BounceBufferPanel.h` (Advance), `ContentBand` (mise en page) et `Gt911TouchReader` (projection tactile) la lisent.
#ifdef BOARD_CROWPANEL_ADVANCE
inline constexpr const RgbPanelProfile &BoardPanel = RgbPanelProfiles::Advance;
#else
inline constexpr const RgbPanelProfile &BoardPanel = RgbPanelProfiles::Basic;
#endif

#endif
