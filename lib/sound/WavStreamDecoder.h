#ifndef WAV_STREAM_DECODER_H
#define WAV_STREAM_DECODER_H

#include <cstddef>
#include <cstdint>
#include "WavHeaderReader.h"

class WavStreamDecoder
{
public:
    template <typename Sink> void Feed(const uint8_t *bytes, size_t length, Sink &&sink)
    {
        size_t used = header.Feed(bytes, length);
        const size_t frameSize = bytesPerSample * header.Channels();
        for (; used + frameSize <= length; used += frameSize)
            sink(MixedSampleAt(bytes + used, header.Channels()));
    }

private:
    static constexpr size_t bytesPerSample = 2;

    // La moyenne des canaux d'une trame, calculée sur 32 bits : la somme de deux échantillons 16 bits ne déborde pas.
    static int16_t MixedSampleAt(const uint8_t *frame, uint16_t channels)
    {
        int32_t sum = 0;
        for (uint16_t channel = 0; channel < channels; ++channel)
            sum += static_cast<int16_t>(frame[bytesPerSample * channel] | frame[bytesPerSample * channel + 1] << 8);
        return static_cast<int16_t>(sum / channels);
    }

    WavHeaderReader header;
};

#endif
