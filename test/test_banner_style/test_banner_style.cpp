#include <gtest/gtest.h>
#include "BannerStyle.h"
#include "Palette.h"

// US-FW-013 CA-7 : « Validé » en bandeau or plein (état allumé, décision #128 Q6), avec une coche, texte en encre (décision #129 S9).
TEST(BannerStyleTest, ValidatedIsAGoldBannerWithACheckAndInkText)
{
    const BannerStyle style = BannerStyle::For(SpeedVerdict::Validated);

    EXPECT_EQ(style.background, Palette::Gold);
    EXPECT_EQ(style.text, Palette::Ink);
    EXPECT_TRUE(style.check);
}

// US-FW-013 CA-8, décision #129 S1 : « Raté » en bandeau rouge `#e8174f`, texte blanc, sans coche.
TEST(BannerStyleTest, MissedIsARedBannerWithWhiteText)
{
    const BannerStyle style = BannerStyle::For(SpeedVerdict::Missed);

    EXPECT_EQ(style.background, Palette::Red);
    EXPECT_EQ(style.text, Palette::White);
    EXPECT_FALSE(style.check);
}

// US-FW-013 CA-9 : « Question terminée » sur un bandeau sobre `#4a27d6`, texte blanc.
TEST(BannerStyleTest, OverIsTheCalmBanner)
{
    const BannerStyle style = BannerStyle::For(SpeedVerdict::Over);

    EXPECT_EQ(style.background, Palette::Header);
    EXPECT_EQ(style.text, Palette::White);
    EXPECT_FALSE(style.check);
}

// US-FW-012 CA-8, US-FW-016 CA-9, décisions #128 Q6 et #129 S9 : « À toi ! » en bandeau or plein, état allumé et fixe, texte en encre, sans coche.
TEST(BannerStyleTest, YourTurnIsALitGoldBannerWithInkTextAndNoCheck)
{
    const BannerStyle style = BannerStyle::YourTurn();

    EXPECT_EQ(style.background, Palette::Gold);
    EXPECT_EQ(style.text, Palette::Ink);
    EXPECT_FALSE(style.check);
}

// Le bandeau sobre : « Question terminée » et « X a buzzé » (US-FW-012 CA-9).
TEST(BannerStyleTest, TheCalmBannerIsOnTheHeaderColorWithWhiteText)
{
    const BannerStyle style = BannerStyle::Calm();

    EXPECT_EQ(style.background, Palette::Header);
    EXPECT_EQ(style.text, Palette::White);
    EXPECT_FALSE(style.check);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
