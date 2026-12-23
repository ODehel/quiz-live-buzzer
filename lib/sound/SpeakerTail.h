#ifndef SPEAKER_TAIL_H
#define SPEAKER_TAIL_H

#include <cstddef>
#include <cstdint>
#include "Speaker.h"

// Ce que le haut-parleur a pris et n'a pas encore joué (US-FW-021 CA-3, CA-13) : il prend jusqu'à une seconde de son d'avance, et
// ne dit pas où il en est. Le reste est déduit du temps écoulé depuis le départ du son, à sa fréquence ; avant ce départ, tout reste
// à jouer. Des échantillons pris pendant que d'autres se jouent les prolongent ; après un silence, le compte repart de la nouvelle prise.
class SpeakerTail
{
private:
    static constexpr uint64_t millisecondsPerSecond = 1000;

    uint32_t sampleRate = Speaker::initialSampleRate;
    bool started = false;
    unsigned long startedAt = 0;
    size_t taken = 0;

public:
    // Un son commence, à cette fréquence : le précédent ne compte plus, et rien ne s'écoule jusqu'à `Start`.
    void Prepare(uint32_t rate)
    {
        sampleRate = rate;
        started = false;
        Forget();
    }

    void Start(unsigned long now)
    {
        started = true;
        startedAt = now;
    }

    bool IsStarted() const
    {
        return started;
    }

    void OnTaken(size_t samples, unsigned long now)
    {
        if (started && Remaining(now) == 0)
        {
            startedAt = now;
            taken = 0;
        }
        taken += samples;
    }

    size_t Remaining(unsigned long now) const
    {
        if (!started)
            return taken;
        const uint64_t played = static_cast<uint64_t>(now - startedAt) * sampleRate / millisecondsPerSecond;
        return played >= taken ? 0 : taken - static_cast<size_t>(played);
    }

    void Forget()
    {
        taken = 0;
    }
};

#endif
