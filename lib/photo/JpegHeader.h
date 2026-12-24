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
    static constexpr size_t frameHeaderSize = 6; // précision, hauteur, largeur, nombre de composantes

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
    static constexpr size_t componentsOffset = 6;
    static constexpr size_t bytesPerComponent = 3; // identifiant, facteurs d'échantillonnage, table de quantification
    static constexpr uint8_t lastQuantizationTable = 3;

    // Les trois échantillonnages de la luminance que TJpgDec lit : 4:4:4, 4:2:2 et 4:2:0 ; Cb et Cr y sont toujours à 1 × 1.
    static bool IsReadableLuminanceSampling(uint8_t sampling)
    {
        return sampling == 0x11 || sampling == 0x21 || sampling == 0x22;
    }

    // L'en-tête de trame tel que le décodeur l'accepte : 8 bits, une composante (gris) ou trois (Y, Cb, Cr), échantillonnage lisible, tables de quantification 0 à 3, segment de la longueur exacte.
    // Le refuser ici laisse l'attente à l'écran ; un fichier que le décodeur refuse après le fond noir et le cadre n'a plus d'écran à laisser (CA-8).
    static std::optional<JpegSize> FrameSize(const uint8_t *header, size_t size)
    {
        if (size < frameHeaderSize || header[0] != sampleBits)
            return std::nullopt;
        const size_t components = header[5];
        if ((components != 1 && components != 3) || size != componentsOffset + bytesPerComponent * components)
            return std::nullopt;
        for (size_t component = 0; component < components; component++)
        {
            const uint8_t sampling = header[componentsOffset + bytesPerComponent * component + 1];
            const uint8_t quantizationTable = header[componentsOffset + bytesPerComponent * component + 2];
            const bool readableSampling = component == 0 ? IsReadableLuminanceSampling(sampling) : sampling == 0x11;
            if (!readableSampling || quantizationTable > lastQuantizationTable)
                return std::nullopt;
        }
        const int height = Read16(header + 1);
        const int width = Read16(header + 3);
        if (width == 0 || height == 0)
            return std::nullopt;
        return JpegSize{width, height};
    }
};

#endif
