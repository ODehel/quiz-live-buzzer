#include <gtest/gtest.h>
#include "JpegHeader.h"
#include "../mocks/JpegFiles.h"

// US-FW-020 CA-8 et CA-9 : le buzzer ne décode que du JPEG « baseline » ; sa taille, lue dans l'en-tête, sert à recadrer la photo (CA-9). Tout autre fichier est refusé avant d'être dessiné.
TEST(JpegHeaderTest, ReadsTheSizeOfABaselineJpeg)
{
    const std::vector<uint8_t> file = jpegfiles::Baseline(4032, 3024);

    const std::optional<JpegSize> size = JpegHeader::SizeOf(file.data(), file.size());

    ASSERT_TRUE(size.has_value());
    EXPECT_EQ(4032, size->width);
    EXPECT_EQ(3024, size->height);
}

TEST(JpegHeaderTest, ReadsTheSizeOfASmallBaselineJpeg)
{
    const std::vector<uint8_t> file = jpegfiles::Baseline(764, 400);

    EXPECT_EQ((std::optional<JpegSize>{JpegSize{764, 400}}), JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAProgressiveJpeg)
{
    const std::vector<uint8_t> file = jpegfiles::Progressive(800, 600);

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAnythingThatIsNotAJpeg)
{
    const std::vector<uint8_t> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D};

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(png.data(), png.size()));
}

TEST(JpegHeaderTest, RefusesAnEmptyFile)
{
    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(nullptr, 0));
}

TEST(JpegHeaderTest, RefusesAFileCutBeforeTheEndOfItsFrameHeader)
{
    const std::vector<uint8_t> file = jpegfiles::Baseline(800, 600);

    for (size_t length = 0; length < 30; length++)
        EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), length)) << "longueur " << length;
}

TEST(JpegHeaderTest, RefusesAFileWithNoFrameBeforeTheScan)
{
    const std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, 0xDA, 0x00, 0x08, 0x01, 0x01, 0x00, 0x00, 0x3F, 0x00};

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesASegmentLongerThanTheFile)
{
    const std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, 0xE0, 0xFF, 0xFF, 0x00};

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAFrameOfZeroPixels)
{
    const std::vector<uint8_t> noWidth = jpegfiles::Baseline(0, 600);
    const std::vector<uint8_t> noHeight = jpegfiles::Baseline(800, 0);

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(noWidth.data(), noWidth.size()));
    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(noHeight.data(), noHeight.size()));
}

TEST(JpegHeaderTest, RefusesASamplePrecisionOtherThanEightBits)
{
    const std::vector<uint8_t> file = jpegfiles::Jpeg(0xC0, 800, 600, 0, 12);

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

// Seul le SOF0 est décodé : l'étendu (SOF1), le sans perte (SOF3) et l'arithmétique (SOF9) sont refusés comme le progressif.
class UnsupportedFrameTest : public ::testing::TestWithParam<uint8_t>
{
};

TEST_P(UnsupportedFrameTest, IsRefused)
{
    const std::vector<uint8_t> file = jpegfiles::Jpeg(GetParam(), 800, 600);

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

INSTANTIATE_TEST_SUITE_P(EachKindOfFrame, UnsupportedFrameTest, ::testing::Values(0xC1, 0xC2, 0xC3, 0xC5, 0xC9, 0xCF));

// DHT (0xC4), JPG (0xC8) et DAC (0xCC) ne sont pas des trames : un en-tête qui en porte avant le SOF0 se lit normalement.
TEST(JpegHeaderTest, ReadsTheSizeAfterATableOfHuffmanCodes)
{
    std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, 0xC4, 0x00, 0x04, 0x00, 0x00};
    const std::vector<uint8_t> frame = jpegfiles::Baseline(640, 480);
    file.insert(file.end(), frame.begin() + 2, frame.end());

    EXPECT_EQ((std::optional<JpegSize>{JpegSize{640, 480}}), JpegHeader::SizeOf(file.data(), file.size()));
}
