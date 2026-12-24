#include <gtest/gtest.h>
#include <climits>
#include "PhotoLoader.h"
#include "../mocks/JingleDownloadFakes.h"
#include "../mocks/JpegFiles.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/PhotoFakes.h"

namespace
{
constexpr unsigned long TimeoutMilliseconds = 10000;
constexpr size_t MaxBytes = 1024 * 1024;
const std::string PhotoUrl = "http://192.168.1.183:3000/uploads/questions/q3-image.jpg";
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
