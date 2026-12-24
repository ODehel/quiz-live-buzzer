#include <Arduino.h>
#include <cstdlib>
#include <cstring>
#include "PsramPhotoBuffer.h"

PsramPhotoBuffer::~PsramPhotoBuffer()
{
    Release();
}

void PsramPhotoBuffer::Reset()
{
    Release();
    data = static_cast<uint8_t *>(ps_malloc(capacity));
}

bool PsramPhotoBuffer::Append(const uint8_t *bytes, size_t count)
{
    if (data == nullptr || size + count > capacity)
        return false;
    memcpy(data + size, bytes, count);
    size += count;
    return true;
}

const uint8_t *PsramPhotoBuffer::Data() const
{
    return data;
}

size_t PsramPhotoBuffer::Size() const
{
    return size;
}

void PsramPhotoBuffer::Release()
{
    free(data);
    data = nullptr;
    size = 0;
}
