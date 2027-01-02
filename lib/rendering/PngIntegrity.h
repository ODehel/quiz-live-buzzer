#ifndef PNG_INTEGRITY_H
#define PNG_INTEGRITY_H

#include <array>
#include <cstddef>
#include <cstdint>

// Contrôle un PNG avant qu'il soit décodé (US-FW-014 CA-7). Le décodeur de LovyanGFX ne vérifie pas le CRC des blocs : un octet altéré dans LittleFS peut être dessiné tel quel, ou bloquer le décodeur.
// Le fichier doit être une signature suivie de blocs bien cadrés, dont le premier est IHDR et le dernier IEND, chacun avec son CRC-32 exact, sans octet après IEND.
class PngIntegrity
{
private:
    static constexpr std::array<uint8_t, 8> signature = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    static constexpr size_t lengthSize = 4;
    static constexpr size_t typeSize = 4;
    static constexpr size_t crcSize = 4;
    static constexpr size_t headerDataSize = 13;
    static constexpr uint32_t ihdr = 0x49484452;
    static constexpr uint32_t iend = 0x49454E44;

    static uint32_t Read32(const uint8_t *bytes)
    {
        return (static_cast<uint32_t>(bytes[0]) << 24) | (static_cast<uint32_t>(bytes[1]) << 16) | (static_cast<uint32_t>(bytes[2]) << 8) | bytes[3];
    }

    // CRC-32 de la norme PNG (polynôme 0xEDB88320), calculé bit à bit : une image de 20 Ko se contrôle en quelques millisecondes et n'occupe aucune table en RAM.
    static uint32_t Crc32(const uint8_t *bytes, size_t size)
    {
        uint32_t crc = 0xFFFFFFFF;
        for (size_t index = 0; index < size; ++index)
        {
            crc ^= bytes[index];
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320 : crc >> 1;
        }
        return ~crc;
    }

public:
    static bool IsIntact(const uint8_t *bytes, size_t size)
    {
        if (bytes == nullptr || size < signature.size())
            return false;
        for (size_t index = 0; index < signature.size(); ++index)
            if (bytes[index] != signature[index])
                return false;
        size_t position = signature.size();
        bool first = true;
        while (position < size)
        {
            if (size - position < lengthSize + typeSize + crcSize)
                return false;
            const uint32_t dataSize = Read32(bytes + position);
            if (dataSize > size - position - lengthSize - typeSize - crcSize)
                return false;
            const uint8_t *type = bytes + position + lengthSize;
            const uint32_t typeCode = Read32(type);
            if (first && (typeCode != ihdr || dataSize != headerDataSize))
                return false;
            first = false;
            const size_t checked = typeSize + dataSize;
            if (Crc32(type, checked) != Read32(type + checked))
                return false;
            position += lengthSize + checked + crcSize;
            if (typeCode == iend)
                return position == size;
        }
        return false;
    }
};

#endif
