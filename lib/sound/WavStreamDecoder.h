#ifndef WAV_STREAM_DECODER_H
#define WAV_STREAM_DECODER_H

#include <cstddef>
#include <cstdint>
#include "WavHeaderReader.h"

// Décode un WAV reçu en flux en échantillons mono 16 bits (US-FW-021 CA-12, CA-8 ; décision #177) : nourri par morceaux de
// taille quelconque, un octet à la fois compris, il lit l'en-tête avec `WavHeaderReader`, puis rend chaque échantillon à un
// rappel `sink(int16_t)`. Mono : tel quel ; stéréo : moyenne des deux canaux. Il ne garde ni le fichier ni le morceau :
// l'en-tête, une trame de 4 octets au plus et des compteurs. Seuls les `DataSize()` octets annoncés par `data` sont lus, ce
// qui suit est ignoré ; une trame incomplète en fin de `data` ou de flux est abandonnée. Fichier refusé : aucun échantillon.
class WavStreamDecoder
{
public:
    using Verdict = WavHeaderReader::Verdict;

    // Les octets d'un échantillon d'un canal : le décodeur rend au plus un échantillon pour ce nombre d'octets reçus.
    static constexpr size_t bytesPerSample = 2;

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

    // Valable une fois l'en-tête accepté : la fréquence lue dans l'en-tête.
    uint32_t SampleRate() const
    {
        return header.SampleRate();
    }

    // Vrai quand tous les octets annoncés par `data` sont lus, ou que le flux s'est arrêté avant : il n'a plus rien à rendre.
    bool IsFinished() const
    {
        return ended || (header.GetVerdict() == Verdict::Accepted && dataRead == header.DataSize());
    }

private:
    static constexpr size_t maxChannels = 2;

    // La moyenne des canaux d'une trame, calculée sur 32 bits : la somme de deux échantillons 16 bits ne déborde pas.
    static int16_t MixedSampleAt(const uint8_t *frameBytes, uint16_t channels)
    {
        int32_t sum = 0;
        for (uint16_t channel = 0; channel < channels; ++channel)
            sum += static_cast<int16_t>(frameBytes[bytesPerSample * channel] | frameBytes[bytesPerSample * channel + 1] << 8);
        return static_cast<int16_t>(sum / channels);
    }

    WavHeaderReader header;
    uint8_t frame[bytesPerSample * maxChannels] = {};
    size_t frameFilled = 0;
    uint32_t dataRead = 0;
    bool ended = false;
};

#endif
