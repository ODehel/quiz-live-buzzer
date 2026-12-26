#include <gtest/gtest.h>

#include <vector>
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "PairingPoller.h"
#include "PollingSleeper.h"

// Note les instants des tours, sur l'horloge du test.
class TimedPairingPoller : public PairingPoller
{
private:
    FakeClock &clock;

public:
    std::vector<unsigned long> polledAt;

    explicit TimedPairingPoller(FakeClock &clock) : clock(clock)
    {
    }

    void Poll() override
    {
        polledAt.push_back(clock.NowMilliseconds());
    }
};

class PollingSleeperTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
    TimedPairingPoller pairingPoller{clock};
    PollingSleeper pollingSleeper{sleeper, pairingPoller};
};

// US-FW-024 CA-11 : une attente longue (les 5 s entre deux logins) reste réactive, une écriture Bluetooth y est servie en 100 ms au plus.
TEST_F(PollingSleeperTest, ServesThePairingEveryHundredMillisecondsOfALongWait)
{
    pollingSleeper.Sleep(300);

    EXPECT_EQ(pairingPoller.polledAt, (std::vector<unsigned long>{100, 200, 300}));
}

// Une attente qui n'est pas un multiple de 100 ms garde sa durée exacte.
TEST_F(PollingSleeperTest, SleepsExactlyTheAskedDuration)
{
    pollingSleeper.Sleep(250);

    EXPECT_EQ(clock.NowMilliseconds(), 250u);
    EXPECT_EQ(pairingPoller.polledAt, (std::vector<unsigned long>{100, 200, 250}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
