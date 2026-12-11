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
        size_t used = 0;
        while (used < length && verdict == Verdict::NeedsMoreBytes)
        {
            if (bytesToSkip > 0)
            {
                const size_t skipped = bytesToSkip < length - used ? static_cast<size_t>(bytesToSkip) : length - used;
                bytesToSkip -= skipped;
                used += skipped;
                continue;
            }
            field[fieldFilled++] = bytes[used++];
            if (fieldFilled == fieldSize)
                OnFieldRead();
        }
        return used;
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
    enum class Step
    {
        RiffHeader,
        ChunkHeader,
        FormatBody
    };

    static constexpr size_t riffHeaderSize = 12;
    static constexpr size_t chunkHeaderSize = 8;
    static constexpr size_t formatBodySize = 16;

    Verdict verdict = Verdict::NeedsMoreBytes;
    Step step = Step::RiffHeader;
    uint8_t field[formatBodySize] = {};
    size_t fieldSize = riffHeaderSize;
    size_t fieldFilled = 0;
    uint64_t bytesToSkip = 0;
    uint64_t formatBodyRest = 0;
    uint16_t formatCode = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;

    bool IsSupported() const
    {
        return formatCode == 1 && bitsPerSample == 16 && channels >= 1 && channels <= 2 && sampleRate >= 8000 && sampleRate <= 48000;
    }

    bool FieldHasTextAt(size_t offset, const char *fourCharacters) const
    {
        for (size_t i = 0; i < 4; ++i)
            if (field[offset + i] != static_cast<uint8_t>(fourCharacters[i]))
                return false;
        return true;
    }

    uint32_t FieldLittleEndianAt(size_t offset, size_t size) const
    {
        uint32_t value = 0;
        for (size_t i = 0; i < size; ++i)
            value |= static_cast<uint32_t>(field[offset + i]) << (8 * i);
        return value;
    }

    void Expect(Step next, size_t size)
    {
        step = next;
        fieldSize = size;
        fieldFilled = 0;
    }

    uint32_t ChunkSize() const
    {
        return FieldLittleEndianAt(4, 4);
    }

    // Un bloc RIFF de taille impaire est suivi d'un octet de bourrage.
    uint64_t PaddedChunkSize() const
    {
        return static_cast<uint64_t>(ChunkSize()) + ChunkSize() % 2;
    }

    void OnChunkHeaderRead()
    {
        if (FieldHasTextAt(0, "fmt ") && ChunkSize() < formatBodySize)
            verdict = Verdict::Refused;
        else if (FieldHasTextAt(0, "fmt "))
        {
            formatBodyRest = PaddedChunkSize() - formatBodySize;
            Expect(Step::FormatBody, formatBodySize);
        }
        else if (FieldHasTextAt(0, "data"))
            verdict = IsSupported() ? Verdict::Accepted : Verdict::Refused;
        else
        {
            bytesToSkip = PaddedChunkSize();
            Expect(Step::ChunkHeader, chunkHeaderSize);
        }
    }

    void OnFieldRead()
    {
        switch (step)
        {
        case Step::RiffHeader:
            if (FieldHasTextAt(0, "RIFF") && FieldHasTextAt(8, "WAVE"))
                Expect(Step::ChunkHeader, chunkHeaderSize);
            else
                verdict = Verdict::Refused;
            return;
        case Step::ChunkHeader:
            OnChunkHeaderRead();
            return;
        case Step::FormatBody:
            formatCode = static_cast<uint16_t>(FieldLittleEndianAt(0, 2));
            channels = static_cast<uint16_t>(FieldLittleEndianAt(2, 2));
            sampleRate = FieldLittleEndianAt(4, 4);
            bitsPerSample = static_cast<uint16_t>(FieldLittleEndianAt(14, 2));
            bytesToSkip = formatBodyRest;
            Expect(Step::ChunkHeader, chunkHeaderSize);
            return;
        }
    }
};

#endif
