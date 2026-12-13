#ifndef GFX_FONTS_H
#define GFX_FONTS_H

// Les polices de `GfxScreen`, par indice : 0, 1 et 2 sont Oswald 48, 38 et 30 px (de la plus grande à la plus petite). Seule la plus petite est nommée ici : c'est la taille que les mises en page
// de `lib/` mesurent et que `GfxScreen` dessine (bandeau du haut, bandeau d'état, pastilles, podium, classement). Les deux autres indices restent écrits là où ils servent (décision #196).
namespace GfxFonts
{
    inline constexpr int Oswald30 = 2; // l'indice d'Oswald 30 px, la plus petite police
}

#endif
