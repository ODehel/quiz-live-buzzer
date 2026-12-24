#ifndef PHOTO_BUFFER_H
#define PHOTO_BUFFER_H

#include <cstddef>
#include <cstdint>

// Où le chargeur range le fichier de la photo d'une question pendant qu'il arrive (US-FW-020 CA-9) : en production, la PSRAM de la carte, que `Release` rend dès la photo dessinée ou abandonnée.
class PhotoBuffer
{
public:
    virtual ~PhotoBuffer() = default;

    // Vide le tampon pour un nouveau fichier.
    virtual void Reset() = 0;

    // Ajoute les octets reçus ; faux si le tampon n'a plus de place (le fichier est alors abandonné).
    virtual bool Append(const uint8_t *bytes, size_t count) = 0;

    virtual const uint8_t *Data() const = 0;
    virtual size_t Size() const = 0;

    // Rend la mémoire du tampon.
    virtual void Release() = 0;
};

#endif
