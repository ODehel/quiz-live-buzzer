#ifndef TEARING_PROBE_PROBE_PLAN_H
#define TEARING_PROBE_PROBE_PLAN_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include "BoardPanel.h"

// La logique pure de la sonde de déchirement (`TearingProbe.cpp`) : sans Arduino, testée en natif (`test/test_tearing_probe`).
namespace TearingProbe
{
    // Les fréquences de pixel mesurées, dans l'ordre : celle du Basic (15 MHz, `RgbPanelProfiles::Basic`), puis 12 et 10 MHz. La sonde redémarre entre deux.
    inline constexpr std::array<uint32_t, 3> PixelFrequenciesHz{BoardPanel.writeFrequencyHz, 12000000, 10000000};

    // Marque écrite avec l'indice de fréquence dans la mémoire RTC gardée à travers `esp_restart()` : sans elle, le contenu de cette mémoire est quelconque.
    inline constexpr uint32_t RetainedMarker = 0x54454152; // "TEAR"

    // L'indice de la fréquence à mesurer au démarrage : celui que la sonde a retenu avant son `esp_restart()`, sinon la première fréquence
    // (mise sous tension ou reset : la mémoire RTC n'est pas fiable ; marque absente ; indice hors de la liste).
    inline size_t FrequencyIndexAtBoot(bool restartedBySoftware, uint32_t retainedMarker, uint32_t retainedIndex)
    {
        if (restartedBySoftware && retainedMarker == RetainedMarker && retainedIndex < PixelFrequenciesHz.size())
            return retainedIndex;
        return 0;
    }

    // L'indice de la fréquence mesurée après `index`, aucun après la dernière.
    inline std::optional<size_t> NextFrequencyIndex(size_t index)
    {
        if (index + 1 < PixelFrequenciesHz.size())
            return index + 1;
        return std::nullopt;
    }
}

#endif
