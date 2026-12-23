#ifndef SPEAKER_VOLUME_H
#define SPEAKER_VOLUME_H

#include <cstdint>

// Le volume du haut-parleur, en pourcentage de la pleine échelle, de 0 à 100 (US-FW-021 CA-13, constat 5) : une constante de
// configuration, unique pour tous les sons, réglée à l'oreille au smoke test (D5 du jalon, choix d'Olivier du 2026-12-12).
// 100 : aucune atténuation, les échantillons partent tels quels. 25 : choix d'Olivier à l'oreille, le 2026-12-23, entre 25, 45, 70
// et 100 ; le plus faible proposé, à comparer à 10 et 15.
constexpr uint8_t SpeakerVolumePercent = 25;

#endif
