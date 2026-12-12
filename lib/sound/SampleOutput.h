#ifndef SAMPLE_OUTPUT_H
#define SAMPLE_OUTPUT_H

#include <cstddef>
#include <cstdint>

// Le port de la sortie des échantillons mono 16 bits vers le haut-parleur (US-FW-021 CA-12, CA-13), tel que le téléchargeur
// l'écrit ; implémenté par `BufferedSampleOutput`, qui nourrit le haut-parleur I²S (`I2sSpeaker`, décision #184).
class SampleOutput
{
public:
    virtual ~SampleOutput() = default;

    // Le nombre d'échantillons que `Write` prend encore sans bloquer (CA-10).
    virtual size_t FreeSamples() const = 0;

    virtual void Write(int16_t sample) = 0;

    // La fréquence des échantillons qui suivent, lue dans l'en-tête du WAV (CA-12), donnée avant le premier d'entre eux.
    virtual void SetSampleRate(uint32_t sampleRate) = 0;
};

#endif
