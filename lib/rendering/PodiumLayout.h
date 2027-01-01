#ifndef PODIUM_LAYOUT_H
#define PODIUM_LAYOUT_H

#include <optional>
#include <string>
#include <vector>
#include <cstdint>
#include "EllipsizedText.h"
#include "Palette.h"
#include "RankingLayout.h"
#include "ScreenModel.h"
#include "TextArea.h"
#include "TextMeasurer.h"

// Une colonne du podium, prête à dessiner : la marche, et au-dessus d'elle le score, le nom et, pour la première, la couronne.
// Les ordonnées sont celles du haut de chaque élément ; le score et le nom occupent chacun une boîte de la hauteur de `PodiumLayout`.
struct PodiumColumn
{
    int x;
    int width;
    int stepTop;
    int stepHeight;
    int scoreTop;
    int nameTop;
    int crownTop; // sans objet quand la colonne n'est pas couronnée
    std::string rank;
    std::string name;
    std::string score;
    bool crowned;
    uint32_t stepColor; // or, argent ou orange selon la place d'arrivée (US-FW-018 CA-9)
};

// La mise en page du podium (US-FW-018 CA-2 à CA-4, géométrie de la spec) : `GfxScreen` ne fait que dessiner ce qu'elle rend.
class PodiumLayout
{
public:
    // La bande du podium (776 px de large à x 12) coupée en trois colonnes de 250 px, écart de 12 px (le reste, 2 px, tombe à droite).
    static constexpr int BandX = ContentBand::SideMargin;
    static constexpr int BandWidth = ContentBand::Width;
    static constexpr int ColumnGap = 12;
    static constexpr int ColumnCount = static_cast<int>(Palette::PlaceCount);
    static constexpr int ColumnWidth = (BandWidth - (ColumnCount - 1) * ColumnGap) / ColumnCount;
    static constexpr int HeaderGap = 4;    // l'écart entre le bas de l'en-tête (y 120) et le haut de la bande : déduit (124 − 120) des ordonnées que la spec écrit (en-tête y 60 à 120, bande y 124 à 380)
    static constexpr int BandTop = HeaderBand::Bottom + HeaderGap; // y 124 : la bande du podium s'étend de y 124 à y 380, sous le bandeau du haut et l'en-tête
    static constexpr int BandBottom = 380; // la ligne où les marches posent leur pied
    static constexpr int ScoreBoxHeight = 44;
    static constexpr int NameBoxHeight = 44;
    static constexpr int CrownHeight = 28;
    // La bande du bas, de y 380 à y 480 (100 px) : elle porte la ligne du buzzer hors podium (US-FW-018 CA-2), la même ligne de 76 px que le classement intermédiaire, centrée dans la bande (12 px de chaque côté).
    static constexpr int BottomBandHeight = 100;
    static constexpr int BuzzerRowTop = BandBottom + (BottomBandHeight - RankingLayout::RowHeight) / 2;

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
    RankingLayout rankingLayout;

public:
    PodiumLayout(const TextMeasurer &measurer, int fontSize) : measurer(measurer), fontSize(fontSize), rankingLayout(measurer, fontSize)
    {
    }

    // La ligne du buzzer reconnu hors des trois marches, dans la bande du bas ; absente quand le buzzer est sur le podium ou inconnu.
    std::optional<RankingRowBox> BuzzerRow(const std::optional<RankingRow> &row) const
    {
        if (!row)
            return std::nullopt;
        return rankingLayout.BuzzerBoxAt(*row, BuzzerRowTop);
    }

    // Les colonnes remplies, de gauche à droite : une par ligne reçue (trois au plus), les autres colonnes restent vides (CA-4).
    std::vector<PodiumColumn> Compute(const std::vector<RankingRow> &rows) const
    {
        std::vector<PodiumColumn> columns;
        for (int column = 0; column < ColumnCount; ++column)
            for (size_t i = 0; i < rows.size() && i < static_cast<size_t>(ColumnCount); ++i)
                if (Places[i].column == column)
                    columns.push_back(ColumnFor(rows[i], i));
        return columns;
    }

private:
    PodiumColumn ColumnFor(const RankingRow &row, size_t place) const
    {
        const int column = Places[place].column;
        const int stepTop = BandBottom - Places[place].stepHeight;
        const int scoreTop = stepTop - ScoreBoxHeight;
        const int nameTop = scoreTop - NameBoxHeight;
        return {BandX + column * (ColumnWidth + ColumnGap), ColumnWidth, stepTop, Places[place].stepHeight, scoreTop, nameTop, nameTop - CrownHeight,
                std::to_string(row.rank),
                EllipsizedText::Fit(measurer, fontSize, row.name, ColumnWidth - 2 * TextArea::Margin), // la colonne moins la marge que `GfxScreen::DrawTextIn` retire de chaque côté : 230 px utiles
                std::to_string(row.score) + " pts", place == 0, Palette::PlaceColors[place]};
    }
};

#endif
