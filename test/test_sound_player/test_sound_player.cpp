#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/JingleDownloadFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/WavFiles.h"
#include "JingleDownloader.h"
#include "StreamingSoundPlayer.h"

namespace
{
using namespace wavfiles;
using Samples = std::vector<int16_t>;

// US-FW-021 CA-8 et CA-12 : le délai de 10 s, tel que la racine de composition le donnera.
constexpr unsigned long TimeoutMilliseconds = 10000;
const std::string JingleUrl = "http://192.168.1.183:3000/uploads/sounds/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f70.wav";

// Un WAV PCM 16 bits mono à 16 kHz dont l'audio est la suite d'échantillons donnée.
Bytes MonoFileOf(const Samples &samples)
{
    Bytes audio;
    for (int16_t sample : samples)
        AppendLittleEndian(audio, static_cast<uint16_t>(sample), 2);
    return Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", audio)});
}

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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
