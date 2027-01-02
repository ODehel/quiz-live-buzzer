#ifndef FIRMWARE_VERSION_H
#define FIRMWARE_VERSION_H

#include <string>

// La version SemVer du firmware (décision #289). Écrite ici une seule fois, à la main jamais : release-please la monte dans sa PR de release (`release-please-config.json`, `extra-files`).
// Le marqueur `x-release-please-version` désigne la ligne qu'il réécrit : ne pas le déplacer.
inline constexpr const char *FirmwareVersion = "0.1.0"; // x-release-please-version

// La ligne du port série au démarrage, sans fin de ligne. Un humain la lit au flashage (aucun smoke test ne la lit) ; la changer change ce qu'il voit.
inline std::string FirmwareVersionMessage()
{
    return std::string("Firmware version ") + FirmwareVersion + ".";
}

#endif
