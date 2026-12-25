#include <gtest/gtest.h>
#include "Palette.h"
#include "ScreenModel.h"
#include "StatusBannerStyle.h"

static StatusBannerScreen YourTurn()
{
    return StatusBannerScreen{"", "À toi !", "Quel est le plus long fleuve de France ?", "Réponds à voix haute"};
}

static StatusBannerScreen SomeoneBuzzed()
{
    return StatusBannerScreen{"Julien", " a buzzé", "Quel est le plus long fleuve de France ?", ""};
}

// US-FW-012 CA-8, décisions #128 Q6, #129 S9 et #128 Q5 : « À toi ! » est le bandeau or allumé, fixe, en encre ; le titre retenu reste blanc ; le pied est en lavande.
TEST(StatusBannerStyleTest, YourTurnIsTheLitGoldBannerWithAWhiteTitleAndALavenderFooter)
{
    const StatusBannerStyle style = StatusBannerStyle::For(YourTurn());

    EXPECT_EQ(style.banner.background, Palette::Gold);
    EXPECT_EQ(style.banner.text, Palette::Ink);
    EXPECT_FALSE(style.banner.check);
    EXPECT_EQ(style.title, Palette::White);
    EXPECT_EQ(style.footer, Palette::Lavender);
}

// US-FW-012 CA-9, décisions #129 S3 et S4 : « X a buzzé » est le bandeau sobre `#4a27d6`, le nom en or, et le titre retenu est estompé à l'opacité unique de 0,4 sur le fond.
TEST(StatusBannerStyleTest, SomeoneBuzzedIsTheCalmBannerWithAGoldNameAndADimmedTitle)
{
    const StatusBannerStyle style = StatusBannerStyle::For(SomeoneBuzzed());

    EXPECT_EQ(style.banner.background, Palette::Header);
    EXPECT_EQ(style.banner.text, Palette::White);
    EXPECT_FALSE(style.banner.check);
    EXPECT_EQ(style.name, Palette::Gold);
    EXPECT_EQ(style.title, Palette::Dimmed(Palette::White));
    EXPECT_EQ(style.title, 0x977EE5u); // le blanc à 40 % sur `#5228d4`
}

// US-FW-016 CA-9 : « À toi ! » éteint : le bandeau passe à `#4a27d6` et blanc ; le titre retenu et le pied ne clignotent pas.
TEST(StatusBannerStyleTest, YourTurnOffChangesOnlyTheBanner)
{
    const StatusBannerStyle style = StatusBannerStyle::For(YourTurn(), BlinkPhase::Off);

    EXPECT_EQ(style.banner.background, Palette::Header);
    EXPECT_EQ(style.banner.text, Palette::White);
    EXPECT_EQ(style.title, Palette::White);
    EXPECT_EQ(style.footer, Palette::Lavender);
}

// US-FW-016 CA-5 : « X a buzzé » ne clignote pas, sa phase est sans effet.
TEST(StatusBannerStyleTest, SomeoneBuzzedIgnoresThePhase)
{
    const StatusBannerStyle off = StatusBannerStyle::For(SomeoneBuzzed(), BlinkPhase::Off);

    EXPECT_EQ(off.banner.background, StatusBannerStyle::For(SomeoneBuzzed()).banner.background);
    EXPECT_EQ(off.name, Palette::Gold);
}

// Le chrono du bandeau d'état se peint en encre sur l'or allumé de « À toi ! » seulement : sa phase éteinte et « X a buzzé » ont un fond sobre.
TEST(StatusBannerStyleTest, TheCountdownIsOnGoldOnlyOnTheLitYourTurnBanner)
{
    EXPECT_TRUE(StatusBannerStyle::For(YourTurn(), BlinkPhase::Lit).countdownOnGold);
    EXPECT_FALSE(StatusBannerStyle::For(YourTurn(), BlinkPhase::Off).countdownOnGold);
    EXPECT_FALSE(StatusBannerStyle::For(SomeoneBuzzed()).countdownOnGold);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
