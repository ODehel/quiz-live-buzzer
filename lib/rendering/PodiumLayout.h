#ifndef PODIUM_LAYOUT_H
#define PODIUM_LAYOUT_H

#include <string>
#include <vector>
#include "ScreenModel.h"
#include "TextMeasurer.h"

// Une colonne du podium, prête à dessiner : la marche, et au-dessus d'elle le score, le nom et, pour la première, la couronne.
struct PodiumColumn
{
    int x;
    int width;
    int stepHeight;
    std::string rank;
    std::string name;
    std::string score;
    bool crowned;
};

// La mise en page du podium (US-FW-018 CA-2 à CA-4, géométrie de la spec) : `GfxScreen` ne fait que dessiner ce qu'elle rend.
class PodiumLayout
{
public:
    // La bande du podium (776 px de large à x 12) coupée en trois colonnes de 250 px, écart de 12 px (le reste, 2 px, tombe à droite).
    static constexpr int BandX = 12;
    static constexpr int BandWidth = 776;
    static constexpr int ColumnGap = 12;
    static constexpr int ColumnCount = 3;
    static constexpr int ColumnWidth = (BandWidth - (ColumnCount - 1) * ColumnGap) / ColumnCount;

private:
    // Rang d'arrivée dans le classement reçu : la colonne où il se pose (0 à gauche, 1 au centre, 2 à droite) et la hauteur de sa marche.
    struct Place
    {
        int column;
        int stepHeight;
    };
    static constexpr Place Places[ColumnCount] = {{1, 128}, {0, 88}, {2, 60}};

    const TextMeasurer &measurer;
    int fontSize;

public:
    PodiumLayout(const TextMeasurer &measurer, int fontSize) : measurer(measurer), fontSize(fontSize)
    {
    }

    std::vector<PodiumColumn> Compute(const std::vector<PodiumRow> &rows) const
    {
        std::vector<PodiumColumn> columns(ColumnCount, PodiumColumn{});
        std::vector<bool> filled(ColumnCount, false);
        for (size_t i = 0; i < rows.size() && i < static_cast<size_t>(ColumnCount); ++i)
        {
            const Place &place = Places[i];
            columns[place.column] = {BandX + place.column * (ColumnWidth + ColumnGap), ColumnWidth, place.stepHeight, std::to_string(rows[i].rank),
                                     rows[i].name, std::to_string(rows[i].score) + " pts", i == 0};
            filled[place.column] = true;
        }
        std::vector<PodiumColumn> shown;
        for (int column = 0; column < ColumnCount; ++column)
            if (filled[column])
                shown.push_back(columns[column]);
        return shown;
    }
};

#endif
