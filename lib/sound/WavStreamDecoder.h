#ifndef WAV_STREAM_DECODER_H
#define WAV_STREAM_DECODER_H

#include <cstddef>
#include <cstdint>
#include "WavHeaderReader.h"

class WavStreamDecoder
{
public:
    using Verdict = WavHeaderReader::Verdict;

    template <typename Sink> void Feed(const uint8_t *bytes, size_t length, Sink &&sink)
    {
        size_t used = header.Feed(bytes, length);
        if (header.GetVerdict() != Verdict::Accepted)
            return;
        const size_t frameSize = bytesPerSample * header.Channels();
        for (; used < length && dataRead < header.DataSize(); ++used, ++dataRead)
        {
            frame[frameFilled++] = bytes[used];
            if (frameFilled == frameSize)
            {
                sink(MixedSampleAt(frame, header.Channels()));
                frameFilled = 0;
            }
        }
    }

    Verdict GetVerdict() const
    {
        return header.GetVerdict();
    }

    // Vrai quand tous les octets annoncés par `data` sont lus : le flux n'a plus rien à rendre.
    bool IsFinished() const
    {
        return header.GetVerdict() == Verdict::Accepted && dataRead == header.DataSize();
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
    uint8_t frame[bytesPerSample * 2] = {};
    size_t frameFilled = 0;
    uint32_t dataRead = 0;
};

#endif
