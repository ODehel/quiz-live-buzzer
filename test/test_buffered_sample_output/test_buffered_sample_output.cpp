#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "BufferedSampleOutput.h"
#include "Speaker.h"

namespace
{
using Samples = std::vector<int16_t>;

// Haut-parleur factice : garde les échantillons pris, dans l'ordre ; chaque prise est bornée par `room` (sans limite par
// défaut), que le test pose avant le tour.
class FakeSpeaker : public Speaker
{
public:
    Samples played;
    size_t room = SIZE_MAX;

    size_t TakeWithoutWaiting(const int16_t *samples, size_t count) override
    {
        const size_t taken = std::min(count, room);
        played.insert(played.end(), samples, samples + taken);
        room -= taken;
        return taken;
    }
};

class BufferedSampleOutputTest : public ::testing::Test
{
protected:
    FakeSpeaker speaker;
    BufferedSampleOutput output{speaker};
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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
