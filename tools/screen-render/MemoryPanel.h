#ifndef MEMORY_PANEL_H
#define MEMORY_PANEL_H

#include <LovyanGFX.hpp>
#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Une dalle sans matériel : le tampon d'image de LovyanGFX posé sur un `std::vector`, une ligne de pixels RVB 565 sur 2 octets.
// Même base que `Panel_RGB`, la dalle de l'ESP32-S3 (`src/Lgfx.h`) : le dessin passe par le même code de LovyanGFX, seule la mémoire change.
// Elle compte aussi les écritures de chaque pixel : un pixel réécrit de sa propre couleur ne change pas l'image, mais il coûte un accès à la mémoire de la dalle (US-FW-016 CA-8).
class MemoryPanel : public lgfx::Panel_FrameBufferBase
{
private:
    static constexpr size_t bytesPerPixel = 2;

    std::vector<uint8_t> pixels;
    std::vector<uint8_t *> lines;
    std::vector<uint32_t> writeCounts; // un compteur par pixel, dans l'ordre des lignes

    void CountWrites(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h)
    {
        for (uint_fast16_t row = y; row < y + h; ++row)
            for (uint_fast16_t column = x; column < x + w; ++column)
                ++writeCounts[static_cast<size_t>(row) * _cfg.panel_width + column];
    }

public:
    MemoryPanel(int width, int height) : pixels(static_cast<size_t>(width) * height * bytesPerPixel), lines(height), writeCounts(static_cast<size_t>(width) * height)
    {
        auto panelConfig = config();
        panelConfig.memory_width = panelConfig.panel_width = width;
        panelConfig.memory_height = panelConfig.panel_height = height;
        config(panelConfig);
        for (int y = 0; y < height; ++y)
            lines[y] = &pixels[static_cast<size_t>(y) * width * bytesPerPixel];
        _lines_buffer = lines.data();
    }

    // `lines` pointe dans `pixels` : une copie pointerait dans le tampon de l'original.
    MemoryPanel(const MemoryPanel &) = delete;
    MemoryPanel &operator=(const MemoryPanel &) = delete;

    // Les écritures depuis le dernier appel, remises à zéro.
    std::vector<uint32_t> TakeWriteCounts()
    {
        return std::exchange(writeCounts, std::vector<uint32_t>(writeCounts.size()));
    }

    // Tous les chemins d'écriture de `Panel_FrameBufferBase` (LovyanGFX 1.3.0), dalle non tournée ; `writeBlock` passe par `writeFillRectPreclipped`. Une image à pixels transparents est comptée entière.
    void drawPixelPreclipped(uint_fast16_t x, uint_fast16_t y, uint32_t rawcolor) override
    {
        CountWrites(x, y, 1, 1);
        Panel_FrameBufferBase::drawPixelPreclipped(x, y, rawcolor);
    }

    void writeFillRectPreclipped(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, uint32_t rawcolor) override
    {
        CountWrites(x, y, w, h);
        Panel_FrameBufferBase::writeFillRectPreclipped(x, y, w, h, rawcolor);
    }

    void writeImage(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, lgfx::pixelcopy_t *param, bool useDma) override
    {
        CountWrites(x, y, w, h);
        Panel_FrameBufferBase::writeImage(x, y, w, h, param, useDma);
    }

    void writeImageARGB(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, lgfx::pixelcopy_t *param) override
    {
        CountWrites(x, y, w, h);
        Panel_FrameBufferBase::writeImageARGB(x, y, w, h, param);
    }

    void writePixels(lgfx::pixelcopy_t *param, uint32_t length, bool useDma) override
    {
        uint_fast16_t x = _xpos;
        uint_fast16_t y = _ypos;
        for (uint32_t i = 0; i < length; ++i)
        {
            CountWrites(x, y, 1, 1);
            if (x++ == _xe)
            {
                x = _xs;
                y = y == _ye ? _ys : y + 1;
            }
        }
        Panel_FrameBufferBase::writePixels(param, length, useDma);
    }

    void copyRect(uint_fast16_t destinationX, uint_fast16_t destinationY, uint_fast16_t w, uint_fast16_t h, uint_fast16_t sourceX, uint_fast16_t sourceY) override
    {
        CountWrites(destinationX, destinationY, w, h);
        Panel_FrameBufferBase::copyRect(destinationX, destinationY, w, h, sourceX, sourceY);
    }
};

// Le `LGFX_Device` que `GfxScreen` reçoit, posé sur la dalle en mémoire.
class MemoryDevice : public lgfx::LGFX_Device
{
private:
    MemoryPanel panel;

public:
    MemoryDevice(int width, int height) : panel(width, height)
    {
        setPanel(&panel);
    }

    // `setPanel` garde l'adresse de `panel` : une copie dessinerait dans la dalle de l'original.
    MemoryDevice(const MemoryDevice &) = delete;
    MemoryDevice &operator=(const MemoryDevice &) = delete;

    std::vector<uint32_t> TakeWriteCounts()
    {
        return panel.TakeWriteCounts();
    }
};

#endif
