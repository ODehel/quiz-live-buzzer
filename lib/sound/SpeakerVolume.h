#ifndef SPEAKER_VOLUME_H
#define SPEAKER_VOLUME_H

#include <cstdint>

// Le volume du haut-parleur, en pourcentage de la pleine échelle, de 0 à 100 (US-FW-021 CA-13, constat 5) : une constante de
// configuration, unique pour tous les sons, réglée à l'oreille au smoke test (D5 du jalon, choix d'Olivier du 2026-12-12).
// 100 : aucune atténuation, les échantillons partent tels quels. 10 : choix d'Olivier à l'oreille, le 2026-12-23, entre 5, 10, 15
// et 25.
constexpr uint8_t SpeakerVolumePercent = 10;

#endif
