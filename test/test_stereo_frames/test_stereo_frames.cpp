#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>
#include "StereoFrames.h"

namespace
{
using Frames = std::vector<int16_t>;

// Une sortie stéréo factice : garde les échantillons reçus, entrelacés (gauche, droit), et en prend au plus `capacity` trames.
class FakeStereoSink
{
public:
    Frames received;
    std::vector<size_t> callSizes;
    size_t capacity = SIZE_MAX;

    size_t operator()(const int16_t *frames, size_t frameCount)
    {
        callSizes.push_back(frameCount);
        const size_t taken = frameCount < capacity ? frameCount : capacity;
        received.insert(received.end(), frames, frames + taken * 2);
        capacity -= taken;
        return taken;
    }
};
}

// US-FW-021 CA-13 : le haut-parleur est sur le canal droit des cartes V1.2 et V1.3 (Elecrow, lesson-10) : chaque échantillon
// mono part sur les deux canaux.
TEST(StereoFramesTest, WritesEachSampleOnBothChannels)
{
    FakeStereoSink sink;
    const int16_t samples[] = {100, -200, 300};

    WriteOnBothChannels(samples, 3, sink);

    EXPECT_EQ(sink.received, (Frames{100, 100, -200, -200, 300, 300}));
}

// CA-10 : une écriture ne bloque jamais, la sortie peut ne prendre que les premiers : le nombre d'échantillons pris est rendu, et
// rien n'est écrit au-delà.
TEST(StereoFramesTest, GivesBackTheNumberOfSamplesTheSinkTook)
{
    FakeStereoSink sink;
    sink.capacity = 2;
    const int16_t samples[] = {100, -200, 300};

    const size_t taken = WriteOnBothChannels(samples, 3, sink);

    EXPECT_EQ(taken, 2u);
    EXPECT_EQ(sink.received, (Frames{100, 100, -200, -200}));
}

// Un appel de l'écriture par échantillon coûterait un appel du pilote pour 4 octets : les échantillons partent par paquets de
// `StereoChunkSamples`.
TEST(StereoFramesTest, WritesTheSamplesInChunksInOrder)
{
    FakeStereoSink sink;
    std::vector<int16_t> samples(StereoChunkSamples * 2 + 5);
    for (size_t index = 0; index < samples.size(); ++index)
        samples[index] = static_cast<int16_t>(index);

    const size_t taken = WriteOnBothChannels(samples.data(), samples.size(), sink);

    EXPECT_EQ(taken, samples.size());
    EXPECT_EQ(sink.callSizes, (std::vector<size_t>{StereoChunkSamples, StereoChunkSamples, 5}));
    ASSERT_EQ(sink.received.size(), samples.size() * 2);
    for (size_t index = 0; index < samples.size(); ++index)
    {
        EXPECT_EQ(sink.received[index * 2], samples[index]);
        EXPECT_EQ(sink.received[index * 2 + 1], samples[index]);
    }
}

// CA-10 : la sortie pleine au milieu d'un paquet arrête l'écriture : aucun nouvel appel, les échantillons restants sont à rendre
// au prochain tour.
TEST(StereoFramesTest, StopsAtTheFirstChunkTheSinkDoesNotTakeWhole)
{
    FakeStereoSink sink;
    sink.capacity = StereoChunkSamples + 2;
    std::vector<int16_t> samples(StereoChunkSamples * 3);

    const size_t taken = WriteOnBothChannels(samples.data(), samples.size(), sink);

    EXPECT_EQ(taken, StereoChunkSamples + 2);
    EXPECT_EQ(sink.callSizes, (std::vector<size_t>{StereoChunkSamples, StereoChunkSamples}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
