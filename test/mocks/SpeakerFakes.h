#ifndef SPEAKER_FAKES_H
#define SPEAKER_FAKES_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "Speaker.h"

// Le volume qui laisse les échantillons tels quels : les tests qui comparent des échantillons ne dépendent pas de la valeur de
// `SpeakerVolumePercent`, réglée à l'oreille au smoke test (US-FW-021 constat 5).
constexpr uint8_t FullScaleVolumePercent = 100;

// Haut-parleur factice, partagé par les suites de la sortie tamponnée et du lecteur de son (US-FW-021) : garde les échantillons
// pris, dans l'ordre ; chaque prise est bornée par `room` (sans limite par défaut), que le test pose avant le tour. Compte les
// demandes de silence (`silences`) et de lecture (`starts`), et garde les fréquences reçues, dans l'ordre.
class FakeSpeaker : public Speaker
{
public:
    std::vector<int16_t> played;
    size_t room = SIZE_MAX;
    int silences = 0;
    int starts = 0;
    std::vector<uint32_t> sampleRates;

    size_t TakeWithoutWaiting(const int16_t *samples, size_t count) override
    {
        const size_t taken = std::min(count, room);
        played.insert(played.end(), samples, samples + taken);
        room -= taken;
        return taken;
    }

    void Prepare(uint32_t sampleRate) override
    {
        sampleRates.push_back(sampleRate);
    }

    void Play() override
    {
        starts++;
    }

    void Silence() override
    {
        silences++;
    }
};

#endif
