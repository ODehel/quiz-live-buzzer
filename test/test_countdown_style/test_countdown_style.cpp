#include <gtest/gtest.h>
#include "Countdown.h"
#include "CountdownStyle.h"
#include "Palette.h"

// US-FW-011 CA-7 : le chrono est blanc, puis rose dans les cinq dernières secondes, texte et anneau ensemble.
TEST(CountdownStyleTest, TheCountdownIsWhiteUntilSixSeconds)
{
    EXPECT_EQ(CountdownStyle::For(Countdown{30, 30}).remaining, Palette::White);
    EXPECT_EQ(CountdownStyle::For(Countdown{6, 30}).remaining, Palette::White);
}

TEST(CountdownStyleTest, TheCountdownIsPinkFromFiveSecondsDown)
{
    EXPECT_EQ(CountdownStyle::For(Countdown{5, 30}).remaining, Palette::Pink);
    EXPECT_EQ(CountdownStyle::For(Countdown{0, 30}).remaining, Palette::Pink);
}

// La piste de l'anneau est celle de la maquette (`mockup.css`, `--track`), la même du début à la fin.
TEST(CountdownStyleTest, TheTrackOfTheRingKeepsItsColour)
{
    EXPECT_EQ(CountdownStyle::For(Countdown{30, 30}).track, 0x8E6DF7u);
    EXPECT_EQ(CountdownStyle::For(Countdown{5, 30}).track, 0x8E6DF7u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
