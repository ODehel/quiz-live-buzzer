#ifndef SPEAKER_AMPLIFIER_H
#define SPEAKER_AMPLIFIER_H

#include <cstdint>
#include "BoardController.h"

// L'ampli du haut-parleur intégré de la CrowPanel Advance 5.0, cartes V1.2 et V1.3 (US-FW-021 CA-13 ; décision #187) : il
// s'allume par une commande au contrôleur de la carte. Allumé une seule fois, jamais coupé entre deux sons (choix d'Olivier,
// dette « Ampli du haut-parleur : jamais coupé hors lecture »). Non câblé : rien ne le construit.
class SpeakerAmplifier
{
public:
    explicit SpeakerAmplifier(BoardController &controller) : controller(controller) {}

    // Allume l'ampli et rend vrai si le contrôleur a reçu la commande ; faux sinon, sans réessai (constat 2).
    bool SwitchOn()
    {
        return controller.Send(switchOnCommand);
    }

private:
    // « 248 : Turn on the speaker » : exemples Elecrow V1.2 et V1.3, lesson-02 `OnlineAudio_large.ino` et lesson-10
    // `Mic_Record_5s_Playback.ino` (« Unmute the on-board amplifier ») ; la commande 0x17 de la V1.1 ne vaut pas ici.
    static constexpr uint8_t switchOnCommand = 248;

    BoardController &controller;
};

#endif
