#ifndef WAV_HEADER_READER_H
#define WAV_HEADER_READER_H

#include <cstddef>
#include <cstdint>

// Lit l'en-tête d'un WAV reçu en flux (US-FW-021 CA-12, partie format ; décisions #159 et #160) : nourri par morceaux de
// taille quelconque, un octet à la fois compris, il ne garde jamais le fichier : un champ de 16 octets au plus, et des
// compteurs pour les blocs sautés. Accepté : `RIFF` … `WAVE`, un seul bloc `fmt ` PCM (code 1, `WAVE_FORMAT_EXTENSIBLE`
// refusé) 16 bits, 1 ou 2 canaux, de 8 000 à 48 000 Hz inclus, puis un bloc `data` non vide, dont la taille est rendue.
// Les autres blocs avant `data` sont sautés, octet de bourrage compris. Tout le reste est refusé, dont `data` avant `fmt `
// et deux blocs `fmt `.
class WavHeaderReader
{
public:
    // Les limites du format accepté, publiées pour que les consommateurs dimensionnent leur trame dessus : bits d'un
    // échantillon, canaux au plus, octets d'un échantillon et de la plus grande trame (un échantillon par canal).
    static constexpr uint16_t supportedBitsPerSample = 16;
    static constexpr uint16_t maxChannels = 2;
    static constexpr size_t bytesPerSample = supportedBitsPerSample / 8;
    static constexpr size_t maxFrameSize = bytesPerSample * maxChannels;

    enum class Verdict
    {
        NeedsMoreBytes,
        Accepted,
        Refused
    };

    // Lit le morceau suivant du flux et rend le nombre de ses octets qui appartiennent à l'en-tête. Une fois `Accepted`,
    // l'audio commence à `bytes[rendu]` ; après un verdict, plus rien n'est lu (rend 0).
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

    // Valables une fois `Accepted`.
    uint32_t SampleRate() const
    {
        return sampleRate;
    }

    uint16_t Channels() const
    {
        return channels;
    }

    // Valable une fois `Accepted`, comme `SampleRate` et `Channels` : le nombre d'octets d'audio annoncés par `data`, sans
    // son octet de bourrage ; ce qui suit n'est pas de l'audio.
    uint32_t DataSize() const
    {
        return dataSize;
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
    static constexpr uint16_t pcmFormatCode = 1;
    static constexpr uint32_t minSampleRate = 8000;
    static constexpr uint32_t maxSampleRate = 48000;

    Verdict verdict = Verdict::NeedsMoreBytes;
    Step step = Step::RiffHeader;
    uint8_t field[formatBodySize] = {};
    size_t fieldSize = riffHeaderSize;
    size_t fieldFilled = 0;
    uint64_t bytesToSkip = 0;
    uint64_t formatBodyRest = 0;
    bool formatSeen = false;
    uint16_t formatCode = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    uint32_t dataSize = 0;

    bool IsSupported() const
    {
        return formatCode == pcmFormatCode && bitsPerSample == supportedBitsPerSample && channels >= 1 && channels <= maxChannels &&
               sampleRate >= minSampleRate && sampleRate <= maxSampleRate;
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

    // Un second bloc `fmt `, ou un bloc `fmt ` trop court pour dire ses bits, est refusé ; `data` clôt l'en-tête et est
    // refusé vide ; un bloc inconnu est sauté.
    void OnChunkHeaderRead()
    {
        if (FieldHasTextAt(0, "fmt "))
        {
            if (ChunkSize() < formatBodySize || formatSeen)
                verdict = Verdict::Refused;
            else
            {
                formatSeen = true;
                formatBodyRest = PaddedChunkSize() - formatBodySize;
                Expect(Step::FormatBody, formatBodySize);
            }
        }
        else if (FieldHasTextAt(0, "data"))
        {
            dataSize = ChunkSize();
            verdict = IsSupported() && dataSize > 0 ? Verdict::Accepted : Verdict::Refused;
        }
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
            // Code de format, canaux, fréquence, débit et alignement (ignorés, constat 14), bits par échantillon.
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
