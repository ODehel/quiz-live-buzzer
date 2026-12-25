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

// L'urgence : 5 s affichées ou moins, « 0 s » compris.
TEST(CountdownTest, IsUrgentFromFiveSecondsDown)
{
    EXPECT_FALSE(StartedFrom(6).IsUrgent());
    EXPECT_TRUE(StartedFrom(5).IsUrgent());
    EXPECT_TRUE(StartedFrom(0).IsUrgent());
}

// L'urgence suit la seconde affichée, pas la valeur de départ.
TEST(CountdownTest, BecomesUrgentWhenItShowsFiveSeconds)
{
    EXPECT_FALSE(StartedFrom(30).At(Start + 24999).IsUrgent());
    EXPECT_TRUE(StartedFrom(30).At(Start + 25000).IsUrgent());
}

// L'anneau montre la part du temps TOTAL qui reste (choix d'Olivier du 2026-12-21), y compris au rejeu d'une question déjà entamée : 10 s restantes sur 30, un tiers.
TEST(CountdownTest, TheRingIsTheShareOfTheTotalTimeThatIsLeft)
{
    EXPECT_FLOAT_EQ((Countdown{30, 30}.RemainingShare()), 1.0f);
    EXPECT_FLOAT_EQ((Countdown{10, 30}.RemainingShare()), 1.0f / 3);
}

// L'anneau se vide avec la seconde affichée.
TEST(CountdownTest, TheRingEmptiesWithTheSecondsShown)
{
    EXPECT_FLOAT_EQ(StartedFrom(20).At(Start + 4999).RemainingShare(), 0.8f);
    EXPECT_FLOAT_EQ(StartedFrom(20).At(Start + 5000).RemainingShare(), 0.75f);
    EXPECT_FLOAT_EQ(StartedFrom(20).At(Start + 20000).RemainingShare(), 0.0f);
}

// Constats reportés d'office (le hub n'en envoie pas) : plus de temps restant que de temps total, l'anneau est plein ; à 0 s il est vide, quel que soit le total.
TEST(CountdownTest, TheRingIsNeverMoreThanFullNorLessThanEmpty)
{
    EXPECT_FLOAT_EQ((Countdown{40, 30}.RemainingShare()), 1.0f);
    EXPECT_FLOAT_EQ((Countdown{10, 0}.RemainingShare()), 1.0f);
    EXPECT_FLOAT_EQ((Countdown{10, -5}.RemainingShare()), 1.0f);
    EXPECT_FLOAT_EQ((Countdown{0, 0}.RemainingShare()), 0.0f);
    EXPECT_FLOAT_EQ((Countdown{-3, -3}.RemainingShare()), 0.0f);
}

// US-FW-012 CA-3, décision #246 : « Buzz envoyé » et « X a buzzé » montrent le chrono figé à la seconde qu'il affichait ; le chrono tenu garde le total de la question pour son anneau.
TEST(CountdownTest, AHeldCountdownShowsTheSecondTheCountdownShowedAndKeepsItsTotalTime)
{
    const Countdown held = StartedFrom(30).At(Start + 4000).Held();

    EXPECT_EQ(held.Seconds(), 26);
    EXPECT_FLOAT_EQ(held.RemainingShare(), 26.0f / 30);
}

// Tenu à 5 s ou moins, il reste rose ; tenu à 0 s, il reste à « 0 s ».
TEST(CountdownTest, AHeldCountdownKeepsItsUrgency)
{
    EXPECT_TRUE(StartedFrom(30).At(Start + 25000).Held().IsUrgent());
    EXPECT_FALSE(StartedFrom(30).At(Start + 24000).Held().IsUrgent());
    EXPECT_EQ(StartedFrom(30).At(Start + 30000).Held().Seconds(), 0);
}

// Le total de la question est ce que l'anneau plein représente : `buzz_locked` le prend du chrono de l'ouverture, qui le tient de `time_limit`.
TEST(CountdownTest, ItKnowsTheTotalTimeOfTheQuestion)
{
    EXPECT_EQ((Countdown{10, 30}.TotalSeconds()), 30);
}

// Né vert (contrat, US-FW-016 CA-1) : la durée est une différence non signée, exacte quand le compteur déborde (32 bits sur l'ESP32, la largeur d'`unsigned long` ici).
TEST(CountdownTest, KeepsItsPaceWhenTheMillisecondCounterOverflows)
{
    const unsigned long beforeOverflow = std::numeric_limits<unsigned long>::max() - 99;
    const Countdown countdown = Countdown{30, 30}.At(beforeOverflow);

    EXPECT_EQ(countdown.At(beforeOverflow + 999).Seconds(), 30);
    EXPECT_EQ(countdown.At(beforeOverflow + 1000).Seconds(), 29);
}

// Deux chronos sont égaux s'ils montrent la même chose et la montreront encore : même départ, même total, même heure de départ, même seconde. Un test par champ.
TEST(CountdownEqualityTest, TwoCountdownsWithTheSameFieldsAreEqual)
{
    EXPECT_TRUE((Countdown{30, 30}) == (Countdown{30, 30}));
    EXPECT_TRUE(StartedFrom(30).At(Start + 2000) == StartedFrom(30).At(Start + 2500));
}

TEST(CountdownEqualityTest, CountdownsThatDifferByOneFieldAreNotEqual)
{
    EXPECT_FALSE((Countdown{30, 30}) == (Countdown{29, 30}));
    EXPECT_FALSE((Countdown{30, 30}) == (Countdown{30, 31}));
    EXPECT_FALSE((Countdown{30, 30}) == (Countdown{30, 30}.At(Start)));
    EXPECT_FALSE(StartedFrom(30) == StartedFrom(30).At(Start + 1000));
    EXPECT_FALSE((Countdown{30, 30}.At(Start).At(Start + 1000)) == (Countdown{29, 30}.At(Start)));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
