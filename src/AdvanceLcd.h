#ifndef ADVANCE_LCD_H
#define ADVANCE_LCD_H

#include "BounceBufferPanel.h"

// L'écran de la CrowPanel Advance : LovyanGFX dessine sur la dalle tenue par le pilote de l'ESP-IDF. Le pendant de `LGFX` (`Lgfx.h`), celui du Basic ; choisi par `main.cpp`.
class AdvanceLcd : public lgfx::LGFX_Device
{
public:
    AdvanceLcd()
    {
        setPanel(&panel);
    }

protected:
    // Dalle qui n'a pas démarré : elle n'a pas de tampon d'image, y dessiner planterait. LovyanGFX dessine alors sur `BlankPanel` : l'écran reste vide et le jeu continue.
    bool init_impl(bool useReset, bool useClear) override
    {
        const bool started = lgfx::LGFX_Device::init_impl(useReset, useClear);
        if (!started)
            setPanel(&blankPanel);
        return started;
    }

private:
    // Ignore tout dessin, à la taille de la dalle : la mise en page calcule comme d'habitude.
    struct BlankPanel : public lgfx::Panel_NULL
    {
        BlankPanel()
        {
            _width = BoardPanel.width;
            _height = BoardPanel.height;
        }
    };

    BounceBufferPanel panel;
    BlankPanel blankPanel;
};

#endif
