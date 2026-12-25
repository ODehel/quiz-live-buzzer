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

// Sur le bandeau or allumé de « À toi ! » (US-FW-012 CA-8), le blanc et le rose ne se lisent pas : le chrono prend l'encre, comme le texte du bandeau (palette : « texte sur or »), et le rouge dans les cinq dernières secondes.
TEST(CountdownStyleTest, OnTheGoldBannerTheCountdownIsInkThenRed)
{
    EXPECT_EQ(CountdownStyle::OnGold(Countdown{30, 30}).remaining, Palette::Ink);
    EXPECT_EQ(CountdownStyle::OnGold(Countdown{6, 30}).remaining, Palette::Ink);
    EXPECT_EQ(CountdownStyle::OnGold(Countdown{5, 30}).remaining, Palette::Red);
    EXPECT_EQ(CountdownStyle::OnGold(Countdown{0, 30}).remaining, Palette::Red);
}

// La part écoulée de l'anneau est l'encre éclaircie vers l'or (25 %), la même du début à la fin.
TEST(CountdownStyleTest, OnTheGoldBannerTheTrackIsTheInkLightenedTowardsGold)
{
    const uint32_t track = Palette::Mix(Palette::Ink, Palette::Gold, 25);
    EXPECT_EQ(CountdownStyle::OnGold(Countdown{30, 30}).track, track);
    EXPECT_EQ(CountdownStyle::OnGold(Countdown{5, 30}).track, track);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
