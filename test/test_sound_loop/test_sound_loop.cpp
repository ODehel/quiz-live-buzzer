#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <functional>
#include <future>
#include <string>
#include <vector>
#include "../mocks/BoardControllerFakes.h"
#include "../mocks/JingleDownloaderFixture.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/SoundFileFakes.h"
#include "../mocks/SpeakerFakes.h"
#include "../mocks/WavFiles.h"
#include "AmplifiedSoundPlayer.h"
#include "BufferedSampleOutput.h"
#include "SoundLoop.h"
#include "SoundQueue.h"
#include "SpeakerAmplifier.h"
#include "StreamingSoundPlayer.h"
#include "SystemSoundReader.h"

namespace
{
using namespace jingledownload;
using namespace wavfiles;
using Commands = std::vector<uint8_t>;

constexpr uint8_t switchOn = 248;
constexpr uint8_t switchOff = 249;
constexpr uint32_t sampleRate = 8000;
// Le délai de grâce de l'ampli (US-FW-021 CA-13).
constexpr unsigned long graceMilliseconds = 150;

const std::string NextUrl = "https://192.168.1.183:3000/uploads/questions/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f71-audio.wav";

Bytes JingleOf(const Samples &samples)
{
    return Wav({Chunk("fmt ", FormatBody(1, 1, sampleRate, 16)), Chunk("data", LittleEndianSamples(samples))});
}

// Toute la chaîne du son telle que `main.cpp` la câble ; seuls le réseau, l'horloge, le contrôleur de la carte et le haut-parleur
// sont factices.
class SoundLoopTest : public ::testing::Test
{
protected:
    FakeHttpStream http;
    FakeClock clock;
    FakeCurrentTokenReader tokenReader;
    FakeSpeaker speaker;
    FakeBoardController controller;
    BufferedSampleOutput output{speaker, clock, FullScaleVolumePercent};
    JingleDownloader downloader{http, clock, tokenReader, output, TimeoutMilliseconds};
    FakeSoundFiles files;
    SystemSoundReader systemSounds{files, output};
    StreamingSoundPlayer player{downloader, systemSounds, output};
    SpeakerAmplifier amplifier{controller};
    AmplifiedSoundPlayer amplifiedPlayer{player, amplifier, clock};
    SoundQueue queue{amplifiedPlayer};
    SoundLoop loop{player, queue, amplifiedPlayer};

    SoundLoopTest()
    {
        tokenReader.token = AcceptedToken;
    }

    // Un jingle de 8 échantillons à 8 kHz : 1 ms de son, prise par le haut-parleur au premier tour.
    void PlayAShortJingle()
    {
        queue.EnqueueUrl(JingleUrl);
        http.Answer(200);
        http.Receive(JingleOf(Samples(8, 7)));
        loop.Tick();
    }
};
}

// US-FW-021 CA-1, CA-10, CA-12 et CA-13 : un tour mène ce qui est arrivé du jingle jusqu'au haut-parleur, ampli allumé.
TEST_F(SoundLoopTest, ATurnPlaysWhatArrivedOfTheJingleOnTheSpeakerWithTheAmplifierOn)
{
    PlayAShortJingle();

    EXPECT_EQ(speaker.played, Samples(8, 7));
    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-3 : le jingle entendu, le tour demande le son suivant ; l'ampli reste allumé entre les deux.
TEST_F(SoundLoopTest, TheNextSoundIsRequestedOnceTheJingleHasBeenHeard)
{
    PlayAShortJingle();
    queue.EnqueueUrl(NextUrl);
    ASSERT_EQ(http.requests.size(), 1u);
    clock.Advance(1);

    loop.Tick();

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].url, NextUrl);
    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-13 : l'ampli est coupé une fois le délai de grâce passé depuis la fin entendue du son, pas avant.
TEST_F(SoundLoopTest, TheAmplifierIsSwitchedOffAfterTheGraceDelayFromTheEndOfTheSound)
{
    PlayAShortJingle();
    clock.Advance(1);
    loop.Tick();
    clock.Advance(graceMilliseconds - 1);
    loop.Tick();
    ASSERT_EQ(controller.commands, (Commands{switchOn}));
    clock.Advance(1);

    loop.Tick();

    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff}));
}

// US-FW-021 CA-13 : tant que le haut-parleur joue ce qu'il a pris d'avance, l'ampli reste allumé, le téléchargement fini depuis
// longtemps : la fin d'un son n'est pas coupée. 4 000 échantillons à 8 kHz durent 500 ms.
TEST_F(SoundLoopTest, TheAmplifierStaysOnWhileTheSpeakerPlaysWhatItTookInAdvance)
{
    queue.EnqueueUrl(JingleUrl);
    http.Answer(200);
    http.Receive(JingleOf(Samples(4000, 7)));
    for (int turn = 0; turn < 100; ++turn)
        loop.Tick();
    ASSERT_EQ(speaker.played.size(), 4000u);

    clock.Advance(499);
    loop.Tick();
    clock.Advance(graceMilliseconds);
    loop.Tick();

    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-5 et CA-13 : un buzzer éliminé pendant un jingle se tait aussitôt, et les tours qui suivent coupent son ampli.
TEST_F(SoundLoopTest, AfterTheEliminationTheTurnsSwitchTheAmplifierOff)
{
    PlayAShortJingle();

    queue.OnEliminated();
    loop.Tick();
    clock.Advance(graceMilliseconds);
    loop.Tick();

    EXPECT_EQ(speaker.silences, 1);
    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff}));
}

// US-FW-021 CA-10 et CA-13 : un jingle dont la suite n'est pas encore arrivée fait son avance sans partir ; arrivé en entier, il part.
TEST_F(SoundLoopTest, AJingleStartsOnceItHasArrivedWhenItIsShorterThanTheAdvance)
{
    const Bytes jingle = JingleOf(Samples(8, 7));
    const auto middle = jingle.end() - 8;
    queue.EnqueueUrl(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(jingle.begin(), middle));
    loop.Tick();
    ASSERT_EQ(speaker.played.size(), 4u);
    ASSERT_EQ(speaker.starts, 0);

    http.Receive(Bytes(middle, jingle.end()));
    loop.Tick();

    EXPECT_EQ(speaker.starts, 1);
}

// US-FW-021 CA-1 et CA-3 : une demande passe par le tour du son ; un son système (muet, F3) laisse la place au jingle derrière lui.
TEST_F(SoundLoopTest, ARequestGoesToTheQueue)
{
    loop.Enqueue("buzz");
    loop.EnqueueUrl(JingleUrl);

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
}

// US-FW-021 CA-5 et CA-6 : l'élimination et la perte de liaison passent par le tour du son ; les deux coupent le jingle en cours.
TEST_F(SoundLoopTest, TheEliminationAndALostLinkCutTheJingleInProgress)
{
    loop.EnqueueUrl(JingleUrl);
    loop.OnLinkLost();
    ASSERT_EQ(http.closes, 1);

    loop.EnqueueUrl(NextUrl);
    loop.OnEliminated();
    EXPECT_EQ(http.closes, 2);

    loop.EnqueueUrl(JingleUrl);
    EXPECT_EQ(http.requests.size(), 2u);
}

// US-FW-021 CA-10 : le son tourne dans sa propre tâche, les demandes viennent de `loop()`. Pendant qu'un tour travaille (ici, il
// lance le son suivant), chaque appel venu d'ailleurs attend qu'il ait fini.
class SoundLoopFromAnotherTaskTest : public SoundLoopTest, public ::testing::WithParamInterface<std::function<void(SoundLoop &)>>
{
};

TEST_P(SoundLoopFromAnotherTaskTest, WaitsForTheTurnInProgress)
{
    PlayAShortJingle();
    loop.EnqueueUrl(NextUrl);
    clock.Advance(1);
    std::future<void> call;
    std::future_status duringTheTurn = std::future_status::ready;
    http.whileSending = [&]
    {
        if (call.valid())
            return;
        call = std::async(std::launch::async, [this] { GetParam()(loop); });
        duringTheTurn = call.wait_for(std::chrono::milliseconds(50));
    };

    loop.Tick();
    call.get();

    EXPECT_EQ(duringTheTurn, std::future_status::timeout);
}

INSTANTIATE_TEST_SUITE_P(EveryCall, SoundLoopFromAnotherTaskTest,
                         ::testing::Values([](SoundLoop &loop) { loop.Tick(); },
                                           [](SoundLoop &loop) { loop.Enqueue("buzz"); },
                                           [](SoundLoop &loop) { loop.EnqueueUrl(JingleUrl); },
                                           [](SoundLoop &loop) { loop.OnEliminated(); },
                                           [](SoundLoop &loop) { loop.OnLinkLost(); }));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
