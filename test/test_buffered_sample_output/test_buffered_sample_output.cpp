#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>
#include "../mocks/SpeakerFakes.h"
#include "BufferedSampleOutput.h"

namespace
{
using Samples = std::vector<int16_t>;

class BufferedSampleOutputTest : public ::testing::Test
{
protected:
    FakeSpeaker speaker;
    BufferedSampleOutput output{speaker, FullScaleVolumePercent};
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

// US-FW-021 CA-10 et CA-12 : un tour donne au haut-parleur les échantillons écrits, dans l'ordre ; ils n'attendent plus.
TEST_F(BufferedSampleOutputTest, ATurnGivesTheSpeakerTheWrittenSamplesInOrder)
{
    output.Write(1);
    output.Write(-2);
    output.Write(300);

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{1, -2, 300}));
    EXPECT_EQ(output.PendingSamples(), 0u);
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
    ASSERT_EQ(output.PendingSamples(), 3u);
    speaker.room = SIZE_MAX;

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{1, 2, 3, 4, 5}));
    EXPECT_EQ(output.PendingSamples(), 0u);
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
    EXPECT_EQ(output.PendingSamples(), 0u);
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
    BufferedSampleOutput output{speaker, 50};
    output.Write(1000);
    output.Write(-1000);

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{500, -500}));
}

// US-FW-021 CA-13, constat 5 : sans volume donné, la sortie applique la constante de configuration `SpeakerVolumePercent`.
TEST(BufferedSampleOutputVolumeTest, GivesTheSpeakerTheSamplesAtTheConfiguredVolumeByDefault)
{
    FakeSpeaker speaker;
    BufferedSampleOutput output{speaker};
    output.Write(1000);

    output.Advance();

    EXPECT_EQ(speaker.played, (Samples{static_cast<int16_t>(1000 * SpeakerVolumePercent / 100)}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
