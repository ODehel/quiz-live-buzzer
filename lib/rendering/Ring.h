#ifndef RING_H
#define RING_H

// L'anneau vide de « Hors jeu », de « Connexion refusée », de « Trop tard » et de D3 et D4 (US-FW-015 CA-12, décision #128) : `GfxScreen` le dessine, et les symboles posés dedans
// (`WaitingSymbol`, à l'échelle 128/36 de la maquette) doivent tenir dans son vide intérieur.
namespace Ring
{
    inline constexpr int Diameter = 128; // diamètre extérieur
    inline constexpr int Stroke = 9;     // épaisseur du trait
    inline constexpr int InnerRadius = Diameter / 2 - Stroke; // rayon du vide intérieur : 55 px
}

#endif
