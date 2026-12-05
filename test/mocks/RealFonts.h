#ifndef REAL_FONTS_H
#define REAL_FONTS_H

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>
#include "FontMetrics.h"
#include "GfxFontMetrics.h"
#include "ProportionalTextMeasurer.h"
#include "../fixtures/OswaldRegular30Advances.h"
#include "../fixtures/OswaldRegular38Advances.h"
#include "../fixtures/OswaldRegular48Advances.h"

// Les largeurs réelles des trois polices de `GfxScreen` (copies de test générées par `scripts/extract-font-advances.py`), interligne réglé à `QuizLineSpacingPercent` :
// la même formule que `ReadFontMetrics` (arrondi au pixel le plus proche). Écrit une fois pour les suites de mise en page.
namespace RealFonts
{
template <size_t AdvanceCount, size_t ExtraCount>
inline FontMetrics Read(int yAdvance, const int (&advances)[AdvanceCount], const int (&extraCodes)[ExtraCount], const int (&extraAdvances)[ExtraCount])
{
    std::vector<std::pair<uint32_t, int>> extras;
    for (size_t i = 0; i < ExtraCount; ++i)
        extras.emplace_back(extraCodes[i], extraAdvances[i]);
    const int lineHeight = (yAdvance * QuizLineSpacingPercent + 50) / 100;
    return FontMetrics(lineHeight, std::vector<int>(std::begin(advances), std::end(advances)), extras);
}

inline FontMetrics Oswald30()
{
    return Read(OswaldRegular30YAdvance, OswaldRegular30Advances, OswaldRegular30ExtraCodes, OswaldRegular30ExtraAdvances);
}

inline FontMetrics Oswald38()
{
    return Read(OswaldRegular38YAdvance, OswaldRegular38Advances, OswaldRegular38ExtraCodes, OswaldRegular38ExtraAdvances);
}

inline FontMetrics Oswald48()
{
    return Read(OswaldRegular48YAdvance, OswaldRegular48Advances, OswaldRegular48ExtraCodes, OswaldRegular48ExtraAdvances);
}

// Les trois polices de `GfxScreen`, dans son ordre : 48, 38 puis 30 px (tailles 0, 1 et 2).
inline ProportionalTextMeasurer Three()
{
    return ProportionalTextMeasurer({Oswald48(), Oswald38(), Oswald30()});
}
}

#endif
