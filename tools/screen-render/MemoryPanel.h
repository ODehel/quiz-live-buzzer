#ifndef MEMORY_PANEL_H
#define MEMORY_PANEL_H

#include <LovyanGFX.hpp>
#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include <cstddef>
#include <cstdint>
#include <vector>

// Une dalle sans matériel : le tampon d'image de LovyanGFX posé sur un `std::vector`, une ligne de pixels RVB 565 sur 2 octets.
// Même base que `Panel_RGB`, la dalle de l'ESP32-S3 (`src/Lgfx.h`) : le dessin passe par le même code de LovyanGFX, seule la mémoire change.
class MemoryPanel : public lgfx::Panel_FrameBufferBase
{
private:
    static constexpr size_t bytesPerPixel = 2;

    std::vector<uint8_t> pixels;
    std::vector<uint8_t *> lines;

public:
    MemoryPanel(int width, int height) : pixels(static_cast<size_t>(width) * height * bytesPerPixel), lines(height)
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
};

#endif
