#ifndef WIRE_BOARD_CONTROLLER_H
#define WIRE_BOARD_CONTROLLER_H

#include <cstdint>
#include "BoardController.h"

// Le contrôleur de la CrowPanel Advance 5.0, cartes V1.2 et V1.3, en I²C sur `Wire` : ampli du haut-parleur (US-FW-021 CA-13 ;
// décision #187) et rétro-éclairage (décision #198), d'après les exemples officiels d'Elecrow : bus SDA GPIO 15, SCL GPIO 16,
// adresse 0x30, que le toucher GT911 (0x5D) partage. Non câblé : rien ne le construit et `setup()` n'appelle pas `Begin` ; sur la
// dalle de `main.cpp` (décision #1), les GPIO 15 et 16 sont des lignes du bus RGB (dette « Ampli du haut-parleur : GPIO 1, 15 et
// 16 sur le bus RGB du Basic »).
class WireBoardController : public BoardController
{
public:
    // Ouvre le bus I²C de l'Advance.
    void Begin();

    bool Send(uint8_t command) override;
};

#endif
