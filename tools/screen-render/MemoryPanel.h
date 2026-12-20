#ifndef MEMORY_PANEL_H
#define MEMORY_PANEL_H

#include <LovyanGFX.hpp>
#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

// Une dalle sans matériel : le tampon d'image de LovyanGFX posé sur un `std::vector`, une ligne de pixels RVB 565 sur 2 octets.
// Même base que `Panel_RGB`, la dalle de l'ESP32-S3 (`src/Lgfx.h`) : le dessin passe par le même code de LovyanGFX, seule la mémoire change.
class MemoryPanel : public lgfx::Panel_FrameBufferBase
{
private:
    static constexpr size_t bytesPerPixel = 2;

    std::vector<uint8_t> pixels;
    std::vector<uint8_t *> lines;
    std::function<void()> afterWrite;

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

    // Ce que voit la dalle réelle : elle affiche son tampon d'image en continu, donc chaque écriture dans ce tampon est un état que l'œil peut surprendre. `observer` est appelé après chaque écriture
    // (rectangle plein, pixel, image) ; il lit alors la dalle. Vide : aucun suivi.
    void ObserveWrites(std::function<void()> observer)
    {
        afterWrite = std::move(observer);
    }

    void drawPixelPreclipped(uint_fast16_t x, uint_fast16_t y, uint32_t rawcolor) override
    {
        Panel_FrameBufferBase::drawPixelPreclipped(x, y, rawcolor);
        Notify();
    }

    void writeFillRectPreclipped(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, uint32_t rawcolor) override
    {
        Panel_FrameBufferBase::writeFillRectPreclipped(x, y, w, h, rawcolor);
        Notify();
    }

    void writeBlock(uint32_t rawcolor, uint32_t length) override
    {
        Panel_FrameBufferBase::writeBlock(rawcolor, length);
        Notify();
    }

    void writeImage(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, lgfx::pixelcopy_t *param, bool use_dma) override
    {
        Panel_FrameBufferBase::writeImage(x, y, w, h, param, use_dma);
        Notify();
    }

    void writeImageARGB(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, lgfx::pixelcopy_t *param) override
    {
        Panel_FrameBufferBase::writeImageARGB(x, y, w, h, param);
        Notify();
    }

    void writePixels(lgfx::pixelcopy_t *param, uint32_t len, bool use_dma) override
    {
        Panel_FrameBufferBase::writePixels(param, len, use_dma);
        Notify();
    }

    // `lines` pointe dans `pixels` : une copie pointerait dans le tampon de l'original.
    MemoryPanel(const MemoryPanel &) = delete;
    MemoryPanel &operator=(const MemoryPanel &) = delete;

private:
    void Notify()
    {
        if (afterWrite)
            afterWrite();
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

    // Voir `MemoryPanel::ObserveWrites`.
    void ObserveWrites(std::function<void()> observer)
    {
        panel.ObserveWrites(std::move(observer));
    }

    // `setPanel` garde l'adresse de `panel` : une copie dessinerait dans la dalle de l'original.
    MemoryDevice(const MemoryDevice &) = delete;
    MemoryDevice &operator=(const MemoryDevice &) = delete;
};

#endif
