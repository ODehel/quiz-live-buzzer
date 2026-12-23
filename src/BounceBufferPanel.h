#ifndef BOUNCE_BUFFER_PANEL_H
#define BOUNCE_BUFFER_PANEL_H

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include "BoardPanel.h"
#include "EspRgbSignals.h"

// La dalle de la CrowPanel Advance par le pilote RGB de l'ESP-IDF, avec son bounce buffer : le tampon d'image reste en PSRAM, le CPU en recopie quelques lignes d'avance en SRAM
// interne, et le DMA de la dalle ne lit plus que la SRAM (décisions #250 et #251). `GfxScreen` dessine dans ce tampon par la même base que `Panel_RGB` (`Panel_FrameBufferBase`) : seul le pilote change.
class BounceBufferPanel : public lgfx::Panel_FrameBufferBase
{
public:
    // 20 lignes, deux tampons, soit 64 000 octets de SRAM : le choix d'Elecrow pour cette carte dans son exemple `PlatformIO/`. Espressif conseille au moins 10 lignes et dit que plus
    // grand est meilleur : 20 donnent au CPU environ 1 ms pour remplir un tampon (820 points par ligne à 16 MHz), 10 n'en laisseraient que la moitié.
    static constexpr int BounceLines = 20;
    static_assert(BoardPanel.height % BounceLines == 0, "le tampon d'image doit être un multiple du bounce buffer (esp_lcd_new_rgb_panel)");

    BounceBufferPanel()
    {
        auto panelConfig = config();
        panelConfig.memory_width = panelConfig.panel_width = BoardPanel.width;
        panelConfig.memory_height = panelConfig.panel_height = BoardPanel.height;
        config(panelConfig);
    }

    // Faux si le pilote n'a pas démarré (mémoire, DMA, broches). L'interruption qui recopie les lignes est posée sur le cœur qui appelle : le cœur 1, celui de `setup()` et `loop()`, loin du Wi-Fi (cœur 0).
    bool init(bool useReset) override
    {
        return StartDriver() && lgfx::Panel_FrameBufferBase::init(useReset);
    }

    // Rien à vider du cache : c'est le CPU qui relit le tampon d'image, par le même cache que celui où il l'écrit (un seul cache de données pour les deux cœurs de l'ESP32-S3).
    // Le pilote de l'ESP-IDF fait de même : il ne synchronise le tampon que sans bounce buffer.
    void display(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t) override {}

private:
    static constexpr size_t bytesPerPixel = 2;

    std::array<uint8_t *, BoardPanel.height> lines{};

    bool StartDriver()
    {
        const EspRgbSignals signals = EspRgbSignalsOf(BoardPanel);
        esp_lcd_rgb_panel_config_t driver{};
        driver.clk_src = LCD_CLK_SRC_DEFAULT; // PLL à 160 MHz, divisée par 10 : 16 MHz justes
        driver.timings.pclk_hz = BoardPanel.writeFrequencyHz;
        driver.timings.h_res = BoardPanel.width;
        driver.timings.v_res = BoardPanel.height;
        driver.timings.hsync_pulse_width = BoardPanel.hsyncPulseWidth;
        driver.timings.hsync_back_porch = BoardPanel.hsyncBackPorch;
        driver.timings.hsync_front_porch = BoardPanel.hsyncFrontPorch;
        driver.timings.vsync_pulse_width = BoardPanel.vsyncPulseWidth;
        driver.timings.vsync_back_porch = BoardPanel.vsyncBackPorch;
        driver.timings.vsync_front_porch = BoardPanel.vsyncFrontPorch;
        driver.timings.flags.hsync_idle_low = signals.hsyncIdleLow;
        driver.timings.flags.vsync_idle_low = signals.vsyncIdleLow;
        driver.timings.flags.de_idle_high = signals.dataEnableIdleHigh;
        driver.timings.flags.pclk_active_neg = signals.pixelClockActiveNegative;
        driver.timings.flags.pclk_idle_high = signals.pixelClockIdleHigh;
        driver.data_width = signals.dataPins.size();
        driver.num_fbs = 1;
        driver.bounce_buffer_size_px = static_cast<size_t>(BoardPanel.width) * BounceLines;
        driver.hsync_gpio_num = BoardPanel.hsyncPin;
        driver.vsync_gpio_num = BoardPanel.vsyncPin;
        driver.de_gpio_num = BoardPanel.dataEnablePin;
        driver.pclk_gpio_num = BoardPanel.pixelClockPin;
        driver.disp_gpio_num = -1;
        for (size_t line = 0; line < signals.dataPins.size(); ++line)
            driver.data_gpio_nums[line] = signals.dataPins[line];
        driver.flags.fb_in_psram = 1;

        esp_lcd_panel_handle_t panel = nullptr;
        if (esp_lcd_new_rgb_panel(&driver, &panel) != ESP_OK)
            return false;
        void *frameBuffer = nullptr;
        if (esp_lcd_rgb_panel_get_frame_buffer(panel, 1, &frameBuffer) != ESP_OK || esp_lcd_panel_reset(panel) != ESP_OK || esp_lcd_panel_init(panel) != ESP_OK)
        {
            esp_lcd_panel_del(panel); // rend au jeu les 64 000 octets de SRAM et l'image en PSRAM
            return false;
        }
        for (size_t row = 0; row < lines.size(); ++row)
            lines[row] = static_cast<uint8_t *>(frameBuffer) + row * BoardPanel.width * bytesPerPixel;
        _lines_buffer = lines.data();
        return true;
    }
};

#endif
