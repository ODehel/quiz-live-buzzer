#include <gtest/gtest.h>

#include "../mocks/LoginFakes.h"
#include "BoardWakeUp.h"
#include "I2cDevice.h"

namespace
{
// Une puce du bus qui répond à partir de l'instant donné, sur l'horloge du test (0 : dès la mise sous tension).
class FakeI2cDevice : public I2cDevice
{
public:
    explicit FakeI2cDevice(FakeClock &clock) : clock(clock) {}

    unsigned long answersFrom = 0;

    bool Answers() override
    {
        return clock.NowMilliseconds() >= answersFrom;
    }

private:
    FakeClock &clock;
};

class BoardWakeUpTest : public ::testing::Test
{
protected:
    FakeClock clock;
    FakeI2cDevice controllerDevice{clock};
    FakeI2cDevice touchDevice{clock};
    BoardWakeUp boardWakeUp{controllerDevice, touchDevice};
};
}

// Décision #249 : le contrôleur (0x30) et le tactile (0x5D) répondent dès la première lecture, le démarrage n'attend pas.
TEST_F(BoardWakeUpTest, ABoardThatAnswersAtOnceIsReadyWithoutWaiting)
{
    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_TRUE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 0u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
