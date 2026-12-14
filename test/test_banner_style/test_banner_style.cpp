#include <gtest/gtest.h>
#include "BannerStyle.h"
#include "BlinkPhase.h"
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

// US-FW-016 CA-9, décisions #128 Q6 et #207 : « À toi ! » éteint est le bandeau sobre `#4a27d6`, texte blanc, sans coche ; allumé, il reste l'or en encre.
TEST(BannerStyleTest, YourTurnOffIsTheHeaderColorWithWhiteText)
{
    const BannerStyle style = BannerStyle::YourTurn(BlinkPhase::Off);

    EXPECT_EQ(style.background, Palette::Header);
    EXPECT_EQ(style.text, Palette::White);
    EXPECT_FALSE(style.check);
    EXPECT_EQ(BannerStyle::YourTurn(BlinkPhase::Lit).background, Palette::Gold);
}

// US-FW-016 CA-9, choix d'Olivier du 2026-12-14 (décision #208) : « Validé » éteint est `#4a27d6` ; le texte et la coche sont blancs, la coche reste dessinée (pas de saut de mise en page).
TEST(BannerStyleTest, ValidatedOffIsTheHeaderColorWithAWhiteCheckAndWhiteText)
{
    const BannerStyle style = BannerStyle::For(SpeedVerdict::Validated, BlinkPhase::Off);

    EXPECT_EQ(style.background, Palette::Header);
    EXPECT_EQ(style.text, Palette::White);
    EXPECT_TRUE(style.check);
    EXPECT_EQ(BannerStyle::For(SpeedVerdict::Validated, BlinkPhase::Lit).background, Palette::Gold);
}

// US-FW-016 CA-5 : « Raté » et « Question terminée » ne clignotent pas : leur bandeau est le même aux deux phases.
TEST(BannerStyleTest, MissedAndOverDoNotChangeWithThePhase)
{
    EXPECT_EQ(BannerStyle::For(SpeedVerdict::Missed, BlinkPhase::Off).background, Palette::Red);
    EXPECT_EQ(BannerStyle::For(SpeedVerdict::Over, BlinkPhase::Off).background, Palette::Header);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
