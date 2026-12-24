#ifndef JPEG_FILES_H
#define JPEG_FILES_H

#include <cstddef>
#include <cstdint>
#include <vector>

// Des en-têtes JPEG minimaux pour les essais de la photo d'une question (US-FW-020 CA-8, CA-9) : ils ne portent aucun pixel, seuls le début (SOI, APP0, SOF) et la fin (EOI) comptent.
namespace jpegfiles
{
inline void Append(std::vector<uint8_t> &bytes, std::initializer_list<uint8_t> more)
{
    bytes.insert(bytes.end(), more);
}

// Un JPEG « baseline » (SOF0) ou « progressif » (SOF2) de la taille dite, suivi de `padding` octets de données puis du marqueur de fin.
inline std::vector<uint8_t> Jpeg(uint8_t startOfFrame, int width, int height, size_t padding = 0, uint8_t precision = 8)
{
    std::vector<uint8_t> bytes;
    Append(bytes, {0xFF, 0xD8});
    Append(bytes, {0xFF, 0xE0, 0x00, 0x10, 'J', 'F', 'I', 'F', 0x00, 0x01, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00}); // APP0, 16 octets
    Append(bytes, {0xFF, startOfFrame, 0x00, 0x11, precision, static_cast<uint8_t>(height >> 8), static_cast<uint8_t>(height & 0xFF),
                   static_cast<uint8_t>(width >> 8), static_cast<uint8_t>(width & 0xFF), 0x03, 0x01, 0x22, 0x00, 0x02, 0x11, 0x01, 0x03, 0x11, 0x01});
    bytes.insert(bytes.end(), padding, 0x55);
    Append(bytes, {0xFF, 0xD9});
    return bytes;
}

struct Component
{
    uint8_t id;
    uint8_t sampling;
    uint8_t quantizationTable;
};

// Un JPEG baseline dont l'en-tête de trame décrit exactement ces composantes ; `lengthOffset` fausse la longueur annoncée du segment.
inline std::vector<uint8_t> WithComponents(int width, int height, const std::vector<Component> &components, int lengthOffset = 0)
{
    std::vector<uint8_t> bytes;
    Append(bytes, {0xFF, 0xD8});
    const int length = 8 + 3 * static_cast<int>(components.size()) + lengthOffset;
    Append(bytes, {0xFF, 0xC0, static_cast<uint8_t>(length >> 8), static_cast<uint8_t>(length & 0xFF), 8, static_cast<uint8_t>(height >> 8), static_cast<uint8_t>(height & 0xFF),
                   static_cast<uint8_t>(width >> 8), static_cast<uint8_t>(width & 0xFF), static_cast<uint8_t>(components.size())});
    for (const Component &component : components)
        Append(bytes, {component.id, component.sampling, component.quantizationTable});
    Append(bytes, {0xFF, 0xD9});
    return bytes;
}

inline std::vector<uint8_t> Baseline(int width, int height, size_t padding = 0)
{
    return Jpeg(0xC0, width, height, padding);
}

inline std::vector<uint8_t> Progressive(int width, int height)
{
    return Jpeg(0xC2, width, height);
}
}

#endif
