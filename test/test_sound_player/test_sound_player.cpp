#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/JingleDownloadFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/WavFiles.h"
#include "JingleDownloader.h"
#include "SoundQueue.h"
#include "StreamingSoundPlayer.h"

namespace
{
using namespace wavfiles;

// US-FW-021 CA-8 et CA-12 : le délai de 10 s, tel que la racine de composition le donnera.
constexpr unsigned long TimeoutMilliseconds = 10000;
const std::string JingleUrl = "http://192.168.1.183:3000/uploads/sounds/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f70.wav";

// Par défaut, le hub a déjà accepté un jeton : un jingle peut être demandé (US-FW-021 CA-12, constat 20).
class StreamingSoundPlayerTest : public ::testing::Test
{
protected:
    FakeHttpStream http;
    FakeClock clock;
    FakeCurrentTokenReader tokenReader;
    FakeSampleOutput output;
    JingleDownloader downloader{http, clock, tokenReader, output, TimeoutMilliseconds};
    StreamingSoundPlayer player{downloader};

    StreamingSoundPlayerTest()
    {
        tokenReader.token = "eyJ.accepted.token";
    }
};

// La vraie file sur le vrai lecteur, tels que `loop()` les fera tourner : un tour avance le son, puis la file.
class SoundQueueWithTheStreamingPlayerTest : public StreamingSoundPlayerTest
{
protected:
    const std::string nextUrl = "http://192.168.1.183:3000/uploads/questions/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f71-audio.wav";
    SoundQueue queue{player};

    void Turn()
    {
        player.Advance();
        queue.Advance();
    }
};
}

// US-FW-021 CA-1 et CA-12 : le son d'une `url` est demandé au hub, `url` telle que reçue.
TEST_F(StreamingSoundPlayerTest, PlayUrlRequestsTheSoundOfTheUrl)
{
    player.PlayUrl(JingleUrl);

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
}

// US-FW-021 CA-8 et CA-12, constat 20 : sans jeton accepté, le son d'une `url` ne démarre pas ; la file passe au suivant.
TEST_F(StreamingSoundPlayerTest, PlayUrlSaysTheSoundDidNotStartWithoutAnAcceptedToken)
{
    tokenReader.token = "";

    EXPECT_FALSE(player.PlayUrl(JingleUrl));
}

// US-FW-021 CA-1 et CA-12 : avec un jeton accepté, le son d'une `url` démarre, même avant la réponse du hub.
TEST_F(StreamingSoundPlayerTest, PlayUrlSaysTheSoundStartedWithAnAcceptedToken)
{
    EXPECT_TRUE(player.PlayUrl(JingleUrl));
}

// US-FW-021 CA-3 et CA-12 : le son d'une `url` demandé est en cours, la file attend sa fin.
TEST_F(StreamingSoundPlayerTest, IsPlayingWhileTheSoundOfTheUrlIsStreamed)
{
    player.PlayUrl(JingleUrl);

    EXPECT_TRUE(player.IsPlaying());
}

// Contrat du port `SoundPlayer` : rien n'est en cours tant qu'aucun son n'a été lancé.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingBeforeAnySound)
{
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-8, constat 20 : un son d'`url` qui n'a pas démarré faute de jeton accepté n'est pas en cours.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingASoundOfAnUrlThatDidNotStart)
{
    tokenReader.token = "";
    player.PlayUrl(JingleUrl);

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-1, CA-10 et CA-12 : chaque tour de `loop()` avance le son d'une `url` d'un pas, ses échantillons vont à la sortie.
TEST_F(StreamingSoundPlayerTest, EachTurnPlaysWhatArrivedOfTheSoundOfTheUrl)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));

    player.Advance();

    EXPECT_EQ(output.samples, (Samples{1, -2, 300}));
}

// US-FW-021 CA-3 et CA-12 : un son d'`url` lu jusqu'au bout n'est plus en cours, la file peut passer au suivant.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingOnceTheSoundOfTheUrlHasEnded)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));

    player.Advance();

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-8 : un son d'`url` qui échoue en route (ici un `404`) n'est plus en cours, la file passe au suivant sans relance.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingASoundOfAnUrlThatFailedOnTheWay)
{
    player.PlayUrl(JingleUrl);
    http.Answer(404);

    player.Advance();

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-10 : un tour ne lit qu'un morceau du son, jamais tout ce qui attend.
TEST_F(StreamingSoundPlayerTest, EachTurnReadsOnePieceOfTheSoundOnly)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf(Samples(2000, 7)));

    player.Advance();

    EXPECT_EQ(http.readCapacities.size(), 1u);
}

// US-FW-021 CA-6 : couper le son d'une `url` en cours ferme son flux aussitôt.
TEST_F(StreamingSoundPlayerTest, StopClosesTheStreamOfTheSoundOfTheUrl)
{
    player.PlayUrl(JingleUrl);

    player.Stop();

    EXPECT_EQ(http.closes, 1);
}

// Contrat du port `SoundPlayer` et US-FW-021 CA-6 : un son d'`url` coupé n'est plus en cours.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingASoundOfAnUrlThatWasStopped)
{
    player.PlayUrl(JingleUrl);

    player.Stop();

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-6 et contrat du port `SoundPlayer` : un nouveau son d'`url` remplace celui en cours, dont le flux est fermé
// d'abord ; le nouveau est demandé et en cours.
TEST_F(StreamingSoundPlayerTest, PlayUrlClosesTheStreamOfTheSoundInProgressAndPlaysTheNewOne)
{
    const std::string nextUrl = "http://192.168.1.183:3000/uploads/questions/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f71-audio.wav";
    player.PlayUrl(JingleUrl);

    player.PlayUrl(nextUrl);

    EXPECT_EQ(http.closes, 1);
    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].url, nextUrl);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-8 et CA-11 : aucun son système n'est encore lu (ni LittleFS ni I²S) : comme un fichier absent, il ne démarre
// pas, la file passe au suivant.
TEST_F(StreamingSoundPlayerTest, PlaySaysASystemSoundDidNotStart)
{
    EXPECT_FALSE(player.Play("BUZZ_PRESSED"));
}

// Contrat du port `SoundPlayer` (un son déjà en cours est remplacé) et US-FW-021 CA-6 : un son système demandé pendant le son
// d'une `url` le coupe et ferme son flux, même s'il ne démarre pas lui-même.
TEST_F(StreamingSoundPlayerTest, PlayCutsTheSoundOfTheUrlInProgress)
{
    player.PlayUrl(JingleUrl);

    player.Play("BUZZ_PRESSED");

    EXPECT_EQ(http.closes, 1);
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-1, CA-3 et CA-12, de bout en bout : un jingle lu jusqu'au bout laisse la file jouer le son suivant.
TEST_F(SoundQueueWithTheStreamingPlayerTest, TheNextSoundIsPlayedOnceAJingleHasEnded)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(nextUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));

    Turn();

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].url, nextUrl);
}

// US-FW-021 CA-3 et CA-10, de bout en bout : tant qu'un jingle se joue, le son suivant attend.
TEST_F(SoundQueueWithTheStreamingPlayerTest, TheNextSoundWaitsWhileAJingleIsPlaying)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(nextUrl);
    Bytes jingleWithoutItsLastSample = MonoFileOf({1, -2, 300});
    jingleWithoutItsLastSample.resize(jingleWithoutItsLastSample.size() - 2);
    http.Answer(200);
    http.Receive(jingleWithoutItsLastSample);

    Turn();

    EXPECT_EQ(http.requests.size(), 1u);
}

// US-FW-021 CA-8, de bout en bout : un jingle qui échoue en route (ici un `404`) n'est pas relancé, le son suivant est joué.
TEST_F(SoundQueueWithTheStreamingPlayerTest, AJingleThatFailsOnTheWayIsNotRetriedAndTheNextSoundIsPlayed)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(nextUrl);
    http.Answer(404);

    Turn();

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
    EXPECT_EQ(http.requests[1].url, nextUrl);
}

// US-FW-021 CA-8 et CA-12, constat 20, de bout en bout : un jingle reçu sans jeton accepté est abandonné sans relance ; une
// fois un jeton accepté, le jingle suivant est demandé.
TEST_F(SoundQueueWithTheStreamingPlayerTest, AJingleWithoutAnAcceptedTokenIsDroppedAndTheNextOneIsRequestedOnceATokenIsAccepted)
{
    tokenReader.token = "";
    queue.EnqueueUrl(JingleUrl);
    Turn();
    tokenReader.token = "eyJ.accepted.token";

    queue.EnqueueUrl(nextUrl);
    Turn();

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, nextUrl);
}

// US-FW-021 CA-8 et CA-11, de bout en bout : un son système, que le lecteur ne lit pas encore, est sauté pour le jingle derrière lui.
TEST_F(SoundQueueWithTheStreamingPlayerTest, ASystemSoundIsSkippedForTheJingleBehindIt)
{
    queue.Enqueue("BUZZ_PRESSED");
    queue.EnqueueUrl(JingleUrl);

    Turn();

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-6, de bout en bout : la perte de liaison ferme le flux du jingle en cours et vide la file.
TEST_F(SoundQueueWithTheStreamingPlayerTest, ALostLinkClosesTheStreamOfTheJingleInProgressAndPlaysNothingMore)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(nextUrl);

    queue.OnLinkLost();
    Turn();

    EXPECT_EQ(http.closes, 1);
    EXPECT_EQ(http.requests.size(), 1u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
