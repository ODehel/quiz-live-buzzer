#ifndef WAITING_SYMBOL_H
#define WAITING_SYMBOL_H

#include <array>

// Le symbole dans l'anneau or de D3 et D4 (US-FW-010 CA-4, US-FW-019 CA-8, décision #128), lu dans `start-03-resumed.html` et `start-04-waiting-master.html` : la maquette les dessine dans un viewBox de 36 unités ;
// ils sont ramenés à l'échelle 128/36 de l'anneau (`Ring::Diameter`), comme le cadenas de « Connexion refusée ». `GfxScreen` les dessine ; ce modèle porte les points, relatifs au centre de l'anneau, et le trait.
namespace WaitingSymbol
{
    enum class Kind
    {
        Clock,
        Play
    };

    struct Point
    {
        int x;
        int y;

        bool operator==(const Point &other) const
        {
            return x == other.x && y == other.y;
        }
    };

    struct Shape
    {
        std::array<Point, 3> points;
        bool filled;     // vrai : le polygone fermé est plein ; faux : la ligne brisée ouverte
        int strokeWidth; // pinceau rond, en pixels
    };

    inline constexpr Shape ShapeOf(Kind kind)
    {
        switch (kind)
        {
        case Kind::Clock:
            return {{{{0, -30}, {0, 2}, {21, 14}}}, false, 11};
        case Kind::Play:
            return {{{{-12, -23}, {25, 0}, {-12, 23}}}, true, 7};
        }
        return {};
    }
}

#endif
