#ifndef SPEAKER_H
#define SPEAKER_H

#include <cstddef>
#include <cstdint>

// Le port du haut-parleur (I²S : `I2sSpeaker`, US-FW-021 CA-13), tel que la sortie tamponnée le nourrit : échantillons mono
// 16 bits.
class Speaker
{
public:
    // La fréquence avant le premier `Prepare` : celle des sons système (CA-11).
    static constexpr uint32_t initialSampleRate = 16000;

    virtual ~Speaker() = default;

    // Un son commence, à cette fréquence (CA-12) : ce qui restait du précédent est perdu, et les échantillons qui suivent sont gardés
    // sans être joués jusqu'à `Play`.
    virtual void Prepare(uint32_t sampleRate) = 0;

    // Joue ce qui est gardé depuis `Prepare`, puis ce qui suit au fur et à mesure.
    virtual void Play() = 0;

    // Prend les premiers des `count` échantillons, autant qu'il peut sans bloquer (CA-10), et rend leur nombre.
    virtual size_t TakeWithoutWaiting(const int16_t *samples, size_t count) = 0;

    // Fait taire aussitôt ce que le haut-parleur a pris et pas encore joué (CA-5, CA-6).
    virtual void Silence() = 0;
};

#endif
