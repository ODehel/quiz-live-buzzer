# Essai du bounce buffer sur la CrowPanel Advance

Firmware jetable (décision #250) : le réglage `bounce16` de la sonde du décalage. Mêmes écrans, mêmes passages et même contrat du port série que [`tools/shift-probe/`](../shift-probe/README.md) ; seul le pilote
de la dalle change. Celui de l'ESP-IDF recopie d'avance quelques lignes de l'image de la PSRAM vers la SRAM interne (le « bounce buffer ») : le DMA de la dalle ne lit plus que la SRAM.

## Construire : un projet à part

Il lui faut l'ESP-IDF 5, donc un autre Arduino (3.3.9, par pioarduino 55.03.39) que le firmware (2.0.17). Les deux ne partagent pas une installation : poser `PLATFORMIO_CORE_DIR` sur un dossier à
lui, pour cette seule commande. Premier téléchargement : plus de 1 Go.

```powershell
cd tools/bounce-trial
$env:PLATFORMIO_CORE_DIR = "C:\Users\olivi\.pio-bounce"
pio run -e bounce-trial -t upload --upload-port COMx
Remove-Item Env:PLATFORMIO_CORE_DIR
```

Puis, à la racine, remettre le firmware normal : `pio run -e esp32-advance -t upload --upload-port COMx`. Même table de partitions : la configuration du buzzer reste dans `nvs`.

## Fichiers

- `BounceTrial.cpp` : le programme. `BouncePanel.h` : la dalle, sur laquelle `src/GfxScreen.h` dessine sans changement.
- `EspRgbSignals.h` : le profil de `lib/rendering/RgbPanelProfile.h` traduit pour le pilote de l'ESP-IDF, testé en natif par `test/test_shift_probe`.

## Lire le résultat

- **Image stable** : probant.
- **Image instable** : ne condamne pas le bounce buffer. Avec lui, la FAQ LCD d'Espressif demande une ligne de cache de 64 octets, et le code exécuté depuis la PSRAM ; les bibliothèques précompilées d'Arduino
  3.3.9 ont 32 octets et du code en flash. Y remédier demande de recompiler l'ESP-IDF.
- `CONFIG_LCD_RGB_RESTART_IN_VSYNC` est actif dans ces bibliothèques : un décalage peut se rattraper à l'image suivante. LovyanGFX relance aussi le DMA à chaque image.
- `bounce16` change **deux** choses à la fois par rapport à `direct16` : le pilote et la version d'Arduino (Wi-Fi compris).
