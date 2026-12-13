#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>
#include "StereoFrames.h"

namespace
{
using Frames = std::vector<int16_t>;

// Un sortie stéréo factice : garde les échantillons reçus, entrelacés (gauche, droit), et en prend au plus `capacity` trames.
class FakeStereoSink
{
public:
    Frames received;
    size_t capacity = SIZE_MAX;

    size_t operator()(const int16_t *frames, size_t frameCount)
    {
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

// CA-10 : une écriture ne bloque jamais, la sortie peut ne prendre que les premiers : le nombre de samples pris est rendu, et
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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
