#ifndef SHIFT_PROBE_SHIFT_PLAN_H
#define SHIFT_PROBE_SHIFT_PLAN_H

#include <array>
#include <cstdint>
#include <string>
#include "RgbPanelProfile.h"
#include "../probe-common/ProbeBasics.h"

// La logique pure de la sonde du décalage de l'image sur la CrowPanel Advance (décision #250), testée en natif (`test/test_shift_probe`) : lue par la sonde directe
// (`DirectProbe.cpp`) et par l'essai du tampon rapide (`tools/bounce-trial/`). Ce qu'elle partage avec la sonde du Basic est dans `ProbeBasics.h`.
namespace ShiftProbe
{
    using namespace ProbeBasics;

    // Un réglage de la dalle : son nom sur les lignes `PROBE` et à l'écran, sa fréquence de pixel.
    struct Setting
    {
        const char *name;
        uint32_t pixelFrequencyHz;
    };

    // Le réglage actuel du jeu, le même ralenti, et le même par le pilote de l'ESP-IDF avec son bounce buffer.
    inline constexpr Setting Direct16{"direct16", RgbPanelProfiles::Advance.writeFrequencyHz};
    inline constexpr Setting Direct12{"direct12", 12000000};
    inline constexpr Setting Bounce16{"bounce16", RgbPanelProfiles::Advance.writeFrequencyHz};

    // Le réglage que la sonde directe joue à ce démarrage : le second après son propre redémarrage (le seul qu'elle demande), le premier après toute autre remise à zéro.
    inline const Setting &DirectSettingAtBoot(bool restartedByItself)
    {
        return restartedByItself ? Direct12 : Direct16;
    }

    // S0 : un écran de question dessiné une fois, puis plus rien (tout mouvement est un décalage) ; S5 : le chrono puis la case B qui clignote, comme à la sonde du Basic.
    enum class Scenario
    {
        StillImage,
        CountdownAndBlink
    };

    // Le nom court d'un scénario, celui des lignes `PROBE` et de l'écran.
    inline const char *Label(Scenario scenario)
    {
        switch (scenario)
        {
        case Scenario::StillImage:
            return "S0";
        case Scenario::CountdownAndBlink:
            return "S5";
        }
        return "";
    }

    // Le nom d'un scénario sur l'écran de pause.
    inline std::string Title(Scenario scenario)
    {
        const std::string label = Label(scenario);
        switch (scenario)
        {
        case Scenario::StillImage:
            return label + " · image fixe";
        case Scenario::CountdownAndBlink:
            return label + " · chrono et clignotement";
        }
        return label;
    }

    // Le palier de Wi-Fi d'un passage : connecté sans trafic, ou sous le flot UDP du PC.
    enum class Stage
    {
        Idle,
        Traffic
    };

    // Le nom court d'un palier, celui des lignes `PROBE`.
    inline const char *Label(Stage stage)
    {
        switch (stage)
        {
        case Stage::Idle:
            return "idle";
        case Stage::Traffic:
            return "traffic";
        }
        return "";
    }

    // Le nom d'un palier sur l'écran.
    inline const char *StageTitle(Stage stage)
    {
        switch (stage)
        {
        case Stage::Idle:
            return "Wi-Fi au repos";
        case Stage::Traffic:
            return "Wi-Fi + trafic";
        }
        return "";
    }

    struct Passage
    {
        Scenario scenario;
        Stage stage;
    };

    // L'ordre joué pour chaque réglage.
    inline constexpr std::array<Passage, 4> Passages{{{Scenario::StillImage, Stage::Idle},
                                                      {Scenario::CountdownAndBlink, Stage::Idle},
                                                      {Scenario::StillImage, Stage::Traffic},
                                                      {Scenario::CountdownAndBlink, Stage::Traffic}}};

    // L'en-tête de l'écran mesuré, à la place de « Question N ».
    inline std::string Header(Scenario scenario, const Setting &setting, Stage stage)
    {
        return std::string(Label(scenario)) + " · " + setting.name + " · " + StageTitle(stage);
    }

    // Les lignes du port série (`README.md`) : préfixe `PROBE `, mot-clé, puis les champs séparés par une espace.
    inline std::string StartLine(const Setting &setting)
    {
        return std::string("PROBE START ") + setting.name + " " + std::to_string(setting.pixelFrequencyHz);
    }

    // La fin de S0, sans durée : rien n'y est redessiné.
    inline std::string StillImageEndLine(Stage stage, uint32_t receivedBytes)
    {
        return ScenarioLine("END", Scenario::StillImage, stage) + " rx=" + std::to_string(receivedBytes);
    }

    // `bounce16` seulement : le pilote de la dalle n'a pas démarré, suivie de `PROBE DONE`.
    inline std::string PanelErrorLine()
    {
        return "PROBE ERROR PANEL";
    }
}

#endif
