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
        Play,
        Speaker // « Écoute bien ! » (US-FW-020 CA-2) : plusieurs pièces, tracées par `Speaker` ci-dessous ; `ShapeOf` n'a rien à en dire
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
        case Kind::Speaker:
            break; // pas un tracé de trois points : voir `Speaker`
        }
        return {};
    }

    // Le haut-parleur de « Écoute bien ! » (`pre-02-sound.html`, viewBox 120 x 36, anneau de rayon 15,5 u centré en (60 ; 18)) à l'échelle 3,8 px par unité, où l'anneau de la maquette (rayon 15,5 u, trait de 2,5 u)
    // couvre les 128 px de `Ring::Diameter` : les points sont relatifs au centre de l'anneau, arrondis au pixel. Le corps est le caisson (un rectangle) puis le cône (un trapèze) : `M51 15.5H55L61 11V25L55 20.5H51Z` ;
    // les deux ondes sont les arcs `M64.5 14.5Q67 18 64.5 21.5` et `M67.5 12Q72 18 67.5 24`, ramenés à trois points (départ, milieu de la courbe, arrivée) tracés en ligne brisée.
    namespace Speaker
    {
        inline constexpr int BodyStroke = 4;  // le trait de 1 u qui cerne le corps et arrondit ses angles
        inline constexpr int WaveStroke = 8;  // 2 u, bouts ronds

        inline constexpr std::array<Point, 2> Box = {{{-34, -10}, {-19, 10}}}; // les coins haut gauche et bas droit
        inline constexpr std::array<Point, 4> Cone = {{{-19, -10}, {4, -27}, {4, 27}, {-19, 10}}};
        inline constexpr std::array<std::array<Point, 3>, 2> Waves = {{{{{17, -13}, {22, 0}, {17, 13}}}, {{{28, -23}, {37, 0}, {28, 23}}}}};
    }
}

#endif
