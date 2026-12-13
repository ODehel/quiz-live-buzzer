#ifndef I2S_SPEAKER_H
#define I2S_SPEAKER_H

#include <cstddef>
#include <cstdint>
#include "Speaker.h"

// Le haut-parleur intégré de la CrowPanel Advance 5.0 en I²S (US-FW-021 CA-13 ; décision #184), sur le pilote I²S « legacy » du
// framework Arduino 2.0.17 (`driver/i2s.h`) : maître, émission seule, 16 bits, deux canaux : l'échantillon mono reçu part sur le
// gauche et sur le droit (décision #188). Aucun appel n'attend : les écritures ont un délai de 0 tick (CA-10). Non câblé : rien ne
// le construit et `setup()` n'appelle pas `Begin` ; l'amplificateur s'allume par `SpeakerAmplifier` (décision #187), non câblé non
// plus (dette « Sortie I²S : brochage de l'Advance 5.0 et microSD »).
class I2sSpeaker : public Speaker
{
public:
    // Installe le pilote I²S et règle ses broches (CA-13), à la fréquence des sons système (CA-11) jusqu'au premier jingle.
    void Begin();

    size_t TakeWithoutWaiting(const int16_t *samples, size_t count) override;
    void SetSampleRate(uint32_t sampleRate) override;
    void Silence() override;
};

#endif
