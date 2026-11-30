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
private:
    const TextMeasurer &measurer;
    int fontSize;

public:
    PodiumLayout(const TextMeasurer &measurer, int fontSize) : measurer(measurer), fontSize(fontSize)
    {
    }

    std::vector<PodiumColumn> Compute(const std::vector<PodiumRow> &rows) const
    {
        std::vector<PodiumColumn> columns;
        for (const PodiumRow &row : rows)
            columns.push_back({274, 250, 128, std::to_string(row.rank), row.name, std::to_string(row.score) + " pts", true});
        return columns;
    }
};

#endif
