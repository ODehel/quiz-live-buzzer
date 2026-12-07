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

// US-FW-021 CA-3, la borne côté permis : un son en cours et quatre en attente se jouent tous.
TEST(SoundQueueTest, FourWaitingSoundsAreAllKept)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("BUZZ_INVALIDATED");
    queue.Enqueue("CORRECT_ANSWER");
    queue.Enqueue("WRONG_ANSWER");

    for (int i = 0; i < 4; i++)
    {
        player.Finish();
        queue.Advance();
    }

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "BUZZ_LOCKED", "BUZZ_INVALIDATED", "CORRECT_ANSWER", "WRONG_ANSWER"}));
}

// US-FW-021 CA-3, la borne côté refusé : si quatre attendent déjà, le plus ancien en attente est jeté, jamais le son en cours.
TEST(SoundQueueTest, AFifthWaitingSoundDropsTheOldestWaitingOneAndNeverTheCurrentOne)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("BUZZ_INVALIDATED");
    queue.Enqueue("CORRECT_ANSWER");
    queue.Enqueue("WRONG_ANSWER");
    queue.Enqueue("TIMER_END");

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
    EXPECT_EQ(player.stops, 0);

    for (int i = 0; i < 5; i++)
    {
        player.Finish();
        queue.Advance();
    }

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "BUZZ_INVALIDATED", "CORRECT_ANSWER", "WRONG_ANSWER", "TIMER_END"}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
