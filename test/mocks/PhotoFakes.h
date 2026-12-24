#ifndef PHOTO_FAKES_H
#define PHOTO_FAKES_H

#include <algorithm>
#include <vector>
#include "PhotoBuffer.h"
#include "PhotoDisplay.h"

// Tampon factice : garde les octets reçus ; `capacity` limite sa place (sans limite par défaut) ; compte les remises à zéro et les rendus de mémoire.
class FakePhotoBuffer : public PhotoBuffer
{
public:
    std::vector<uint8_t> bytes;
    size_t capacity = SIZE_MAX;
    int resets = 0;
    int releases = 0;

    void Reset() override
    {
        bytes.clear();
        resets++;
    }

    bool Append(const uint8_t *data, size_t count) override
    {
        if (bytes.size() + count > capacity)
            return false;
        bytes.insert(bytes.end(), data, data + count);
        return true;
    }

    const uint8_t *Data() const override
    {
        return bytes.data();
    }

    size_t Size() const override
    {
        return bytes.size();
    }

    // Rendre la mémoire efface le fichier : un chargeur qui la rend avant d'avoir dessiné ne montre rien (en production, ce serait un usage après `free`).
    void Release() override
    {
        bytes.clear();
        releases++;
    }
};

// Écran factice : garde, pour chaque photo montrée, ses octets et sa taille lue ; `decodes` dit si le décodage réussit.
class FakePhotoDisplay : public PhotoDisplay
{
public:
    struct Shown
    {
        std::vector<uint8_t> jpeg;
        JpegSize photoSize;
    };

    std::vector<Shown> shown;
    bool decodes = true;

    bool ShowPhoto(const uint8_t *jpeg, size_t size, const JpegSize &photoSize) override
    {
        shown.push_back({std::vector<uint8_t>(jpeg, jpeg + size), photoSize});
        return decodes;
    }
};

#endif
