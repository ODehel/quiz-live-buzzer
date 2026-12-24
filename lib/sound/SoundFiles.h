#ifndef SOUND_FILES_H
#define SOUND_FILES_H

#include <cstddef>
#include <cstdint>
#include <string>

// Le port des fichiers de sons gardés dans la partition de données du buzzer (US-FW-021 CA-11), tel que `SystemSoundReader` les
// lit. Aucun appel ne dépasse une lecture de flash (CA-10).
class SoundFiles
{
public:
    virtual ~SoundFiles() = default;

    // Ouvre le fichier `name` (« BUZZ_PRESSED.wav ») ; faux s'il est absent ou illisible. Un seul fichier est ouvert à la fois.
    virtual bool Open(const std::string &name) = 0;

    // Copie dans `bytes` au plus `capacity` des octets du fichier ouvert pas encore lus, et rend leur nombre ; 0 si la capacité est nulle.
    virtual size_t Read(uint8_t *bytes, size_t capacity) = 0;

    // Vrai quand tous les octets du fichier ouvert ont été lus.
    virtual bool IsEnded() = 0;

    // Ferme le fichier ouvert ; sans effet s'il n'y en a pas.
    virtual void Close() = 0;
};

#endif
