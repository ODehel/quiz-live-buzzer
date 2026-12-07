#include <gtest/gtest.h>

#include <string>
#include <vector>
#include "../mocks/SoundMocks.h"
#include "SoundQueue.h"

namespace
{
using Sounds = std::vector<std::string>;
}

// US-FW-021 CA-3 : un son qui arrive sur une file vide se joue aussitôt.
TEST(SoundQueueTest, ASoundArrivingOnAnIdlePlayerIsPlayedAtOnce)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};

    queue.Enqueue("BUZZ_PRESSED");

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-3 : un son qui arrive pendant un autre attend sa fin, sans l'interrompre.
TEST(SoundQueueTest, ASoundArrivingDuringAnotherWaitsForItsEnd)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");

    queue.Enqueue("CORRECT_ANSWER");
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
    EXPECT_EQ(player.stops, 0);

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "CORRECT_ANSWER"}));
}

// US-FW-021 CA-3 : les sons en attente se jouent dans l'ordre d'arrivée.
TEST(SoundQueueTest, WaitingSoundsArePlayedInOrderOfArrival)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("TIMER_END");
    queue.Enqueue("GAME_END");

    player.Finish();
    queue.Advance();
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "TIMER_END", "GAME_END"}));
}

// US-FW-021 CA-3 : deux messages identiques de suite sont deux sons.
TEST(SoundQueueTest, TwoIdenticalSoundsInARowArePlayedTwice)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("BUZZ_LOCKED");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_LOCKED", "BUZZ_LOCKED"}));
}

// Rien n'attend : le tour de boucle ne lance rien.
TEST(SoundQueueTest, AdvancingAnEmptyQueuePlaysNothing)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};

    queue.Advance();

    EXPECT_TRUE(player.attempts.empty());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
