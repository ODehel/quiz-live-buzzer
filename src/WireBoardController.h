#ifndef WIRE_BOARD_CONTROLLER_H
#define WIRE_BOARD_CONTROLLER_H

#include <cstdint>
#include "BoardController.h"

// Le contrôleur de la CrowPanel Advance 5.0, cartes V1.2 et V1.3, en I²C sur `Wire` : ampli du haut-parleur (US-FW-021 CA-13 ;
// décision #187) et rétro-éclairage (décision #198), d'après les exemples officiels d'Elecrow : bus SDA GPIO 15, SCL GPIO 16,
// adresse 0x30, que le toucher GT911 (0x5D) partage. Câblé par `main.cpp` pour l'env `esp32-advance` seulement (décision #200) : `setup()`
// ouvre le bus avec `Begin`, puis `Backlight::SwitchOn`, puis le toucher. Jamais exécuté sur la carte (dettes « Ampli du haut-parleur »). Sur la dalle
// du Basic (`esp32`), les GPIO 15 et 16 sont des lignes du bus RGB : rien ne le construit.
class WireBoardController : public BoardController
{
public:
    // Ouvre le bus I²C de l'Advance.
    void Begin();

    bool Send(uint8_t command) override;
};

#endif
