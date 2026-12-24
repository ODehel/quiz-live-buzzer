#ifndef JPEG_HEADER_H
#define JPEG_HEADER_H

#include <cstddef>
#include <cstdint>
#include <optional>

struct JpegSize
{
    int width;
    int height;

    bool operator==(const JpegSize &other) const
    {
        return width == other.width && height == other.height;
    }
};

// Lit la taille d'un JPEG dans son en-tête, sans rien décoder (US-FW-020 CA-8, CA-9). Le décodeur de LovyanGFX ne lit que le JPEG « baseline » (SOF0, 8 bits) : un JPEG progressif,
// un autre format ou un fichier coupé avant la fin de son en-tête de trame rendent « rien », ce qui laisse l'attente à l'écran avant qu'un pixel soit dessiné.
class JpegHeader
{
private:
    static constexpr uint8_t markerPrefix = 0xFF;
    static constexpr uint8_t startOfImage = 0xD8;
    static constexpr uint8_t startOfScan = 0xDA;
    static constexpr uint8_t baselineFrame = 0xC0;
    static constexpr uint8_t sampleBits = 8;
    static constexpr size_t frameHeaderSize = 8; // précision, hauteur, largeur, nombre de composantes

    static int Read16(const uint8_t *bytes)
    {
        return (bytes[0] << 8) | bytes[1];
    }

    // Les marqueurs sans longueur : TEM, RSTn, SOI, EOI.
    static bool IsStandalone(uint8_t marker)
    {
        return marker == 0x01 || (marker >= 0xD0 && marker <= 0xD9);
    }

public:
    static std::optional<JpegSize> SizeOf(const uint8_t *bytes, size_t size)
    {
        if (bytes == nullptr || size < 2 || bytes[0] != markerPrefix || bytes[1] != startOfImage)
            return std::nullopt;
        size_t position = 2;
        while (position + 2 <= size)
        {
            if (bytes[position] != markerPrefix)
                return std::nullopt;
            const uint8_t marker = bytes[position + 1];
            if (marker == markerPrefix) // octet de remplissage
            {
                position++;
                continue;
            }
            position += 2;
            if (IsStandalone(marker))
                continue;
            if (marker == startOfScan || position + 2 > size)
                return std::nullopt;
            const size_t length = static_cast<size_t>(Read16(bytes + position));
            if (length < 2 || position + length > size)
                return std::nullopt;
            if (marker == baselineFrame)
                return FrameSize(bytes + position + 2, length - 2);
            // Tout autre SOFn (progressif, étendu, sans perte, arithmétique) n'est pas décodé ici.
            if (marker >= 0xC1 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
                return std::nullopt;
            position += length;
        }
        return std::nullopt;
    }

private:
    static std::optional<JpegSize> FrameSize(const uint8_t *header, size_t size)
    {
        if (size < frameHeaderSize || header[0] != sampleBits)
            return std::nullopt;
        const int height = Read16(header + 1);
        const int width = Read16(header + 3);
        if (width == 0 || height == 0)
            return std::nullopt;
        return JpegSize{width, height};
    }
};

#endif
