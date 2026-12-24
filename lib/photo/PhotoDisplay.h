#ifndef PHOTO_DISPLAY_H
#define PHOTO_DISPLAY_H

#include <cstddef>
#include <cstdint>
#include "JpegHeader.h"

// Le dessin de la photo d'une question sur l'écran (US-FW-020 CA-8, CA-9) : sous le bandeau du haut, qui reste ; l'écran d'attente est recouvert.
class PhotoDisplay
{
public:
    virtual ~PhotoDisplay() = default;

    // Dessine le JPEG baseline de `size` octets, dont l'en-tête a donné `photoSize` ; faux si le décodage échoue.
    virtual bool ShowPhoto(const uint8_t *jpeg, size_t size, const JpegSize &photoSize) = 0;
};

#endif
