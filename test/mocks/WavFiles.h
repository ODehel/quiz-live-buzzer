#ifndef WAV_FILES_H
#define WAV_FILES_H

#include <cstdint>
#include <initializer_list>
#include <vector>

// Fabrique de fichiers WAV pour les tests du lecteur d'en-tête et du décodeur de flux (US-FW-021 CA-12).
namespace wavfiles
{
using Bytes = std::vector<uint8_t>;

inline void AppendText(Bytes &bytes, const char *fourCharacters)
{
    for (int i = 0; i < 4; ++i)
        bytes.push_back(static_cast<uint8_t>(fourCharacters[i]));
}

inline void AppendLittleEndian(Bytes &bytes, uint32_t value, int size)
{
    for (int i = 0; i < size; ++i)
        bytes.push_back(static_cast<uint8_t>(value >> (8 * i)));
}

// Un bloc RIFF : identifiant, taille du corps, corps, puis l'octet de bourrage si la taille est impaire.
inline Bytes Chunk(const char *id, const Bytes &body)
{
    Bytes chunk;
    AppendText(chunk, id);
    AppendLittleEndian(chunk, static_cast<uint32_t>(body.size()), 4);
    chunk.insert(chunk.end(), body.begin(), body.end());
    if (body.size() % 2 == 1)
        chunk.push_back(0);
    return chunk;
}

// Le corps d'un bloc `fmt ` de 16 octets : code de format, canaux, fréquence, débit, alignement, bits.
inline Bytes FormatBody(uint16_t formatCode, uint16_t channels, uint32_t sampleRate, uint16_t bitsPerSample)
{
    Bytes body;
    AppendLittleEndian(body, formatCode, 2);
    AppendLittleEndian(body, channels, 2);
    AppendLittleEndian(body, sampleRate, 4);
    AppendLittleEndian(body, sampleRate * channels * bitsPerSample / 8, 4);
    AppendLittleEndian(body, channels * bitsPerSample / 8, 2);
    AppendLittleEndian(body, bitsPerSample, 2);
    return body;
}

// Un fichier `RIFF` … `WAVE` fait des blocs donnés, dans l'ordre.
inline Bytes Wav(std::initializer_list<Bytes> chunks)
{
    Bytes content;
    AppendText(content, "WAVE");
    for (const Bytes &chunk : chunks)
        content.insert(content.end(), chunk.begin(), chunk.end());
    Bytes file;
    AppendText(file, "RIFF");
    AppendLittleEndian(file, static_cast<uint32_t>(content.size()), 4);
    file.insert(file.end(), content.begin(), content.end());
    return file;
}

using Samples = std::vector<int16_t>;

// L'audio PCM 16 bits des échantillons donnés, petit-boutiste.
inline Bytes LittleEndianSamples(const Samples &samples)
{
    Bytes audio;
    for (int16_t sample : samples)
        AppendLittleEndian(audio, static_cast<uint16_t>(sample), 2);
    return audio;
}

// Un WAV PCM 16 bits mono à 16 kHz dont l'audio est la suite d'échantillons donnée.
inline Bytes MonoFileOf(const Samples &samples)
{
    return Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", LittleEndianSamples(samples))});
}
}

#endif
