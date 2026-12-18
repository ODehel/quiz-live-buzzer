#ifndef TOP_BAR_NAME_H
#define TOP_BAR_NAME_H

#include <string>
#include "EllipsizedText.h"
#include "TextArea.h"
#include "TextMeasurer.h"
#include "TopBar.h"

// Le nom du joueur dans le bandeau du haut, ramené à sa place (US-FW-009 CA-5, décision #83).
// Le nom vit dans la colonne de gauche, de largeur (dalle − titre) ÷ 2 moins la marge : il ne touche jamais « Buzz’O’Live », centré.
// Les largeurs sont celles du `TextMeasurer`, en pixels, à la taille de police du bandeau.
namespace TopBarName
{
    // Le titre au centre du bandeau : `GfxScreen` le dessine, `Fit` en mesure la place. La marge à gauche du nom est `TextArea::Margin`.
    inline constexpr const char *Title = "Buzz’O’Live";

    // La pastille de la couleur du joueur (US-FW-009 CA-9, `.who .dot` de la maquette : 2,2 u, et 1,5 u jusqu'au nom, 1 u = 8 px) : pleine, contre la marge, centrée en hauteur comme le nom.
    inline constexpr int DotDiameter = 18;
    inline constexpr int DotGap = 12;

    // Le bord gauche du nom : après la pastille et son écart quand le joueur a une couleur, à la marge sinon.
    inline int NameLeft(const TopBar &topBar)
    {
        return topBar.playerColor ? TextArea::Margin + DotDiameter + DotGap : TextArea::Margin;
    }

    // Largeur de la colonne de gauche : la dalle moins le titre, partagée en deux (division entière), moins la marge.
    inline int ColumnWidth(const TextMeasurer &measurer, int size, int panelWidth)
    {
        return (panelWidth - measurer.Width(Title, size)) / 2 - TextArea::Margin;
    }

    // La colonne du nom de ce bandeau : elle perd la pastille et son écart quand le joueur a une couleur (US-FW-009 CA-9).
    inline int ColumnWidth(const TextMeasurer &measurer, int size, const TopBar &topBar, int panelWidth)
    {
        return ColumnWidth(measurer, size, panelWidth) - (NameLeft(topBar) - TextArea::Margin);
    }

    // Un nom qui tient dans la colonne est rendu entier, sinon tronqué par « … » (`EllipsizedText`, décision #83).
    inline std::string Fit(const TextMeasurer &measurer, int size, const std::string &name, int panelWidth)
    {
        return EllipsizedText::Fit(measurer, size, name, ColumnWidth(measurer, size, panelWidth));
    }

    // Le nom de ce bandeau ramené à sa colonne, pastille déduite (US-FW-009 CA-9).
    inline std::string Fit(const TextMeasurer &measurer, int size, const TopBar &topBar, int panelWidth)
    {
        return EllipsizedText::Fit(measurer, size, topBar.playerName, ColumnWidth(measurer, size, topBar, panelWidth));
    }
}

#endif
