#ifndef TEARING_PROBE_PROBE_PLAN_H
#define TEARING_PROBE_PROBE_PLAN_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "BlinkPhase.h"
#include "BoardPanel.h"

// La logique pure de la sonde de déchirement (`TearingProbe.cpp`) : sans Arduino, testée en natif (`test/test_tearing_probe`).
namespace TearingProbe
{
    // S1 : le vrai clignotement de `GfxScreen` (`RedrawHighlightedZone`) ; S2 : une copie d'une image entière dans un autre tampon en PSRAM, écran non touché ;
    // S3 : une image entière préparée dans un sprite en PSRAM, envoyée à la dalle à chaque pas (comme la PR #308).
    enum class Scenario
    {
        ZoneBlink,
        PsramWrite,
        FullScreenPush
    };

    // L'ordre joué à chaque fréquence.
    inline constexpr std::array<Scenario, 3> Scenarios{Scenario::ZoneBlink, Scenario::PsramWrite, Scenario::FullScreenPush};

    // Le nom court d'un scénario, celui des lignes `PROBE` et de l'écran.
    inline const char *Label(Scenario scenario)
    {
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            return "S1";
        case Scenario::PsramWrite:
            return "S2";
        case Scenario::FullScreenPush:
            return "S3";
        }
        return "";
    }

    // Le palier de Wi-Fi d'un passage : coupé (jamais démarré), connecté sans trafic, connecté sous un flot UDP envoyé par le PC.
    enum class Stage
    {
        Off,
        Idle,
        Traffic
    };

    // Le nom court d'un palier, celui des lignes `PROBE`.
    inline const char *Label(Stage stage)
    {
        switch (stage)
        {
        case Stage::Off:
            return "off";
        case Stage::Idle:
            return "idle";
        case Stage::Traffic:
            return "traffic";
        }
        return "";
    }

    // Une action toutes les 500 ms, la demi-période du clignotement (`RetainingScreen::BlinkHalfPeriodMilliseconds`, privée : valeur recopiée), pendant 10 s.
    inline constexpr unsigned long StepMilliseconds = 500;
    inline constexpr unsigned long ScenarioMilliseconds = 10000;
    inline constexpr size_t StepsPerScenario = ScenarioMilliseconds / StepMilliseconds;

    // La phase dessinée par l'action `step` (à partir de 1) de S1.
    inline BlinkPhase BlinkPhaseOfStep(size_t step)
    {
        return step % 2 == 1 ? BlinkPhase::Off : BlinkPhase::Lit;
    }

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

    // Les durées des actions d'un scénario, en µs, résumées pour la ligne `PROBE END`.
    class StepDurations
    {
    public:
        void Add(uint32_t microseconds)
        {
            minimum = count == 0 ? microseconds : std::min(minimum, microseconds);
            maximum = std::max(maximum, microseconds);
            total += microseconds;
            ++count;
        }

        size_t Count() const { return count; }
        uint32_t Minimum() const { return minimum; }
        uint32_t Maximum() const { return maximum; }
        uint32_t Average() const { return count == 0 ? 0 : static_cast<uint32_t>(total / count); }

    private:
        size_t count = 0;
        uint32_t minimum = 0;
        uint32_t maximum = 0;
        uint64_t total = 0;
    };

    // Les lignes du port série (`README.md`, « Lignes du port série ») : préfixe `PROBE `, mot-clé, puis les champs séparés par une espace.
    inline std::string StartLine(uint32_t frequencyHz)
    {
        return "PROBE START " + std::to_string(frequencyHz);
    }

    // Le début commun des lignes d'un scénario : `PROBE <MOT> <S> <palier>`.
    inline std::string ScenarioLine(const char *keyword, Scenario scenario, Stage stage)
    {
        return std::string("PROBE ") + keyword + " " + Label(scenario) + " " + Label(stage);
    }

    inline std::string WaitLine(Scenario scenario, Stage stage)
    {
        return ScenarioLine("WAIT", scenario, stage);
    }

    inline std::string BeginLine(Scenario scenario, Stage stage)
    {
        return ScenarioLine("BEGIN", scenario, stage);
    }

    inline std::string StepLine(Scenario scenario, Stage stage, size_t step, uint32_t microseconds)
    {
        return ScenarioLine("STEP", scenario, stage) + " i=" + std::to_string(step) + " us=" + std::to_string(microseconds);
    }

    // `receivedBytes` : les octets UDP reçus pendant le scénario.
    inline std::string EndLine(Scenario scenario, Stage stage, const StepDurations &durations, uint32_t receivedBytes)
    {
        return ScenarioLine("END", scenario, stage) + " n=" + std::to_string(durations.Count()) + " min=" + std::to_string(durations.Minimum()) +
               " max=" + std::to_string(durations.Maximum()) + " avg=" + std::to_string(durations.Average()) + " rx=" + std::to_string(receivedBytes);
    }

    inline std::string ErrorLine(Scenario scenario, Stage stage, const char *reason)
    {
        return ScenarioLine("ERROR", scenario, stage) + " " + reason;
    }

    inline std::string DoneLine()
    {
        return "PROBE DONE";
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
