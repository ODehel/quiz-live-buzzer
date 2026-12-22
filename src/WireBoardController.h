#ifndef WIRE_BOARD_CONTROLLER_H
#define WIRE_BOARD_CONTROLLER_H

#include <cstdint>
#include "BoardController.h"

// Le contrôleur de la CrowPanel Advance 5.0, cartes V1.2, V1.3 et V1.5, en I²C sur `Wire` : ampli du haut-parleur (US-FW-021 CA-13 ;
// décision #187) et rétro-éclairage (décision #198), d'après les exemples officiels d'Elecrow : adresse 0x30, sur le bus que le
// toucher GT911 (0x5D) partage ; ses broches sont celles du profil tactile de la carte (`TouchPanelProfiles::Advance`), passées au constructeur. Câblé par `main.cpp` pour l'env `esp32-advance` seulement (décision #200) : `setup()`
// ouvre le bus avec `Begin`, puis attend que les deux puces répondent (`BoardWakeUp`, décision #249), puis `Backlight::SwitchOn`, puis le toucher. Constaté sur une V1.5 (bus et rétro-éclairage) ; l'ampli, pas encore (dettes « Ampli du haut-parleur »). Sur la dalle
// du Basic (`esp32`), les GPIO 15 et 16 sont des lignes du bus RGB : rien ne le construit.
class WireBoardController : public BoardController
{
public:
    // Exemples Elecrow V1.2 et V1.3 (lesson-02 `OnlineAudio_large.ino`, lesson-10 `Mic_Record_5s_Playback.ino`, dépôt
    // Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 au commit a4aed2f) : contrôleur à 0x30.
    // Publique pour l'attente du démarrage, qui l'interroge (`WireI2cDevice`). Les broches du bus viennent du constructeur.
    static constexpr uint8_t Address = 0x30;

    WireBoardController(int sdaPin, int sclPin);

    // Ouvre le bus I²C de l'Advance.
    void Begin();

    bool Send(uint8_t command) override;

private:
    const int sdaPin;
    const int sclPin;
};

#endif
