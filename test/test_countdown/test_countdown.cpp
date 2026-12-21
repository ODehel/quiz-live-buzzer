#include <gtest/gtest.h>
#include <limits>
#include "Countdown.h"

// US-FW-011 CA-7 : le chrono d'une question, sans écran ni horloge : l'heure du tour lui est donnée.
namespace
{
constexpr unsigned long Start = 10000;

// Un chrono parti de `seconds` sur autant, à l'heure `Start`.
Countdown StartedFrom(int seconds)
{
    return Countdown{seconds, seconds}.At(Start);
}
} // namespace

// Avant le premier tour, le chrono montre déjà sa valeur de départ : l'écran est dessiné avant que l'heure soit connue.
TEST(CountdownTest, ShowsItsStartingValueBeforeItIsGivenTheTime)
{
    EXPECT_EQ((Countdown{30, 30}.Seconds()), 30);
}

// Le départ est l'heure du premier tour, quelle qu'elle soit.
TEST(CountdownTest, StartsAtTheFirstTimeItIsGiven)
{
    EXPECT_EQ(StartedFrom(30).Seconds(), 30);
}

// Arrondi au supérieur : « N s » tant qu'il reste plus de N - 1 s.
TEST(CountdownTest, RoundsTheRemainingTimeUp)
{
    EXPECT_EQ(StartedFrom(30).At(Start + 999).Seconds(), 30);
    EXPECT_EQ(StartedFrom(30).At(Start + 1000).Seconds(), 29);
    EXPECT_EQ(StartedFrom(30).At(Start + 1999).Seconds(), 29);
    EXPECT_EQ(StartedFrom(30).At(Start + 2000).Seconds(), 28);
}

// Il s'arrête à « 0 s » et y reste, même après un tour très long.
TEST(CountdownTest, StopsAtZeroAndStaysThere)
{
    EXPECT_EQ(StartedFrom(30).At(Start + 29999).Seconds(), 1);
    EXPECT_EQ(StartedFrom(30).At(Start + 30000).Seconds(), 0);
    EXPECT_EQ(StartedFrom(30).At(Start + 31000).Seconds(), 0);
    EXPECT_EQ(StartedFrom(30).At(Start + 86400000).Seconds(), 0);
}

// Même quand le compteur de millisecondes a fait un tour complet (49,7 jours sur l'ESP32) : un chrono arrivé à 0 ne repart pas.
TEST(CountdownTest, DoesNotStartAgainOnceAtZeroWhenTheMillisecondCounterComesBackToItsStart)
{
    const Countdown over = StartedFrom(30).At(Start + 30000);

    EXPECT_EQ(over.At(Start).Seconds(), 0);
}

// Constat reporté d'office : le hub n'envoie pas de durée négative ; elle s'afficherait « 0 s ».
TEST(CountdownTest, ShowsZeroForANegativeStartingValue)
{
    EXPECT_EQ((Countdown{-3, 30}.Seconds()), 0);
    EXPECT_EQ((Countdown{-3, 30}.At(Start).Seconds()), 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
