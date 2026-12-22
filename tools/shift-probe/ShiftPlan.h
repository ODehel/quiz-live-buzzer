#ifndef SHIFT_PROBE_SHIFT_PLAN_H
#define SHIFT_PROBE_SHIFT_PLAN_H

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

    // Les lignes du port série (`README.md`) : préfixe `PROBE `, mot-clé, puis les champs séparés par une espace.
    inline std::string StartLine(const Setting &setting)
    {
        return std::string("PROBE START ") + setting.name + " " + std::to_string(setting.pixelFrequencyHz);
    }
}

#endif
