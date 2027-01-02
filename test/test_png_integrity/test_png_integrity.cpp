#include <gtest/gtest.h>
#include <cstdint>
#include <vector>
#include "PngIntegrity.h"

// US-FW-014 CA-7 : le décodeur de LovyanGFX ne contrôle pas le CRC d'un PNG ; une image altérée est refusée avant d'être décodée, comme une image absente ou coupée.
namespace
{
    // Un PNG de 1 pixel rouge : signature, IHDR, IDAT, IEND, chacun avec son CRC.
    std::vector<uint8_t> ValidPng()
    {
        return {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0x1F, 0x15, 0xC4,
                0x89, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0xF8, 0xCF, 0xC0, 0xF0, 0x1F, 0x00, 0x05, 0x00, 0x01, 0xFF, 0x89, 0x99, 0x3D, 0x1D, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45,
                0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82};
    }

    // Volontairement recopié de la production : un oracle écrit à part, pour fabriquer des blocs aux CRC justes (le PNG en dur de `ValidPng` épingle, lui, le polynôme).
    uint32_t Crc32(const uint8_t *bytes, size_t size)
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

    // Un bloc bien formé : longueur, type, données, CRC juste.
    void AppendChunk(std::vector<uint8_t> &png, const char *type, const std::vector<uint8_t> &data, uint32_t declaredSize)
    {
        for (int shift = 24; shift >= 0; shift -= 8)
            png.push_back(static_cast<uint8_t>(declaredSize >> shift));
        const size_t typeStart = png.size();
        png.insert(png.end(), type, type + 4);
        png.insert(png.end(), data.begin(), data.end());
        const uint32_t crc = Crc32(png.data() + typeStart, 4 + data.size());
        for (int shift = 24; shift >= 0; shift -= 8)
            png.push_back(static_cast<uint8_t>(crc >> shift));
    }

    void AppendChunk(std::vector<uint8_t> &png, const char *type, const std::vector<uint8_t> &data)
    {
        AppendChunk(png, type, data, static_cast<uint32_t>(data.size()));
    }

    std::vector<uint8_t> Signature()
    {
        return {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    }

    bool Intact(const std::vector<uint8_t> &png)
    {
        return PngIntegrity::IsIntact(png.data(), png.size());
    }
}

TEST(PngIntegrityTest, AnUntouchedPngIsIntact)
{
    EXPECT_TRUE(Intact(ValidPng()));
}

TEST(PngIntegrityTest, ANullBufferIsNotIntact)
{
    EXPECT_FALSE(PngIntegrity::IsIntact(nullptr, 70));
}

TEST(PngIntegrityTest, EveryAlteredByteIsRefused)
{
    const std::vector<uint8_t> valid = ValidPng();
    for (size_t position = 0; position < valid.size(); ++position)
    {
        std::vector<uint8_t> altered = valid;
        for (const uint8_t mask : {0x01, 0x80, 0xFF})
        {
            altered[position] = valid[position] ^ mask;
            EXPECT_FALSE(Intact(altered)) << "byte " << position << " mask " << static_cast<int>(mask);
        }
    }
}

TEST(PngIntegrityTest, EveryCutPngIsRefused)
{
    const std::vector<uint8_t> valid = ValidPng();
    for (size_t size = 0; size < valid.size(); ++size)
    {
        const std::vector<uint8_t> cut(valid.begin(), valid.begin() + size); // un tampon à sa taille exacte : une lecture au-delà se verrait sous ASan
        EXPECT_FALSE(Intact(cut)) << "size " << size;
    }
}

TEST(PngIntegrityTest, AFileThatIsNotAPngIsRefused)
{
    const std::vector<uint8_t> text = {'n', 'o', 't', ' ', 'a', ' ', 'p', 'n', 'g'};
    EXPECT_FALSE(Intact(text));
}

TEST(PngIntegrityTest, BytesAfterTheEndChunkAreRefused)
{
    std::vector<uint8_t> png = ValidPng();
    png.push_back(0x00);
    EXPECT_FALSE(Intact(png));
}

TEST(PngIntegrityTest, AFirstChunkThatIsNotTheHeaderIsRefusedEvenWithAGoodCrc)
{
    std::vector<uint8_t> png = Signature();
    AppendChunk(png, "IDAT", {0x01, 0x02});
    AppendChunk(png, "IEND", {});
    EXPECT_FALSE(Intact(png));
}

TEST(PngIntegrityTest, AHeaderOfTheWrongSizeIsRefusedEvenWithAGoodCrc)
{
    std::vector<uint8_t> png = Signature();
    AppendChunk(png, "IHDR", std::vector<uint8_t>(12, 0));
    AppendChunk(png, "IEND", {});
    EXPECT_FALSE(Intact(png));
}

TEST(PngIntegrityTest, AWellFormedPngWithoutImageDataIsIntact)
{
    std::vector<uint8_t> png = Signature();
    AppendChunk(png, "IHDR", std::vector<uint8_t>(13, 0));
    AppendChunk(png, "IEND", {});
    EXPECT_TRUE(Intact(png));
}

TEST(PngIntegrityTest, AChunkLengthBeyondTheFileIsRefusedWhateverItsSize)
{
    for (const uint32_t declared : {0x7FFFFFFFu, 0x80000000u, 0xFFFFFFF3u, 0xFFFFFFF4u, 0xFFFFFFFFu})
    {
        std::vector<uint8_t> png = Signature();
        AppendChunk(png, "IHDR", std::vector<uint8_t>(13, 0));
        AppendChunk(png, "IDAT", {0x01}, declared);
        AppendChunk(png, "IEND", {});
        const std::vector<uint8_t> exact(png.begin(), png.end());
        EXPECT_FALSE(Intact(exact)) << "length " << declared;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
