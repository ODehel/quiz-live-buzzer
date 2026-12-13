#ifndef BOARD_CONTROLLER_H
#define BOARD_CONTROLLER_H

#include <cstdint>

// Le port du contrôleur de la carte (I²C : `WireBoardController`, US-FW-021 CA-13), tel que l'ampli du haut-parleur
// (`SpeakerAmplifier`) et le rétro-éclairage (`Backlight`, décision #198) l'utilisent : un octet de commande à la fois.
class BoardController
{
public:
    virtual ~BoardController() = default;

    // Envoie `command` au contrôleur et rend vrai s'il l'a reçue.
    virtual bool Send(uint8_t command) = 0;
};

#endif
