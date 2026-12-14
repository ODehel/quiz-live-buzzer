#ifndef WIRE_BOARD_CONTROLLER_H
#define WIRE_BOARD_CONTROLLER_H

#include <cstdint>
#include "BoardController.h"

// Le contrôleur de la CrowPanel Advance 5.0, cartes V1.2 et V1.3, en I²C sur `Wire` : ampli du haut-parleur (US-FW-021 CA-13 ;
// décision #187) et rétro-éclairage (décision #198), d'après les exemples officiels d'Elecrow : adresse 0x30, sur le bus que le
// toucher GT911 (0x5D) partage ; ses broches sont celles du profil tactile de la carte (`TouchPanelProfiles::Advance`), passées au constructeur. Câblé par `main.cpp` pour l'env `esp32-advance` seulement (décision #200) : `setup()`
// ouvre le bus avec `Begin`, puis `Backlight::SwitchOn`, puis le toucher. Jamais exécuté sur la carte (dettes « Ampli du haut-parleur »). Sur la dalle
// du Basic (`esp32`), les GPIO 15 et 16 sont des lignes du bus RGB : rien ne le construit.
class WireBoardController : public BoardController
{
public:
    WireBoardController(int sdaPin, int sclPin);

    // Ouvre le bus I²C de l'Advance.
    void Begin();

    bool Send(uint8_t command) override;

private:
    const int sdaPin;
    const int sclPin;
};

#endif
