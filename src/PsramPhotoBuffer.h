#ifndef PSRAM_PHOTO_BUFFER_H
#define PSRAM_PHOTO_BUFFER_H

#include <cstddef>
#include <cstdint>
#include "PhotoBuffer.h"

// Le tampon du fichier de la photo d'une question (US-FW-020 CA-9), en PSRAM : `Reset` y réserve `capacity` octets, `Release` les rend. Sans PSRAM ou sans place, `Append` refuse et la photo est abandonnée.
class PsramPhotoBuffer : public PhotoBuffer
{
private:
    const size_t capacity;
    uint8_t *data = nullptr;
    size_t size = 0;

public:
    explicit PsramPhotoBuffer(size_t capacity) : capacity(capacity)
    {
    }

    ~PsramPhotoBuffer() override;

    void Reset() override;
    bool Append(const uint8_t *bytes, size_t count) override;
    const uint8_t *Data() const override;
    size_t Size() const override;
    void Release() override;
};

#endif
