#ifndef RANDOM_SOURCE_H
#define RANDOM_SOURCE_H

#include <cstdint>

// Un nombre tiré au hasard sur 32 bits (`esp_random`, le générateur matériel, en production) : US-FW-022 CA-12.
class RandomSource
{
public:
    virtual ~RandomSource() = default;
    virtual uint32_t Next() = 0;
};

#endif
