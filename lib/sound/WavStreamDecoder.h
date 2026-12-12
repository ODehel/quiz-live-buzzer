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
        if (ended)
            return;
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

    // Un flux arrêté avant la fin de son en-tête n'est pas décodable : refusé.
    Verdict GetVerdict() const
    {
        return ended && header.GetVerdict() == Verdict::NeedsMoreBytes ? Verdict::Refused : header.GetVerdict();
    }

    // Le flux s'est arrêté (fin de la réponse, coupure) : ce qui est arrivé est gardé, la trame incomplète du bout est
    // abandonnée, et plus rien n'est lu.
    void Finish()
    {
        ended = true;
    }

    // Vrai quand tous les octets annoncés par `data` sont lus, ou que le flux s'est arrêté avant : il n'a plus rien à rendre.
    bool IsFinished() const
    {
        return ended || (header.GetVerdict() == Verdict::Accepted && dataRead == header.DataSize());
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
    bool ended = false;
};

#endif
