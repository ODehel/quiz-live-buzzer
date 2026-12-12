#ifndef SPEAKER_FAKES_H
#define SPEAKER_FAKES_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "Speaker.h"

// Haut-parleur factice, partagé par les suites de la sortie tamponnée et du lecteur de son (US-FW-021) : garde les échantillons
// pris, dans l'ordre ; chaque prise est bornée par `room` (sans limite par défaut), que le test pose avant le tour. Compte les
// demandes de silence (`silences`) et garde les fréquences reçues, dans l'ordre.
class FakeSpeaker : public Speaker
{
public:
    std::vector<int16_t> played;
    size_t room = SIZE_MAX;
    int silences = 0;
    std::vector<uint32_t> sampleRates;

    size_t TakeWithoutWaiting(const int16_t *samples, size_t count) override
    {
        const size_t taken = std::min(count, room);
        played.insert(played.end(), samples, samples + taken);
        room -= taken;
        return taken;
    }

    void SetSampleRate(uint32_t sampleRate) override
    {
        sampleRates.push_back(sampleRate);
    }

    void Silence() override
    {
        silences++;
    }
};

#endif
