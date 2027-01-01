#include <gtest/gtest.h>

#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "HubAddress.h"
#include "HubLocation.h"

const HubAddress OldHub{"192.168.0.12", 3000};
const HubAddress NewHub{"192.168.0.57", 3000};

// La tâche du login lit l'adresse pendant que `loop()` peut la changer : l'une attend l'autre, l'hôte et le port vont toujours ensemble.
TEST(HubLocationTest, GivesTheAddressWrittenByTheTaskThatHeldTheLock)
{
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    hubLocation.Set(OldHub);
    lock.beforeLock = [&hubLocation] { hubLocation.Set(NewHub); };

    const HubAddress hub = hubLocation.Get();

    EXPECT_EQ(hub, NewHub);
}

TEST(HubLocationTest, KeepsTheAddressReadWhenAnotherTaskWritesRightAfter)
{
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    hubLocation.Set(OldHub);
    lock.afterUnlock = [&hubLocation] { hubLocation.Set(NewHub); };

    const HubAddress hub = hubLocation.Get();

    EXPECT_EQ(hub, OldHub);
    EXPECT_EQ(hubLocation.Get(), NewHub);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
