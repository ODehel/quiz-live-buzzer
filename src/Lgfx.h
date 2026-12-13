#ifndef LGFX_H
#define LGFX_H

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include "RgbPanelProfile.h"

// La dalle de la carte : le CrowPanel Advance quand l'env `esp32-advance` définit `BOARD_CROWPANEL_ADVANCE`, le Basic sinon.
#ifdef BOARD_CROWPANEL_ADVANCE
inline constexpr const RgbPanelProfile &BoardPanel = RgbPanelProfiles::Advance;
#else
inline constexpr const RgbPanelProfile &BoardPanel = RgbPanelProfiles::Basic;
#endif

// Recopie le profil de la dalle dans la configuration de LovyanGFX, sans autre logique.
class LGFX : public lgfx::LGFX_Device
{
public:
    lgfx::Bus_RGB _bus_instance;
    lgfx::Panel_RGB _panel_instance;
    LGFX(void)
    {
        {
            auto cfg = _bus_instance.config();
            cfg.panel = &_panel_instance;
            cfg.pin_d0 = static_cast<gpio_num_t>(BoardPanel.dataPins[0]);
            cfg.pin_d1 = static_cast<gpio_num_t>(BoardPanel.dataPins[1]);
            cfg.pin_d2 = static_cast<gpio_num_t>(BoardPanel.dataPins[2]);
            cfg.pin_d3 = static_cast<gpio_num_t>(BoardPanel.dataPins[3]);
            cfg.pin_d4 = static_cast<gpio_num_t>(BoardPanel.dataPins[4]); // B0-B4
            cfg.pin_d5 = static_cast<gpio_num_t>(BoardPanel.dataPins[5]);
            cfg.pin_d6 = static_cast<gpio_num_t>(BoardPanel.dataPins[6]);
            cfg.pin_d7 = static_cast<gpio_num_t>(BoardPanel.dataPins[7]);
            cfg.pin_d8 = static_cast<gpio_num_t>(BoardPanel.dataPins[8]);
            cfg.pin_d9 = static_cast<gpio_num_t>(BoardPanel.dataPins[9]);
            cfg.pin_d10 = static_cast<gpio_num_t>(BoardPanel.dataPins[10]); // G0-G5
            cfg.pin_d11 = static_cast<gpio_num_t>(BoardPanel.dataPins[11]);
            cfg.pin_d12 = static_cast<gpio_num_t>(BoardPanel.dataPins[12]);
            cfg.pin_d13 = static_cast<gpio_num_t>(BoardPanel.dataPins[13]);
            cfg.pin_d14 = static_cast<gpio_num_t>(BoardPanel.dataPins[14]);
            cfg.pin_d15 = static_cast<gpio_num_t>(BoardPanel.dataPins[15]); // R0-R4
            cfg.pin_henable = static_cast<gpio_num_t>(BoardPanel.dataEnablePin);
            cfg.pin_vsync = static_cast<gpio_num_t>(BoardPanel.vsyncPin);
            cfg.pin_hsync = static_cast<gpio_num_t>(BoardPanel.hsyncPin);
            cfg.pin_pclk = static_cast<gpio_num_t>(BoardPanel.pixelClockPin);
            cfg.freq_write = BoardPanel.writeFrequencyHz;
            cfg.hsync_polarity = BoardPanel.hsyncPolarity;
            cfg.hsync_front_porch = BoardPanel.hsyncFrontPorch;
            cfg.hsync_pulse_width = BoardPanel.hsyncPulseWidth;
            cfg.hsync_back_porch = BoardPanel.hsyncBackPorch;
            cfg.vsync_polarity = BoardPanel.vsyncPolarity;
            cfg.vsync_front_porch = BoardPanel.vsyncFrontPorch;
            cfg.vsync_pulse_width = BoardPanel.vsyncPulseWidth;
            cfg.vsync_back_porch = BoardPanel.vsyncBackPorch;
            cfg.pclk_active_neg = BoardPanel.pixelClockActiveNegative;
            cfg.de_idle_high = BoardPanel.dataEnableIdleHigh;
            cfg.pclk_idle_high = BoardPanel.pixelClockIdleHigh;
            _bus_instance.config(cfg);
        }
        {
            auto cfg = _panel_instance.config();
            cfg.memory_width = BoardPanel.width;
            cfg.memory_height = BoardPanel.height;
            cfg.panel_width = BoardPanel.width;
            cfg.panel_height = BoardPanel.height;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            _panel_instance.config(cfg);
        }
        _panel_instance.setBus(&_bus_instance);
        setPanel(&_panel_instance);
    }
};

#endif
