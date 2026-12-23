#ifndef SPEAKER_H
#define SPEAKER_H

#include <cstddef>
#include <cstdint>

// Le port du haut-parleur (I²S : `I2sSpeaker`, US-FW-021 CA-13), tel que la sortie tamponnée le nourrit : échantillons mono
// 16 bits.
class Speaker
{
public:
    // La fréquence avant le premier `SetSampleRate` : celle des sons système (CA-11).
    static constexpr uint32_t initialSampleRate = 16000;

    virtual ~Speaker() = default;

    // Prend les premiers des `count` échantillons, autant qu'il peut sans bloquer (CA-10), et rend leur nombre.
    virtual size_t TakeWithoutWaiting(const int16_t *samples, size_t count) = 0;

    // La fréquence des échantillons qui suivent (CA-12).
    virtual void SetSampleRate(uint32_t sampleRate) = 0;

    // Fait taire aussitôt ce que le haut-parleur a pris et pas encore joué (CA-5, CA-6).
    virtual void Silence() = 0;
};

#endif
