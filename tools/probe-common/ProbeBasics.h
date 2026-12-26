#ifndef PROBE_COMMON_PROBE_BASICS_H
#define PROBE_COMMON_PROBE_BASICS_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "BlinkPhase.h"
#include "BuzzerConfiguration.h"
#include "Clock.h"
#include "ConfigurationStore.h"
#include "Countdown.h"
#include "Sleeper.h"
#include "WifiStation.h"

// La logique pure des sondes de l'écran qui ne dépend pas de leurs scénarios, lue par `tools/tearing-probe/` (la sonde de l'Advance, qui la partageait, est retirée : décision #251) : cadence, durées, lignes du port série, Wi-Fi enregistré.
// Sans Arduino (le Wi-Fi passe par `ConfigurationStore` et `WifiStation`, de `lib/`) ; testée en natif par `test/test_tearing_probe`.
namespace ProbeBasics
{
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

    // Le début commun des lignes d'un scénario : `PROBE <MOT> <S> <palier>`. Chaque sonde a ses scénarios et ses paliers, nommés par sa propre fonction `Label`.
    template <typename Scenario, typename Stage>
    std::string ScenarioLine(const char *keyword, Scenario scenario, Stage stage)
    {
        return std::string("PROBE ") + keyword + " " + Label(scenario) + " " + Label(stage);
    }

    template <typename Scenario, typename Stage>
    std::string WaitLine(Scenario scenario, Stage stage)
    {
        return ScenarioLine("WAIT", scenario, stage);
    }

    template <typename Scenario, typename Stage>
    std::string BeginLine(Scenario scenario, Stage stage)
    {
        return ScenarioLine("BEGIN", scenario, stage);
    }

    template <typename Scenario, typename Stage>
    std::string StepLine(Scenario scenario, Stage stage, size_t step, uint32_t microseconds)
    {
        return ScenarioLine("STEP", scenario, stage) + " i=" + std::to_string(step) + " us=" + std::to_string(microseconds);
    }

    // `receivedBytes` : les octets UDP reçus pendant le scénario.
    template <typename Scenario, typename Stage>
    std::string EndLine(Scenario scenario, Stage stage, const StepDurations &durations, uint32_t receivedBytes)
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

    // Rejoint le Wi-Fi de la configuration enregistrée par le firmware normal (`ConfigurationStore::Load`), 30 s au plus : la sonde abandonne là, le firmware normal attend sans fin.
    // La configuration est relue, jamais écrite. Sans valeur : le Wi-Fi est rejoint.
    inline std::optional<WifiFailure> JoinSavedWifi(ConfigurationStore &store, WifiStation &wifi, Clock &clock, Sleeper &sleeper)
    {
        constexpr unsigned long TimeoutMilliseconds = 30000;
        constexpr unsigned long PollMilliseconds = 100;
        const std::optional<BuzzerConfiguration> configuration = store.Load();
        if (!configuration)
            return WifiFailure::NoConfiguration;
        const unsigned long begunAt = clock.NowMilliseconds();
        wifi.Begin(configuration->wifiSsid, configuration->wifiPassword);
        while (!wifi.IsConnected())
        {
            if (clock.NowMilliseconds() - begunAt >= TimeoutMilliseconds)
                return WifiFailure::NoConnection;
            sleeper.Sleep(PollMilliseconds);
        }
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
