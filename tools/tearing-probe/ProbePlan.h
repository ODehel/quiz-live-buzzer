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
#include "BuzzerConfiguration.h"
#include "ConfigurationStore.h"
#include "Countdown.h"
#include "StationConnection.h"

// La logique pure de la sonde de déchirement (`TearingProbe.cpp`) : sans Arduino (le Wi-Fi passe par `ConfigurationStore` et `StationConnection`, de `lib/`), testée en
// natif (`test/test_tearing_probe`).
namespace TearingProbe
{
    // S1 : le vrai clignotement de `GfxScreen` (`RedrawHighlightedZone`) ; S4 : le chrono de l'en-tête seul (`RedrawCountdown`, US-FW-011 CA-15) ; S5 : les deux dans la même action, le pire cas d'un tour
    // de jeu (la carte B, dont l'étiquette passe devant le chrono). S2 et S3 sont retirés, leurs résultats consignés (décision #245).
    enum class Scenario
    {
        ZoneBlink,
        CountdownTick,
        CountdownAndBlink
    };

    // L'ordre joué à chaque palier.
    inline constexpr std::array<Scenario, 3> Scenarios{Scenario::ZoneBlink, Scenario::CountdownTick, Scenario::CountdownAndBlink};

    // Le nom court d'un scénario, celui des lignes `PROBE` et de l'écran.
    inline const char *Label(Scenario scenario)
    {
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            return "S1";
        case Scenario::CountdownTick:
            return "S4";
        case Scenario::CountdownAndBlink:
            return "S5";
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

    // Le nom d'un palier sur l'écran de la sonde (pause et scénario), pour le retrouver sur la vidéo.
    inline const char *StageTitle(Stage stage)
    {
        switch (stage)
        {
        case Stage::Off:
            return "Wi-Fi coupé";
        case Stage::Idle:
            return "Wi-Fi connecté au repos";
        case Stage::Traffic:
            return "Wi-Fi + trafic";
        }
        return "";
    }

    // L'ordre joué : les trois scénarios à chaque palier.
    inline constexpr std::array<Stage, 3> Stages{Stage::Off, Stage::Idle, Stage::Traffic};

    // Vrai si le palier se joue Wi-Fi connecté : la sonde le rejoint avant le premier tel palier.
    inline bool UsesWifi(Stage stage)
    {
        return stage != Stage::Off;
    }

    // Une action toutes les 500 ms, la demi-période du clignotement (`RetainingScreen::BlinkHalfPeriodMilliseconds`, privée : valeur recopiée), pendant 10 s.
    inline constexpr unsigned long StepMilliseconds = 500;
    inline constexpr unsigned long ScenarioMilliseconds = 10000;
    inline constexpr size_t StepsPerScenario = ScenarioMilliseconds / StepMilliseconds;

    // La phase dessinée par l'action `step` (à partir de 1) de S1 et de S5.
    inline BlinkPhase BlinkPhaseOfStep(size_t step)
    {
        return step % 2 == 1 ? BlinkPhase::Off : BlinkPhase::Lit;
    }

    // Le chrono après l'action `step` de S4 et de S5 : 20 s à l'affichage (`step` 0), une seconde de moins à chaque action, 0 s à la dernière.
    inline Countdown CountdownOfStep(size_t step)
    {
        constexpr int total = static_cast<int>(StepsPerScenario);
        return Countdown{total - static_cast<int>(step), total};
    }

    // La fréquence de pixel mesurée, celle du Basic (`RgbPanelProfiles::Basic`, 15 MHz), que `src/Lgfx.h` donne déjà au bus : la sonde ne la change pas.
    inline constexpr uint32_t PixelFrequencyHz = BoardPanel.writeFrequencyHz;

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

    // Le Wi-Fi rejoint : `PROBE WIFI <a.b.c.d> rssi=<dBm>`.
    inline std::string WifiLine(const std::array<uint8_t, 4> &address, int32_t rssi)
    {
        return "PROBE WIFI " + std::to_string(address[0]) + "." + std::to_string(address[1]) + "." + std::to_string(address[2]) + "." +
               std::to_string(address[3]) + " rssi=" + std::to_string(rssi);
    }

    // Pourquoi la sonde n'a pas rejoint le Wi-Fi : aucune configuration enregistrée valide, ou pas connectée en 30 s.
    enum class WifiFailure
    {
        NoConfiguration,
        NoConnection
    };

    // Le port UDP où la sonde reçoit, puis jette, le flot envoyé par le script, dès le Wi-Fi rejoint.
    inline constexpr uint16_t UdpPort = 47474;

    // Rejoint le Wi-Fi de la configuration enregistrée par le firmware normal, comme lui : `ConfigurationStore::Load` (six champs validés), puis `StationConnection`
    // (30 s au plus). La configuration est relue, jamais écrite. Sans valeur : le Wi-Fi est rejoint.
    inline std::optional<WifiFailure> JoinSavedWifi(ConfigurationStore &store, StationConnection &connection)
    {
        const std::optional<BuzzerConfiguration> configuration = store.Load();
        if (!configuration)
            return WifiFailure::NoConfiguration;
        if (!connection.Connect(configuration->wifiSsid, configuration->wifiPassword))
            return WifiFailure::NoConnection;
        return std::nullopt;
    }

    // Le Wi-Fi non rejoint : `PROBE ERROR WIFI <raison>`, puis la fin de la mesure.
    inline std::string WifiErrorLine(WifiFailure failure)
    {
        switch (failure)
        {
        case WifiFailure::NoConfiguration:
            return "PROBE ERROR WIFI no-config";
        case WifiFailure::NoConnection:
            return "PROBE ERROR WIFI no-connection";
        }
        return "";
    }

    inline std::string DoneLine()
    {
        return "PROBE DONE";
    }
}

#endif
