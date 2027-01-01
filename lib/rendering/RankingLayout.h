#ifndef RANKING_LAYOUT_H
#define RANKING_LAYOUT_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "EllipsizedText.h"
#include "Palette.h"
#include "ScreenModel.h"
#include "TextMeasurer.h"

// Une ligne du classement intermédiaire, prête à dessiner : son fond, son cercle de rang, le nom à gauche et le score à droite (US-FW-017 CA-3, CA-4).
struct RankingRowBox
{
    int x;
    int top;
    int width;
    int height;
    int circleCenterX;
    int circleCenterY;
    int nameX;     // le bord gauche du nom
    int scoreRight; // le bord droit du score
    std::string rank;
    std::string name;
    std::string score;
    uint32_t circleColor;
    uint32_t rankColor;
};

// La mise en page du classement intermédiaire (US-FW-017 CA-3, CA-4, CA-9, géométrie de la spec) : `GfxScreen` ne fait que dessiner ce qu'elle rend.
class RankingLayout
{
public:
    // La ligne de la maquette (`.rows`, `.row`, à 8 px l'unité) : marges latérales de 12 px, 76 px de haut, remplissage de 16 px, cercle de rang de 34 px, écart de 16 px.
    static constexpr int RowX = ContentBand::SideMargin;
    static constexpr int RowWidth = ContentBand::Width;
    static constexpr int HeaderGap = 8;                           // l'écart entre le bas de l'en-tête (y 120) et la première ligne : déduit (128 − 120), la spec ne donne que la bande « à partir de y 128 »
    static constexpr int BandTop = HeaderBand::Bottom + HeaderGap; // y 128 (16 u) : sous le bandeau du haut (60 px) et l'en-tête (60 px)
    static constexpr int RowHeight = 76; // 9,5 u : quatre lignes remplissent la bande jusqu'à y 468, 12 px au-dessus du bord comme la maquette (`.rows`, `inset` de 1,5 u en bas)
    static constexpr int RowGap = 12;    // 1,5 u
    static constexpr int RowPadding = 16;
    static constexpr int CircleDiameter = 34;
    static constexpr int ElementGap = 16;
    static constexpr int ScoreColumnWidth = 112; // `min-width` de 14 u de `.sc`
    // La colonne du nom : la ligne moins son remplissage de chaque côté, le cercle, les deux écarts et la colonne du score : 566 px (US-FW-017, géométrie).
    static constexpr int NameColumnWidth = RowWidth - 2 * RowPadding - CircleDiameter - 2 * ElementGap - ScoreColumnWidth;

private:
    const TextMeasurer &measurer;
    int fontSize;

public:
    RankingLayout(const TextMeasurer &measurer, int fontSize) : measurer(measurer), fontSize(fontSize)
    {
    }

    std::vector<RankingRowBox> Compute(const RankingScreen &screen) const
    {
        std::vector<RankingRowBox> boxes;
        for (size_t place = 0; place < screen.rows.size() && place < Palette::PlaceCount; ++place)
            boxes.push_back(BoxFor(screen.rows[place], place, Palette::PlaceColors[place], Palette::Ink));
        // La ligne du buzzer, reconnu hors des trois premières : sous elles, au même écart, le cercle neutre et le rang en blanc (le texte de la ligne, `.pos` sans `.g1` à `.g3`).
        if (screen.buzzerRow)
            boxes.push_back(BoxFor(*screen.buzzerRow, boxes.size(), Palette::NeutralCircle, Palette::White));
        return boxes;
    }

    // La ligne du buzzer à l'ordonnée `top` (cercle neutre, rang en blanc) : le classement la pose sous les trois premières, le podium dans sa bande du bas (US-FW-018 CA-2).
    RankingRowBox BuzzerBoxAt(const RankingRow &row, int top) const
    {
        return BoxAt(row, top, Palette::NeutralCircle, Palette::White);
    }

private:
    RankingRowBox BoxFor(const RankingRow &row, size_t position, uint32_t circleColor, uint32_t rankColor) const
    {
        return BoxAt(row, BandTop + static_cast<int>(position) * (RowHeight + RowGap), circleColor, rankColor);
    }

    RankingRowBox BoxAt(const RankingRow &row, int top, uint32_t circleColor, uint32_t rankColor) const
    {
        return {RowX, top, RowWidth, RowHeight, RowX + RowPadding + CircleDiameter / 2, top + RowHeight / 2, RowX + RowPadding + CircleDiameter + ElementGap, RowX + RowWidth - RowPadding,
                std::to_string(row.rank), EllipsizedText::Fit(measurer, fontSize, row.name, NameColumnWidth), std::to_string(row.score) + " pts", circleColor, rankColor};
    }
};

#endif
