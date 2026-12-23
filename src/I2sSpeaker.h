#ifndef I2S_SPEAKER_H
#define I2S_SPEAKER_H

#include <driver/i2s_std.h>
#include <cstddef>
#include <cstdint>
#include "Speaker.h"

// Le haut-parleur de la CrowPanel Advance 5.0 en I²S (US-FW-021 CA-13 ; décisions #184 et #253), sur le pilote de l'ESP-IDF 5
// (`driver/i2s_std.h`) : maître, émission seule, 16 bits, deux canaux : l'échantillon mono reçu part sur le gauche et sur le droit
// (décision #188). Aucune écriture n'attend (CA-10). L'Advance seule : ses broches sont des lignes de la dalle du Basic, dont le
// framework (Arduino 2.0.17) n'a pas ce pilote.
class I2sSpeaker : public Speaker
{
private:
    i2s_chan_handle_t channel = nullptr;
    uint32_t currentSampleRate = initialSampleRate;

    bool isRunning = false;

    void Rewind();

public:
    // Démarre le pilote sur ses broches (CA-13). Faux s'il n'a pas démarré : le haut-parleur reste muet, le jeu continue.
    bool Begin();

    void Prepare(uint32_t sampleRate) override;
    void Play() override;
    size_t TakeWithoutWaiting(const int16_t *samples, size_t count) override;
    void Silence() override;
};

#endif
