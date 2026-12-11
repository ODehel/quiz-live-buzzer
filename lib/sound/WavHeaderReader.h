#ifndef WAV_HEADER_READER_H
#define WAV_HEADER_READER_H

#include <cstddef>
#include <cstdint>

class WavHeaderReader
{
public:
    enum class Verdict
    {
        NeedsMoreBytes,
        Accepted,
        Refused
    };

    size_t Feed(const uint8_t *bytes, size_t length)
    {
        size_t i = 0;
        for (; i < length && verdict == Verdict::NeedsMoreBytes; ++i, ++position)
        {
            if (position < 4 && bytes[i] != "RIFF"[position])
                verdict = Verdict::Refused;
            if (position >= 8 && position < 12 && bytes[i] != "WAVE"[position - 8])
                verdict = Verdict::Refused;
            if (position >= 20 && position < 22)
                formatCode |= static_cast<uint16_t>(bytes[i] << (8 * (position - 20)));
            if (position >= 22 && position < 24)
                channels |= static_cast<uint16_t>(bytes[i] << (8 * (position - 22)));
            if (position >= 24 && position < 28)
                sampleRate |= static_cast<uint32_t>(bytes[i]) << (8 * (position - 24));
            if (position >= 34 && position < 36)
                bitsPerSample |= static_cast<uint16_t>(bytes[i] << (8 * (position - 34)));
            if (position == 43)
                verdict = IsSupported() ? Verdict::Accepted : Verdict::Refused;
        }
        return i;
    }

    Verdict GetVerdict() const
    {
        return verdict;
    }

    uint32_t SampleRate() const
    {
        return sampleRate;
    }

    uint16_t Channels() const
    {
        return channels;
    }

private:
    bool IsSupported() const
    {
        return formatCode == 1 && bitsPerSample == 16 && channels >= 1 && channels <= 2 && sampleRate >= 8000 && sampleRate <= 48000;
    }

    Verdict verdict = Verdict::NeedsMoreBytes;
    size_t position = 0;
    uint16_t formatCode = 0;
    uint16_t channels = 0;
    uint16_t bitsPerSample = 0;
    uint32_t sampleRate = 0;
};

#endif
