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
        altered[position] ^= 0x01;
        EXPECT_FALSE(Intact(altered)) << "byte " << position;
    }
}

TEST(PngIntegrityTest, EveryCutPngIsRefused)
{
    const std::vector<uint8_t> valid = ValidPng();
    for (size_t size = 0; size < valid.size(); ++size)
        EXPECT_FALSE(PngIntegrity::IsIntact(valid.data(), size)) << "size " << size;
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
