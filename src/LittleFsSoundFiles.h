#ifndef LITTLEFS_SOUND_FILES_H
#define LITTLEFS_SOUND_FILES_H

#include <FS.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include "SoundFiles.h"

// Les fichiers des sons système, dans la partition de données `spiffs` montée en LittleFS (US-FW-021 CA-11 ; décision #254) : un
// fichier à la racine par `sound_id`, gravé par `pio run -t uploadfs` depuis `data/` (`scripts/generate-system-sounds.py`).
// L'Advance seule (le son du Basic reste muet). Une lecture de morceau est une lecture de flash : elle ne bloque pas le réseau (CA-10).
class LittleFsSoundFiles : public SoundFiles
{
private:
    bool isMounted = false;
    fs::File file;

public:
    // Monte la partition, sans la formater si elle est vide ou illisible. Faux sinon : aucun son système ne se joue, le jeu continue.
    bool Begin();

    bool Open(const std::string &name) override;
    size_t Read(uint8_t *bytes, size_t capacity) override;
    bool IsEnded() override;
    void Close() override;
};

#endif
