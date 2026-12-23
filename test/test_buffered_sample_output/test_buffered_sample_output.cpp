#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>
#include "../mocks/LoginFakes.h"
#include "../mocks/SpeakerFakes.h"
#include "BufferedSampleOutput.h"

namespace
{
using Samples = std::vector<int16_t>;

class BufferedSampleOutputTest : public ::testing::Test
{
protected:
    FakeSpeaker speaker;
    FakeClock clock;
    BufferedSampleOutput output{speaker, clock, FullScaleVolumePercent};

    void WriteSamples(size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            output.Write(1);
    }

    // Le son est arrivé en entier : le haut-parleur le prend et le joue.
    void PlayWhatIsWritten()
    {
        output.Advance();
        output.Finish();
    }
};
}

// US-FW-021 CA-10 : une sortie neuve prend sans bloquer tout son tampon.
TEST_F(BufferedSampleOutputTest, ANewOutputTakesItsWholeBufferWithoutBlocking)
{
    EXPECT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity);
}

// US-FW-021 CA-10 et CA-12 : chaque échantillon écrit prend une place et attend le haut-parleur.
TEST_F(BufferedSampleOutputTest, EachWrittenSampleTakesARoomAndWaitsForTheSpeaker)
{
    output.Write(1);
    output.Write(2);
    output.Write(3);

    EXPECT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity - 3);
    EXPECT_EQ(output.PendingSamples(), 3u);
}

// US-FW-021 CA-10 et CA-12 : un tour donne au haut-parleur les échantillons écrits, dans l'ordre ; leur place est rendue.
TEST_F(BufferedSampleOutputTest, ATurnGivesTheSpeakerTheWrittenSamplesInOrder)
{
    output.Write(1);
    output.Write(-2);
    output.Write(300);

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{1, -2, 300}));
    EXPECT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity);
}

// US-FW-021 CA-10 : le haut-parleur ne prend que ce qu'il peut sans bloquer ; le reste attend le tour suivant, dans l'ordre,
// rien n'est perdu.
TEST_F(BufferedSampleOutputTest, WhatTheSpeakerCannotTakeWaitsForTheNextTurn)
{
    for (int16_t sample = 1; sample <= 5; ++sample)
        output.Write(sample);
    speaker.room = 2;
    output.Advance();
    ASSERT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity - 3);
    speaker.room = SIZE_MAX;

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{1, 2, 3, 4, 5}));
    EXPECT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity);
}

// US-FW-021 CA-10 et CA-12 : le tampon est réutilisé en boucle ; des échantillons écrits par-delà sa fin, une fois le début
// joué, sont donnés au haut-parleur dans l'ordre d'écriture, en un tour.
TEST_F(BufferedSampleOutputTest, GivesTheSamplesInOrderAcrossTheEndOfTheBuffer)
{
    Samples written;
    for (size_t i = 0; i < BufferedSampleOutput::capacity; ++i)
        written.push_back(static_cast<int16_t>(i));
    for (int16_t sample : written)
        output.Write(sample);
    speaker.room = 10;
    output.Advance();
    speaker.room = SIZE_MAX;

    for (int16_t sample = -1; sample >= -10; --sample)
    {
        output.Write(sample);
        written.push_back(sample);
    }
    output.Advance();

    EXPECT_EQ(speaker.played, written);
    EXPECT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity);
}

// US-FW-021 CA-5 et CA-6 : jeter ce qui attend vide le tampon, rien n'en est plus donné au haut-parleur, et fait taire ce que le
// haut-parleur garde encore.
TEST_F(BufferedSampleOutputTest, DiscardDropsWhatWaitsAndSilencesTheSpeaker)
{
    output.Write(1);
    output.Write(2);

    output.Discard();
    output.Advance();

    EXPECT_TRUE(speaker.played.empty());
    EXPECT_EQ(output.PendingSamples(), 0u);
    EXPECT_EQ(output.FreeSamples(), BufferedSampleOutput::capacity);
    EXPECT_EQ(speaker.silences, 1);
}

// US-FW-021 CA-12 : la fréquence lue dans l'en-tête du WAV est donnée au haut-parleur.
TEST_F(BufferedSampleOutputTest, GivesTheSpeakerTheSampleRate)
{
    output.SetSampleRate(22050);

    EXPECT_EQ(speaker.sampleRates, (std::vector<uint32_t>{22050}));
}

// US-FW-021 CA-10 : contrat de `SampleOutput`, une écriture sans place est hors contrat ; elle est perdue, sans écraser ce qui
// attend ni promettre de place. Plein à ras bord, le tampon garde tout (`GivesTheSamplesInOrderAcrossTheEndOfTheBuffer`).
TEST_F(BufferedSampleOutputTest, AWriteWithoutRoomIsDroppedWithoutTouchingWhatWaits)
{
    Samples held;
    for (size_t i = 0; i < BufferedSampleOutput::capacity; ++i)
        held.push_back(static_cast<int16_t>(i));
    for (int16_t sample : held)
        output.Write(sample);

    output.Write(-1);

    EXPECT_EQ(output.FreeSamples(), 0u);
    EXPECT_EQ(output.PendingSamples(), BufferedSampleOutput::capacity);
    output.Advance();
    EXPECT_EQ(speaker.played, held);
}

// US-FW-021 CA-13, D5 du jalon : le volume, en pourcentage de la pleine échelle, s'applique à chaque échantillon, des deux
// signes, avant le haut-parleur.
TEST(BufferedSampleOutputVolumeTest, GivesTheSpeakerTheSamplesAtTheVolume)
{
    FakeSpeaker speaker;
    FakeClock clock;
    BufferedSampleOutput output{speaker, clock, 50};
    output.Write(1000);
    output.Write(-1000);

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{500, -500}));
}

// US-FW-021 CA-13, constat 5 : sans volume donné, la sortie applique la constante de configuration `SpeakerVolumePercent`.
TEST(BufferedSampleOutputVolumeTest, GivesTheSpeakerTheSamplesAtTheConfiguredVolumeByDefault)
{
    FakeSpeaker speaker;
    FakeClock clock;
    BufferedSampleOutput output{speaker, clock};
    output.Write(1000);

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{static_cast<int16_t>(1000 * SpeakerVolumePercent / 100)}));
}

// US-FW-021 CA-3 et CA-13 : le haut-parleur prend les échantillons bien avant de les jouer ; ce qu'il a pris attend encore tant
// que sa durée, à la fréquence du son, n'est pas écoulée. Des deux côtés de la borne : 100 échantillons à 1 kHz durent 100 ms.
TEST_F(BufferedSampleOutputTest, WhatTheSpeakerTookIsPendingUntilItsDurationHasElapsed)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    PlayWhatIsWritten();

    EXPECT_EQ(output.PendingSamples(), 100u);
    clock.Advance(99);
    EXPECT_EQ(output.PendingSamples(), 1u);
    clock.Advance(1);
    EXPECT_EQ(output.PendingSamples(), 0u);
    clock.Advance(1);
    EXPECT_EQ(output.PendingSamples(), 0u);
}

// US-FW-021 CA-3 : ce que le haut-parleur a pris et ce qui attend dans le tampon s'additionnent.
TEST_F(BufferedSampleOutputTest, WhatTheSpeakerTookAddsUpWithWhatWaitsInTheBuffer)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    speaker.room = 60;
    output.Advance();

    clock.Advance(50);

    EXPECT_EQ(output.PendingSamples(), 50u);
}

// US-FW-021 CA-3 : des échantillons pris pendant que les précédents se jouent se jouent à leur suite.
TEST_F(BufferedSampleOutputTest, SamplesTakenDuringTheSoundArePlayedAfterTheOnesBefore)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    PlayWhatIsWritten();
    clock.Advance(40);
    WriteSamples(100);
    PlayWhatIsWritten();

    clock.Advance(100);

    EXPECT_EQ(output.PendingSamples(), 60u);
}

// US-FW-021 CA-3 : après un silence, la durée court depuis la nouvelle prise, pas depuis la première.
TEST_F(BufferedSampleOutputTest, SamplesTakenAfterASilenceArePendingForTheirOwnDuration)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    PlayWhatIsWritten();
    clock.Advance(5000);
    WriteSamples(100);
    PlayWhatIsWritten();

    clock.Advance(30);

    EXPECT_EQ(output.PendingSamples(), 70u);
}

// US-FW-021 CA-5 et CA-6 : jeter ce qui attend fait aussi oublier ce que le haut-parleur avait pris : il se tait aussitôt.
TEST_F(BufferedSampleOutputTest, DiscardForgetsWhatTheSpeakerTook)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    PlayWhatIsWritten();

    output.Discard();

    EXPECT_EQ(output.PendingSamples(), 0u);
}

// US-FW-021 CA-11 : sans fréquence donnée, celle des sons système, 16 kHz.
TEST_F(BufferedSampleOutputTest, WithoutASampleRateTheDurationIsCountedAtTheRateOfTheSystemSounds)
{
    WriteSamples(160);
    PlayWhatIsWritten();

    clock.Advance(5);

    EXPECT_EQ(output.PendingSamples(), 80u);
}

// US-FW-021 CA-3 et CA-13 : le son précédent entendu, un son de fréquence plus basse n'attend que sa propre durée ; celui d'avant,
// recompté à cette fréquence, ne redevient pas en cours.
TEST_F(BufferedSampleOutputTest, ASoundAtALowerRateIsNotLengthenedByTheOneBefore)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    PlayWhatIsWritten();
    clock.Advance(150);
    ASSERT_EQ(output.PendingSamples(), 0u);

    output.SetSampleRate(500);
    WriteSamples(100);
    PlayWhatIsWritten();

    EXPECT_EQ(output.PendingSamples(), 100u);
}

// US-FW-021 CA-13 : un son de plus de 89 s à 48 kHz garde un compte juste (échantillons par milliseconde au-delà de 32 bits).
TEST_F(BufferedSampleOutputTest, ASoundOfNinetySecondsIsStillCountedRight)
{
    constexpr uint32_t rate = 48000;
    output.SetSampleRate(rate);
    for (int second = 0; second < 90; ++second)
    {
        for (uint32_t written = 0; written < rate; written += 1000)
        {
            WriteSamples(1000);
            output.Advance();
        }
    }
    output.Finish();

    clock.Advance(89900);

    EXPECT_EQ(output.PendingSamples(), rate / 10);
}

// US-FW-021 CA-10 et CA-13 : un son ne part qu'avec toute l'avance que le haut-parleur peut garder ; un écran dessiné juste après
// le début ne le hache pas. Il part une fois, quand le haut-parleur ne prend plus rien.
TEST_F(BufferedSampleOutputTest, ASoundStartsOnceTheSpeakerIsFull)
{
    output.SetSampleRate(1000);
    speaker.room = 150;
    WriteSamples(100);
    output.Advance();
    ASSERT_EQ(speaker.starts, 0);

    WriteSamples(100);
    output.Advance();
    output.Advance();

    EXPECT_EQ(speaker.starts, 1);
}

// US-FW-021 CA-3 : rien ne s'écoule d'un son gardé ; sa durée court depuis le départ, pas depuis la prise.
TEST_F(BufferedSampleOutputTest, TheDurationOfASoundRunsFromItsStart)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    output.Advance();
    clock.Advance(5000);
    ASSERT_EQ(output.PendingSamples(), 100u);

    output.Finish();
    clock.Advance(40);

    EXPECT_EQ(output.PendingSamples(), 60u);
}

// US-FW-021 CA-13 : un son plus court que l'avance part dès qu'il est arrivé en entier, une seule fois.
TEST_F(BufferedSampleOutputTest, AFinishedSoundStartsWithoutFillingTheSpeaker)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    output.Advance();

    output.Finish();
    output.Finish();

    EXPECT_EQ(speaker.starts, 1);
}

// US-FW-021 CA-8 : un son fini sans aucun échantillon ne fait rien partir.
TEST_F(BufferedSampleOutputTest, FinishingWithoutASampleStartsNothing)
{
    output.Finish();

    EXPECT_EQ(speaker.starts, 0);
}

// US-FW-021 CA-3 et CA-13 : le son suivant refait son avance avant de partir, à la même fréquence aussi.
TEST_F(BufferedSampleOutputTest, TheNextSoundIsHeldAgainUntilItsOwnStart)
{
    output.SetSampleRate(1000);
    WriteSamples(100);
    PlayWhatIsWritten();
    clock.Advance(100);

    output.SetSampleRate(1000);
    WriteSamples(100);
    output.Advance();
    clock.Advance(5000);

    EXPECT_EQ(speaker.starts, 1);
    EXPECT_EQ(output.PendingSamples(), 100u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
