#ifndef SAMPLE_OUTPUT_H
#define SAMPLE_OUTPUT_H

#include <cstdint>

// Le port de la sortie des échantillons mono 16 bits vers le haut-parleur (futur I²S, US-FW-021 CA-12, CA-13).
class SampleOutput
{
public:
    virtual ~SampleOutput() = default;
    virtual void Write(int16_t sample) = 0;
};

#endif
