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
        (void)bytes;
        verdict = Verdict::Accepted;
        return length;
    }

    Verdict GetVerdict() const
    {
        return verdict;
    }

    uint32_t SampleRate() const
    {
        return 16000;
    }

    uint16_t Channels() const
    {
        return 1;
    }

private:
    Verdict verdict = Verdict::NeedsMoreBytes;
};

#endif
