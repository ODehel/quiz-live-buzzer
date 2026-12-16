#ifndef SCREEN_CHECKS_H
#define SCREEN_CHECKS_H

// Les outils communs des programmes à assertions qui regardent les pixels de `GfxScreen` sur la dalle en mémoire (`MemoryPanel.h`) : `redraw-check.cpp` (le redessin du clignotement)
// et `overflow-check.cpp` (le texte qui reste dans sa zone). Code de sortie 1 si une vérification échoue (chacune est nommée).
#include "GfxScreen.h"
#include "MemoryPanel.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace ScreenChecks
{
    struct Region
    {
        int x;
        int y;
        int width;
        int height;

        bool Contains(int px, int py) const
        {
            return px >= x && px < x + width && py >= y && py < y + height;
        }
    };

    // L'état de la dalle : un pixel par case, dans l'ordre des lignes.
    using Pixels = std::vector<uint32_t>;

    struct Difference
    {
        int total = 0;   // pixels différents
        int outside = 0; // dont hors de la région attendue
    };

    class Checks
    {
    private:
        int failures = 0;
        int count = 0;

    public:
        void Expect(bool condition, const std::string &name)
        {
            ++count;
            if (!condition)
            {
                ++failures;
                std::fprintf(stderr, "ÉCHEC : %s\n", name.c_str());
            }
        }

        int Report() const
        {
            std::printf("%d vérifications, %d échec(s)\n", count, failures);
            return failures == 0 ? 0 : 1;
        }
    };

    Pixels Capture(MemoryDevice &lcd)
    {
        Pixels pixels;
        pixels.reserve(static_cast<size_t>(lcd.width()) * lcd.height());
        for (int y = 0; y < lcd.height(); ++y)
            for (int x = 0; x < lcd.width(); ++x)
                pixels.push_back(lcd.readPixel(x, y));
        return pixels;
    }

    // `expected` : les régions où un changement est permis ; un pixel différent hors de toutes est compté dans `outside`.
    Difference Compare(const Pixels &before, const Pixels &after, int width, const std::vector<Region> &expected)
    {
        Difference difference;
        for (size_t i = 0; i < before.size(); ++i)
        {
            if (before[i] == after[i])
                continue;
            ++difference.total;
            const int x = static_cast<int>(i % width);
            const int y = static_cast<int>(i / width);
            bool allowed = false;
            for (const Region &region : expected)
                allowed = allowed || region.Contains(x, y);
            if (!allowed)
                ++difference.outside;
        }
        return difference;
    }

    Difference Compare(const Pixels &before, const Pixels &after, int width, const Region &expected)
    {
        return Compare(before, after, width, std::vector<Region>{expected});
    }

    // Un écran neuf par scénario : aucune police chargée ne passe d'un scénario à l'autre (comme `main.cpp`).
    struct Scenario
    {
        MemoryDevice &lcd;
        GfxScreen screen;

        explicit Scenario(MemoryDevice &device) : lcd(device), screen(device)
        {
        }

        ~Scenario()
        {
            lcd.unloadFont(); // `~VLWfont` appelle une méthode virtuelle pure si la dalle disparaît avant la police (constaté à -O0)
        }
    };
}

#endif
