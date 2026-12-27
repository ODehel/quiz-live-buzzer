#include <gtest/gtest.h>
#include <climits>
#include "JpegHeader.h"
#include "../mocks/JpegFiles.h"
#include "PhotoLayout.h"
#include "PhotoLoader.h"
#include "../mocks/JingleDownloadFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/PhotoFakes.h"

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

// Ce que le décodeur de LovyanGFX (TJpgDec) lit de l'en-tête de trame : une composante (gris) ou trois (Y, Cb, Cr), Y en 4:4:4, 4:2:2 ou 4:2:0, Cb et Cr à 1 × 1, tables de quantification 0 à 3.
// Tout le reste (CMYK, 4:4:0, 4:1:1…) est refusé avant d'effacer l'attente, plutôt que d'échouer au décodage.
using jpegfiles::Component;

TEST(JpegHeaderTest, ReadsAGrayscaleJpeg)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x11, 0}});

    EXPECT_EQ((std::optional<JpegSize>{JpegSize{640, 480}}), JpegHeader::SizeOf(file.data(), file.size()));
}

class ReadableSamplingTest : public ::testing::TestWithParam<uint8_t>
{
};

TEST_P(ReadableSamplingTest, IsReadAsAColourJpeg)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, GetParam(), 0}, Component{2, 0x11, 1}, Component{3, 0x11, 1}});

    EXPECT_EQ((std::optional<JpegSize>{JpegSize{640, 480}}), JpegHeader::SizeOf(file.data(), file.size()));
}

INSTANTIATE_TEST_SUITE_P(FourFourFourFourTwoTwoAndFourTwoZero, ReadableSamplingTest, ::testing::Values(0x11, 0x21, 0x22));

TEST(JpegHeaderTest, RefusesAJpegOfFourComponents)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x11, 0}, Component{2, 0x11, 0}, Component{3, 0x11, 0}, Component{4, 0x11, 0}});

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAJpegOfTwoComponents)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x11, 0}, Component{2, 0x11, 0}});

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesALuminanceSamplingTheDecoderDoesNotRead)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x12, 0}, Component{2, 0x11, 1}, Component{3, 0x11, 1}});

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAChrominanceSamplingOtherThanOneByOne)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x22, 0}, Component{2, 0x22, 1}, Component{3, 0x11, 1}});

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAQuantizationTableAboveThree)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x22, 4}, Component{2, 0x11, 1}, Component{3, 0x11, 1}});

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, ReadsTheLastQuantizationTable)
{
    const std::vector<uint8_t> file = jpegfiles::WithComponents(640, 480, {Component{1, 0x22, 3}, Component{2, 0x11, 3}, Component{3, 0x11, 3}});

    EXPECT_TRUE(JpegHeader::SizeOf(file.data(), file.size()).has_value());
}

TEST(JpegHeaderTest, RefusesAFrameSegmentWhoseLengthDoesNotMatchItsComponents)
{
    const std::vector<uint8_t> longer = jpegfiles::WithComponents(640, 480, {Component{1, 0x22, 0}, Component{2, 0x11, 1}, Component{3, 0x11, 1}}, 1);
    const std::vector<uint8_t> shorter = jpegfiles::WithComponents(640, 480, {Component{1, 0x22, 0}, Component{2, 0x11, 1}, Component{3, 0x11, 1}}, -1);

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(longer.data(), longer.size()));
    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(shorter.data(), shorter.size()));
}

TEST(JpegHeaderTest, RefusesAFrameSegmentWithNothingAfterItsLength)
{
    const std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, 0xC0, 0x00, 0x02};

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, RefusesAFileWhoseSecondByteIsNotTheStartOfImage)
{
    std::vector<uint8_t> file = jpegfiles::Baseline(640, 480);
    file[1] = 0xD9;

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
}

TEST(JpegHeaderTest, SkipsMarkersWithoutLengthAndFillBytesBeforeTheFrame)
{
    std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, 0x01, 0xFF, 0xD0, 0xFF, 0xFF, 0xFF, 0xD7};
    const std::vector<uint8_t> frame = jpegfiles::Baseline(320, 200);
    file.insert(file.end(), frame.begin() + 20, frame.end()); // à partir du SOF0 : après SOI (2) et APP0 (18)

    EXPECT_EQ((std::optional<JpegSize>{JpegSize{320, 200}}), JpegHeader::SizeOf(file.data(), file.size()));
}

class SegmentWithoutAFrameTest : public ::testing::TestWithParam<uint8_t>
{
};

TEST_P(SegmentWithoutAFrameTest, IsSkippedLikeAnyOtherSegment)
{
    std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, GetParam(), 0x00, 0x04, 0x00, 0x00};
    const std::vector<uint8_t> frame = jpegfiles::Baseline(640, 480);
    file.insert(file.end(), frame.begin() + 20, frame.end());

    EXPECT_EQ((std::optional<JpegSize>{JpegSize{640, 480}}), JpegHeader::SizeOf(file.data(), file.size()));
}

INSTANTIATE_TEST_SUITE_P(DhtJpgAndDac, SegmentWithoutAFrameTest, ::testing::Values(0xC4, 0xC8, 0xCC));

TEST(JpegHeaderTest, RefusesAMarkerCutBeforeItsLength)
{
    const std::vector<uint8_t> file = {0xFF, 0xD8, 0xFF, 0xE0};
    const std::vector<uint8_t> oneByte = {0xFF, 0xD8, 0xFF, 0xE0, 0x00};

    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(file.data(), file.size()));
    EXPECT_EQ(std::nullopt, JpegHeader::SizeOf(oneByte.data(), oneByte.size()));
}

// US-FW-020 CA-9 : la photo est recadrée au centre (cover) dans 764 × 400 px, sous le bandeau du haut, avec un cadre blanc.
namespace
{
constexpr int ScreenWidth = 800;
constexpr int ScreenHeight = 480;
}

TEST(PhotoLayoutTest, CentersTheFrameOf764By400PixelsUnderTheTopBar)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{764, 400}, ScreenWidth, ScreenHeight);

    EXPECT_EQ(18, placement.frameX);
    EXPECT_EQ(70, placement.frameY);
    EXPECT_EQ(764, placement.frameWidth);
    EXPECT_EQ(400, placement.frameHeight);
}

TEST(PhotoLayoutTest, KeepsAWhiteBorderAroundThePhoto)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{764, 400}, ScreenWidth, ScreenHeight);

    EXPECT_EQ(2, PhotoLayout::BorderWidth);
    EXPECT_EQ(placement.frameX + PhotoLayout::BorderWidth, placement.windowX);
    EXPECT_EQ(placement.frameY + PhotoLayout::BorderWidth, placement.windowY);
    EXPECT_EQ(764 - 2 * PhotoLayout::BorderWidth, placement.windowWidth);
    EXPECT_EQ(400 - 2 * PhotoLayout::BorderWidth, placement.windowHeight);
}

TEST(PhotoLayoutTest, ScalesAPhotoOfTheWindowRatioWithoutCropping)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{1520, 792}, ScreenWidth, ScreenHeight);

    EXPECT_FLOAT_EQ(0.5f, placement.scale);
    EXPECT_EQ(placement.windowX, placement.originX);
    EXPECT_EQ(placement.windowY, placement.originY);
}

TEST(PhotoLayoutTest, CropsTheSidesOfAPhotoWiderThanTheWindow)
{
    // 3000 × 1000 : la hauteur remplit la fenêtre (396 px), 1188 px de large, 214 px rognés de chaque côté.
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{3000, 1000}, ScreenWidth, ScreenHeight);

    EXPECT_FLOAT_EQ(0.396f, placement.scale);
    EXPECT_EQ(placement.windowX + (760 - 1188) / 2, placement.originX);
    EXPECT_EQ(placement.windowY, placement.originY);
}

TEST(PhotoLayoutTest, CropsTheTopAndBottomOfAPhotoTallerThanTheWindow)
{
    // 3024 × 4032 (portrait) : la largeur remplit la fenêtre (760 px), 1013 px de haut, rognés au centre.
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{3024, 4032}, ScreenWidth, ScreenHeight);

    EXPECT_NEAR(760.0f / 3024.0f, placement.scale, 0.0001f);
    EXPECT_EQ(placement.windowX, placement.originX);
    EXPECT_EQ(placement.windowY + (396 - 1013) / 2, placement.originY);
}

TEST(PhotoLayoutTest, EnlargesAPhotoSmallerThanTheWindow)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{380, 198}, ScreenWidth, ScreenHeight);

    EXPECT_FLOAT_EQ(2.0f, placement.scale);
}

namespace
{
constexpr unsigned long TimeoutMilliseconds = 10000;
constexpr size_t MaxBytes = 1024 * 1024;
const std::string PhotoUrl = "https://192.168.1.183:3000/uploads/questions/q3-image.jpg";
const std::string AcceptedToken = "eyJ.accepted.token";
}

// US-FW-020 CA-8 et CA-9 : le chargeur télécharge la photo en flux, sans bloquer la boucle, et ne la montre que lorsqu'elle est entière, lisible et de moins de 1 Mo.
class PhotoLoaderTest : public ::testing::Test
{
protected:
    FakeHttpStream http;
    FakeClock clock;
    FakeCurrentTokenReader tokenReader;
    FakePhotoBuffer buffer;
    FakePhotoDisplay display;
    PhotoLoader loader{http, clock, tokenReader, buffer, display, TimeoutMilliseconds, MaxBytes};

    void SetUp() override
    {
        tokenReader.token = AcceptedToken;
    }

    // La photo arrive en entier : réponse 200, octets, fin.
    void Deliver(const std::vector<uint8_t> &file)
    {
        http.Answer(200);
        http.Receive(file);
        http.End();
    }
};

TEST_F(PhotoLoaderTest, SendsTheGetOfTheUrlWithTheAcceptedToken)
{
    loader.Request(PhotoUrl);

    ASSERT_EQ(1u, http.requests.size());
    EXPECT_EQ(PhotoUrl, http.requests[0].url);
    EXPECT_EQ("Bearer " + AcceptedToken, http.requests[0].authorization);
}

TEST_F(PhotoLoaderTest, ShowsTheWholePhotoOnceItHasArrived)
{
    const std::vector<uint8_t> file = jpegfiles::Baseline(4032, 3024, 5000);
    loader.Request(PhotoUrl);
    Deliver(file);

    loader.Advance();

    ASSERT_EQ(1u, display.shown.size());
    EXPECT_EQ(file, display.shown[0].jpeg);
    EXPECT_EQ((JpegSize{4032, 3024}), display.shown[0].photoSize);
}

TEST_F(PhotoLoaderTest, ReleasesTheBufferAndClosesTheStreamOnceThePhotoIsShown)
{
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Baseline(800, 600));

    loader.Advance();

    EXPECT_EQ(1, buffer.releases);
    EXPECT_EQ(1, http.closes);
}

TEST_F(PhotoLoaderTest, ShowsNothingBeforeTheEndOfTheFile)
{
    loader.Request(PhotoUrl);
    http.Answer(200);
    http.Receive(jpegfiles::Baseline(800, 600, 100));

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(0, http.closes);
}

TEST_F(PhotoLoaderTest, AssemblesAPhotoThatArrivesInSeveralTurns)
{
    const std::vector<uint8_t> file = jpegfiles::Baseline(1200, 800, 3000);
    loader.Request(PhotoUrl);
    http.Answer(200);
    http.Receive(std::vector<uint8_t>(file.begin(), file.begin() + 1000));
    loader.Advance();
    clock.Advance(500);
    http.Receive(std::vector<uint8_t>(file.begin() + 1000, file.end()));
    http.End();

    loader.Advance();

    ASSERT_EQ(1u, display.shown.size());
    EXPECT_EQ(file, display.shown[0].jpeg);
}

TEST_F(PhotoLoaderTest, WaitsForTheAnswerWithoutShowingAnything)
{
    loader.Request(PhotoUrl);

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(0, http.closes);
}

TEST_F(PhotoLoaderTest, SendsNoRequestWithoutAnAcceptedToken)
{
    tokenReader.token.clear();

    loader.Request(PhotoUrl);
    loader.Advance();

    EXPECT_TRUE(http.requests.empty());
    EXPECT_TRUE(display.shown.empty());
}

TEST_F(PhotoLoaderTest, GivesUpOnAnAnswerOtherThan200)
{
    loader.Request(PhotoUrl);
    http.Answer(404);
    http.Receive(jpegfiles::Baseline(800, 600));
    http.End();

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
}

TEST_F(PhotoLoaderTest, GivesUpWhenTheHubIsUnreachable)
{
    loader.Request(PhotoUrl);
    http.Answer(-1);

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
}

TEST_F(PhotoLoaderTest, GivesUpTenSecondsAfterTheRequest)
{
    loader.Request(PhotoUrl);
    http.Answer(200);
    http.Receive(jpegfiles::Baseline(800, 600, 100));
    clock.Advance(TimeoutMilliseconds - 1);
    loader.Advance();
    EXPECT_EQ(0, http.closes);

    clock.Advance(1);
    loader.Advance();

    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
    http.End();
    loader.Advance();
    EXPECT_TRUE(display.shown.empty());
}

TEST_F(PhotoLoaderTest, GivesUpOnAPhotoOverTheLimit)
{
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Baseline(800, 600, MaxBytes));

    for (int turn = 0; turn < 200; turn++)
        loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
}

TEST_F(PhotoLoaderTest, AcceptsAPhotoOfExactlyTheLimit)
{
    std::vector<uint8_t> file = jpegfiles::Baseline(800, 600);
    file.insert(file.end() - 2, MaxBytes - file.size(), 0x55);
    ASSERT_EQ(MaxBytes, file.size());
    loader.Request(PhotoUrl);
    Deliver(file);

    for (int turn = 0; turn < 200; turn++)
        loader.Advance();

    EXPECT_EQ(1u, display.shown.size());
}

TEST_F(PhotoLoaderTest, GivesUpWhenTheBufferHasNoMoreRoom)
{
    buffer.capacity = 100;
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Baseline(800, 600, 1000));

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
}

TEST_F(PhotoLoaderTest, ShowsNothingForAProgressiveJpeg)
{
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Progressive(800, 600));

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, buffer.releases);
}

TEST_F(PhotoLoaderTest, ShowsNothingForAFileThatIsNotAJpeg)
{
    loader.Request(PhotoUrl);
    Deliver({'G', 'I', 'F', '8', '9', 'a', 0x01, 0x00});

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
}

TEST_F(PhotoLoaderTest, ShowsNothingForAnEmptyAnswer)
{
    loader.Request(PhotoUrl);
    Deliver({});

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
}

TEST_F(PhotoLoaderTest, ReleasesTheBufferWhenThePhotoCannotBeDecoded)
{
    display.decodes = false;
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Baseline(800, 600));

    loader.Advance();

    EXPECT_EQ(1, buffer.releases);
    EXPECT_EQ(1, http.closes);
}

TEST_F(PhotoLoaderTest, ShowsNothingOnceCancelledEvenIfTheFileArrivesLater)
{
    loader.Request(PhotoUrl);
    http.Answer(200);
    loader.Cancel();

    Deliver(jpegfiles::Baseline(800, 600));
    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
}

TEST_F(PhotoLoaderTest, ClosesNothingWhenCancelledWithNoRequest)
{
    loader.Cancel();

    EXPECT_EQ(0, http.closes);
    EXPECT_EQ(0, buffer.releases);
}

TEST_F(PhotoLoaderTest, ClosesNothingWhenCancelledAfterTheEnd)
{
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Baseline(800, 600));
    loader.Advance();

    loader.Cancel();

    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
}

TEST_F(PhotoLoaderTest, ADeadlineStartsAnewWithEachRequest)
{
    loader.Request(PhotoUrl);
    clock.Advance(9000);
    loader.Request(PhotoUrl);
    clock.Advance(9000);
    http.Answer(200);
    http.Receive(jpegfiles::Baseline(800, 600));
    http.End();

    loader.Advance();

    EXPECT_EQ(1u, display.shown.size());
}

TEST_F(PhotoLoaderTest, ANewRequestAbandonsThePreviousOne)
{
    loader.Request(PhotoUrl);

    loader.Request(PhotoUrl + "?2");

    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(2u, http.requests.size());
    EXPECT_EQ(PhotoUrl + "?2", http.requests[1].url);
}

TEST_F(PhotoLoaderTest, DoesNothingWhenThereIsNoRequest)
{
    loader.Advance();

    EXPECT_TRUE(http.requests.empty());
    EXPECT_TRUE(display.shown.empty());
}

// Revue du 2026-12-24 : une réponse coupée par la fermeture de la connexion n'est jamais montrée, même si ce qui est arrivé commence comme un JPEG lisible (CA-8).
TEST_F(PhotoLoaderTest, ShowsNothingForAResponseCutBeforeTheEndOfItsBody)
{
    loader.Request(PhotoUrl);
    http.Answer(200);
    http.Receive(jpegfiles::Baseline(4032, 3024, 5000));
    http.EndCut();

    loader.Advance();

    EXPECT_TRUE(display.shown.empty());
    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
}

TEST_F(PhotoLoaderTest, ClearsTheBufferForEachRequest)
{
    loader.Request(PhotoUrl);
    loader.Request(PhotoUrl);

    EXPECT_EQ(2, buffer.resets);
}

TEST_F(PhotoLoaderTest, ReadsNoMoreThanSixteenKilobytesPerTurn)
{
    loader.Request(PhotoUrl);
    Deliver(jpegfiles::Baseline(800, 600, 40000));

    loader.Advance();

    EXPECT_EQ(16u * 1024u, buffer.bytes.size());
    EXPECT_TRUE(display.shown.empty());
    for (int turn = 0; turn < 3; turn++)
        loader.Advance();
    EXPECT_EQ(1u, display.shown.size());
}

TEST_F(PhotoLoaderTest, CountsTheDeadlineFromTheRequestWhateverTheClockReads)
{
    clock.SetNow(500000);
    loader.Request(PhotoUrl);
    clock.Advance(TimeoutMilliseconds - 1);
    loader.Advance();
    EXPECT_EQ(0, http.closes);

    clock.Advance(1);
    loader.Advance();

    EXPECT_EQ(1, http.closes);
}

TEST_F(PhotoLoaderTest, GivesUpWhenTheHubNeverAnswers)
{
    loader.Request(PhotoUrl);
    clock.Advance(TimeoutMilliseconds);

    loader.Advance();

    EXPECT_EQ(1, http.closes);
    EXPECT_EQ(1, buffer.releases);
    EXPECT_TRUE(display.shown.empty());
}

TEST_F(PhotoLoaderTest, KeepsItsDeadlineAcrossTheWrapAroundOfTheClock)
{
    clock.SetNow(ULONG_MAX - 4000);
    loader.Request(PhotoUrl);
    clock.Advance(1000); // l'horloge n'a pas encore débordé, l'échéance l'aurait déjà fait
    loader.Advance();
    EXPECT_EQ(0, http.closes);
    clock.Advance(TimeoutMilliseconds - 1001); // la valeur de l'horloge est repartie de 0
    loader.Advance();
    EXPECT_EQ(0, http.closes);

    clock.Advance(1);
    loader.Advance();

    EXPECT_EQ(1, http.closes);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
