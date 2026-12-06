#ifndef RANKING_LAYOUT_H
#define RANKING_LAYOUT_H

#include <cstdint>
#include <string>
#include <vector>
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
private:
    const TextMeasurer &measurer;
    int fontSize;

public:
    RankingLayout(const TextMeasurer &measurer, int fontSize) : measurer(measurer), fontSize(fontSize)
    {
    }

    std::vector<RankingRowBox> Compute(const RankingScreen &) const
    {
        (void)measurer;
        (void)fontSize;
        return {};
    }
};

#endif
