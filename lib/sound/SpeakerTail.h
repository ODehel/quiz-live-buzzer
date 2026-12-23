#ifndef SPEAKER_TAIL_H
#define SPEAKER_TAIL_H

#include <cstddef>
#include <cstdint>
#include "Speaker.h"

// Ce que le haut-parleur a pris et n'a pas encore joué (US-FW-021 CA-3, CA-13) : il prend jusqu'à une seconde de son d'avance, et
// ne dit pas où il en est. Le reste est déduit du temps écoulé, à la fréquence du son. Des échantillons pris pendant que d'autres
// se jouent les prolongent ; après un silence, le compte repart de la nouvelle prise.
class SpeakerTail
{
private:
    static constexpr uint64_t millisecondsPerSecond = 1000;

    uint32_t sampleRate = Speaker::initialSampleRate;
    unsigned long startedAt = 0;
    size_t taken = 0;

public:
    void SetSampleRate(uint32_t rate)
    {
        sampleRate = rate;
        Forget();
    }

    void OnTaken(size_t samples, unsigned long now)
    {
        if (Remaining(now) == 0)
        {
            startedAt = now;
            taken = 0;
        }
        taken += samples;
    }

    size_t Remaining(unsigned long now) const
    {
        const uint64_t played = static_cast<uint64_t>(now - startedAt) * sampleRate / millisecondsPerSecond;
        return played >= taken ? 0 : taken - static_cast<size_t>(played);
    }

    void Forget()
    {
        taken = 0;
    }
};

#endif
