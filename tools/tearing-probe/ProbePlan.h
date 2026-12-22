#ifndef TEARING_PROBE_PROBE_PLAN_H
#define TEARING_PROBE_PROBE_PLAN_H

#include <array>
#include <cstdint>
#include <string>
#include "BoardPanel.h"
#include "../probe-common/ProbeBasics.h"

// La logique pure propre à la sonde de déchirement (`TearingProbe.cpp`), testée en natif (`test/test_tearing_probe`). Ce qu'elle partage avec la sonde de l'Advance
// (`tools/shift-probe/`) : cadence, durées, lignes du port série, Wi-Fi, est dans `ProbeBasics.h`.
namespace TearingProbe
{
    using namespace ProbeBasics;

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

    // La fréquence de pixel mesurée, celle du Basic (`RgbPanelProfiles::Basic`, 15 MHz), que `src/Lgfx.h` donne déjà au bus : la sonde ne la change pas.
    inline constexpr uint32_t PixelFrequencyHz = BoardPanel.writeFrequencyHz;

    // Les lignes du port série (`README.md`, « Lignes du port série ») : préfixe `PROBE `, mot-clé, puis les champs séparés par une espace.
    inline std::string StartLine(uint32_t frequencyHz)
    {
        return "PROBE START " + std::to_string(frequencyHz);
    }
}

#endif
