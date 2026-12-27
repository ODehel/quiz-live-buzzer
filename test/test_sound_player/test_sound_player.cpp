#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/JingleDownloaderFixture.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/SoundFileFakes.h"
#include "../mocks/SpeakerFakes.h"
#include "../mocks/WavFiles.h"
#include "BufferedSampleOutput.h"
#include "SoundQueue.h"
#include "StreamingSoundPlayer.h"
#include "SystemSoundReader.h"

namespace
{
using namespace jingledownload;
using namespace wavfiles;

// Le son d'`url` qui suit le jingle, dans la file ou en remplacement.
const std::string NextUrl = "https://192.168.1.183:3000/uploads/questions/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f71-audio.wav";

class StreamingSoundPlayerTest : public JingleDownloaderFixture
{
protected:
    FakeSoundFiles files;
    SystemSoundReader systemSounds{files, output};
    StreamingSoundPlayer player{downloader, systemSounds, output};

    void ProvideSystemSound(const std::string &soundId, const Samples &samples)
    {
        files.Add(soundId + ".wav", MonoFileOf(samples));
    }
};

// La vraie file sur le vrai lecteur, tels que `loop()` les fera tourner : un tour avance le son, puis la file.
class SoundQueueWithTheStreamingPlayerTest : public StreamingSoundPlayerTest
{
protected:
    SoundQueue queue{player};

    void Turn()
    {
        player.Advance();
        queue.Advance();
    }
};

// La vraie file, le vrai lecteur, le vrai téléchargeur et la vraie sortie tamponnée, sur un haut-parleur factice, tels que
// `loop()` les fera tourner.
class SoundQueueOnTheSpeakerTest : public ::testing::Test
{
protected:
    FakeHttpStream http;
    FakeClock clock;
    FakeCurrentTokenReader tokenReader;
    FakeSpeaker speaker;
    BufferedSampleOutput output{speaker, clock, FullScaleVolumePercent};
    JingleDownloader downloader{http, clock, tokenReader, output, TimeoutMilliseconds};
    FakeSoundFiles files;
    SystemSoundReader systemSounds{files, output};
    StreamingSoundPlayer player{downloader, systemSounds, output};
    SoundQueue queue{player};

    SoundQueueOnTheSpeakerTest()
    {
        tokenReader.token = AcceptedToken;
    }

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

// US-FW-021 CA-3 et CA-12 : un son d'`url` lu jusqu'au bout et joué par le haut-parleur n'est plus en cours, la file peut passer
// au suivant.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingOnceTheSoundOfTheUrlHasEndedAndTheSpeakerHasPlayedIt)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();

    output.PlayEverything();

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-3 et CA-12 : le téléchargement fini, le son reste en cours tant que des échantillons attendent dans la sortie ;
// le son suivant attend que le haut-parleur ait fini.
TEST_F(StreamingSoundPlayerTest, IsPlayingWhileSamplesWaitInTheOutputOnceTheDownloadHasEnded)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));

    player.Advance();

    ASSERT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-3 et CA-12, borne : un seul échantillon en attente suffit, le son est encore en cours.
TEST_F(StreamingSoundPlayerTest, IsPlayingWhileTheLastSampleWaitsInTheOutput)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1}));

    player.Advance();

    ASSERT_EQ(output.pending, 1u);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-8 : un son d'`url` qui échoue en route (ici un `404`) n'est plus en cours, la file passe au suivant sans relance.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingASoundOfAnUrlThatFailedOnTheWay)
{
    player.PlayUrl(JingleUrl);
    http.Answer(404);

    player.Advance();

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-10 et CA-12 : chaque tour de `loop()` pousse la sortie vers le haut-parleur, y compris une fois le téléchargement
// fini : ce qui attend encore se joue.
TEST_F(StreamingSoundPlayerTest, EachTurnFeedsTheSpeakerEvenOnceTheDownloadHasEnded)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();

    player.Advance();

    ASSERT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_EQ(output.turns, 2);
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

// US-FW-021 CA-5 et CA-6, contrat du port `SoundPlayer` : couper un son téléchargé en entier jette ce qui attend encore dans la
// sortie (rien ne s'en joue plus) ; le son n'est plus en cours.
TEST_F(StreamingSoundPlayerTest, StopDropsTheSamplesWaitingInTheOutput)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();

    player.Stop();

    EXPECT_EQ(output.pending, 0u);
    EXPECT_FALSE(player.IsPlaying());
}

// Contrat du port `SoundPlayer` et US-FW-021 CA-6 : un son d'`url` coupé n'est plus en cours.
TEST_F(StreamingSoundPlayerTest, IsNotPlayingASoundOfAnUrlThatWasStopped)
{
    player.PlayUrl(JingleUrl);

    player.Stop();

    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-6 et contrat du port `SoundPlayer` : un nouveau son d'`url` remplace celui en cours, dont le flux est fermé.
TEST_F(StreamingSoundPlayerTest, PlayUrlClosesTheStreamOfTheSoundInProgress)
{
    player.PlayUrl(JingleUrl);

    player.PlayUrl(NextUrl);

    EXPECT_EQ(http.closes, 1);
}

// Contrat du port `SoundPlayer` : le nouveau son d'`url` qui remplace celui en cours est demandé au hub.
TEST_F(StreamingSoundPlayerTest, PlayUrlRequestsTheNewSoundInPlaceOfTheOneInProgress)
{
    player.PlayUrl(JingleUrl);

    player.PlayUrl(NextUrl);

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].url, NextUrl);
}

// Contrat du port `SoundPlayer` : le nouveau son d'`url` qui remplace celui en cours est en cours, le flux fermé étant l'ancien.
TEST_F(StreamingSoundPlayerTest, IsPlayingTheNewSoundOfAnUrlThatReplacedTheOneInProgress)
{
    player.PlayUrl(JingleUrl);

    player.PlayUrl(NextUrl);

    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-3 : le son suivant d'une `url`, demandé une fois le précédent fini et joué, ne jette rien de la sortie : ce que
// le haut-parleur garde encore du précédent se joue jusqu'au bout.
TEST_F(StreamingSoundPlayerTest, PlayUrlAfterTheEndOfASoundDiscardsNothing)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();
    output.PlayEverything();

    player.PlayUrl(NextUrl);

    EXPECT_EQ(output.discards, 0);
}

// US-FW-021 CA-3 : un son système demandé une fois le son d'une `url` fini et joué ne jette rien de la sortie.
TEST_F(StreamingSoundPlayerTest, PlayAfterTheEndOfASoundDiscardsNothing)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();
    output.PlayEverything();

    player.Play("BUZZ_PRESSED");

    EXPECT_EQ(output.discards, 0);
}

// US-FW-021 CA-6, l'autre côté de la borne : un son d'`url` demandé pendant un son téléchargé en entier dont des échantillons
// attendent encore dans la sortie le remplace : la sortie est vidée, le haut-parleur fait taire.
TEST_F(StreamingSoundPlayerTest, PlayUrlDuringASoundDiscardsWhatWaitsInTheOutput)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();
    ASSERT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);

    player.PlayUrl(NextUrl);

    EXPECT_EQ(output.discards, 1);
}

// US-FW-021 CA-6, l'autre côté de la borne : un son système demandé pendant un son dont des échantillons attendent encore dans
// la sortie le coupe : la sortie est vidée, le haut-parleur fait taire.
TEST_F(StreamingSoundPlayerTest, PlayDuringASoundDiscardsWhatWaitsInTheOutput)
{
    player.PlayUrl(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    player.Advance();
    ASSERT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);

    player.Play("BUZZ_PRESSED");

    EXPECT_EQ(output.discards, 1);
}

// US-FW-021 CA-8 et CA-11 : un son système dont le fichier est absent ne démarre pas, comme un fichier illisible ; la file passe au suivant.
TEST_F(StreamingSoundPlayerTest, PlaySaysASystemSoundWithoutAFileDidNotStart)
{
    EXPECT_FALSE(player.Play("BUZZ_PRESSED"));
}

// US-FW-021 CA-11 : un son système dont le fichier existe démarre ; il est en cours.
TEST_F(StreamingSoundPlayerTest, PlaySaysASystemSoundWithAFileStarted)
{
    ProvideSystemSound("BUZZ_PRESSED", {1, -2, 300});

    EXPECT_TRUE(player.Play("BUZZ_PRESSED"));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-11 : un son système ne se demande pas au hub.
TEST_F(StreamingSoundPlayerTest, PlayAsksTheHubForNothing)
{
    ProvideSystemSound("BUZZ_PRESSED", {1});

    player.Play("BUZZ_PRESSED");
    player.Advance();

    EXPECT_TRUE(http.requests.empty());
}

// US-FW-021 CA-11 et CA-12 : un tour rend à la sortie ce que le fichier du son système donne.
TEST_F(StreamingSoundPlayerTest, EachTurnPlaysWhatTheFileOfTheSystemSoundGives)
{
    ProvideSystemSound("BUZZ_PRESSED", {1, -2, 300});
    player.Play("BUZZ_PRESSED");

    player.Advance();

    EXPECT_EQ(output.samples, (Samples{1, -2, 300}));
    EXPECT_EQ(output.turns, 1);
}

// US-FW-021 CA-3 : le son système lu en entier reste en cours tant que le haut-parleur n'a pas joué ce qui attend, puis il est fini.
TEST_F(StreamingSoundPlayerTest, ASystemSoundReadInFullIsPlayingUntilTheSpeakerHasPlayedIt)
{
    ProvideSystemSound("BUZZ_PRESSED", {1, -2, 300});
    player.Play("BUZZ_PRESSED");
    player.Advance();
    ASSERT_EQ(systemSounds.GetStatus(), SystemSoundReader::Status::Ended);

    EXPECT_TRUE(player.IsPlaying());
    output.PlayEverything();
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-3 : un son système lu en entier dit à la sortie que rien d'autre ne viendra (la réserve se joue).
TEST_F(StreamingSoundPlayerTest, TheEndOfASystemSoundFinishesTheOutput)
{
    ProvideSystemSound("BUZZ_PRESSED", {1, -2, 300});
    player.Play("BUZZ_PRESSED");
    player.Advance();

    EXPECT_EQ(output.finishes, 1);
}

// US-FW-021 CA-5 et CA-6 : arrêter ferme le fichier du son système et vide la sortie.
TEST_F(StreamingSoundPlayerTest, StopClosesTheFileOfTheSystemSoundAndDiscardsTheOutput)
{
    ProvideSystemSound("BUZZ_PRESSED", Samples(1000, 7));
    player.Play("BUZZ_PRESSED");
    player.Advance();

    player.Stop();

    EXPECT_EQ(files.closes, 1);
    EXPECT_EQ(output.discards, 1);
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-6 : le son d'une `url` demandé pendant un son système le coupe et ferme son fichier.
TEST_F(StreamingSoundPlayerTest, PlayUrlCutsTheSystemSoundInProgress)
{
    ProvideSystemSound("BUZZ_PRESSED", Samples(1000, 7));
    player.Play("BUZZ_PRESSED");
    player.Advance();

    player.PlayUrl(JingleUrl);

    EXPECT_EQ(files.closes, 1);
    EXPECT_EQ(output.discards, 1);
}

// US-FW-021 CA-6 : un son système demandé pendant un autre le remplace, le fichier du premier est fermé.
TEST_F(StreamingSoundPlayerTest, PlayReplacesTheSystemSoundInProgress)
{
    ProvideSystemSound("BUZZ_PRESSED", Samples(1000, 7));
    ProvideSystemSound("WRONG_ANSWER", {5});
    player.Play("BUZZ_PRESSED");
    player.Advance();

    player.Play("WRONG_ANSWER");

    EXPECT_EQ(files.closes, 1);
    EXPECT_EQ(output.discards, 1);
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

// US-FW-021 CA-1, CA-3 et CA-12, de bout en bout : un jingle lu jusqu'au bout et joué par le haut-parleur laisse la file jouer
// le son suivant.
TEST_F(SoundQueueWithTheStreamingPlayerTest, TheNextSoundIsPlayedOnceAJingleHasEndedAndTheSpeakerHasPlayedIt)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(NextUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));
    Turn();
    output.PlayEverything();

    Turn();

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].url, NextUrl);
}

// US-FW-021 CA-3 et CA-10, de bout en bout : tant qu'un jingle se joue, le son suivant attend.
TEST_F(SoundQueueWithTheStreamingPlayerTest, TheNextSoundWaitsWhileAJingleIsPlaying)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(NextUrl);
    Bytes jingleWithoutItsLastSample = MonoFileOf({1, -2, 300});
    jingleWithoutItsLastSample.resize(jingleWithoutItsLastSample.size() - 2);
    http.Answer(200);
    http.Receive(jingleWithoutItsLastSample);

    Turn();

    EXPECT_EQ(http.requests.size(), 1u);
}

// US-FW-021 CA-3 et CA-12, de bout en bout : un jingle téléchargé en entier dont le haut-parleur n'a pas fini la lecture
// fait encore attendre le son suivant.
TEST_F(SoundQueueWithTheStreamingPlayerTest, TheNextSoundWaitsWhileTheSpeakerPlaysTheEndOfAJingle)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(NextUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));

    Turn();
    Turn();

    EXPECT_EQ(http.requests.size(), 1u);
}

// US-FW-021 CA-8, de bout en bout : un jingle qui échoue en route (ici un `404`) n'est pas relancé, le son suivant est joué.
TEST_F(SoundQueueWithTheStreamingPlayerTest, AJingleThatFailsOnTheWayIsNotRetriedAndTheNextSoundIsPlayed)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(NextUrl);
    http.Answer(404);

    Turn();

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
    EXPECT_EQ(http.requests[1].url, NextUrl);
}

// US-FW-021 CA-8 et CA-12, constat 20, de bout en bout : un jingle reçu sans jeton accepté est abandonné sans relance ; une
// fois un jeton accepté, le jingle suivant est demandé.
TEST_F(SoundQueueWithTheStreamingPlayerTest, AJingleWithoutAnAcceptedTokenIsDroppedAndTheNextOneIsRequestedOnceATokenIsAccepted)
{
    tokenReader.token = "";
    queue.EnqueueUrl(JingleUrl);
    Turn();
    tokenReader.token = AcceptedToken;

    queue.EnqueueUrl(NextUrl);
    Turn();

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, NextUrl);
}

// US-FW-021 CA-8 et CA-11, de bout en bout : un son système sans fichier est sauté pour le jingle derrière lui.
TEST_F(SoundQueueWithTheStreamingPlayerTest, ASystemSoundWithoutAFileIsSkippedForTheJingleBehindIt)
{
    queue.Enqueue("BUZZ_PRESSED");
    queue.EnqueueUrl(JingleUrl);

    Turn();

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-3 et CA-11, de bout en bout : un son système joué jusqu'au bout laisse la file jouer le jingle derrière lui.
TEST_F(SoundQueueWithTheStreamingPlayerTest, TheJingleBehindASystemSoundIsPlayedOnceTheSystemSoundHasEnded)
{
    files.Add("BUZZ_PRESSED.wav", MonoFileOf({1, -2, 300}));
    queue.Enqueue("BUZZ_PRESSED");
    queue.EnqueueUrl(JingleUrl);
    Turn();
    ASSERT_TRUE(http.requests.empty());

    output.PlayEverything();
    Turn();

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(output.samples, (Samples{1, -2, 300}));
}

// US-FW-021 CA-6, de bout en bout : la perte de liaison ferme le flux du jingle en cours et vide la file.
TEST_F(SoundQueueWithTheStreamingPlayerTest, ALostLinkClosesTheStreamOfTheJingleInProgressAndPlaysNothingMore)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(NextUrl);

    queue.OnLinkLost();
    Turn();

    EXPECT_EQ(http.closes, 1);
    EXPECT_EQ(http.requests.size(), 1u);
}

// US-FW-021 CA-3, CA-10 et CA-12, de bout en bout jusqu'au haut-parleur : un jingle est joué en entier à la fréquence de son
// en-tête ; le son suivant n'est demandé qu'une fois le jingle joué, pas seulement pris par le haut-parleur, sans faire taire la fin du jingle.
TEST_F(SoundQueueOnTheSpeakerTest, AJingleIsPlayedToItsEndAtItsRateBeforeTheNextSoundIsRequested)
{
    queue.EnqueueUrl(JingleUrl);
    queue.EnqueueUrl(NextUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 1, 22050, 16)), Chunk("data", LittleEndianSamples({1, -2, 300}))}));
    speaker.room = 2;
    Turn();
    ASSERT_EQ(http.requests.size(), 1u);
    speaker.room = SIZE_MAX;
    Turn();
    ASSERT_EQ(http.requests.size(), 1u);
    clock.Advance(1);

    Turn();

    EXPECT_EQ(speaker.played, (Samples{1, -2, 300}));
    EXPECT_EQ(speaker.sampleRates, (std::vector<uint32_t>{22050}));
    EXPECT_EQ(speaker.silences, 0);
    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].url, NextUrl);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
