#include <gtest/gtest.h>
#include <optional>
#include "Palette.h"
#include "ZoneStyle.h"

namespace
{
constexpr std::optional<size_t> NoZone = std::nullopt;

void ExpectPlain(const ZoneStyle &style, uint32_t color)
{
    EXPECT_FALSE(style.filled);
    EXPECT_EQ(style.color, color);
    EXPECT_EQ(style.text, color);
    EXPECT_FALSE(style.wrongFrame);
}
}

// Une question : aucune zone en évidence, les quatre sont cadrées en blanc.
TEST(ZoneStyleTest, WithNoZoneInEvidenceEveryZoneIsPlainWhite)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlain(ZoneStyle::For(zone, NoZone, NoZone, false), Palette::White);
}

// US-FW-011 CA-10, décision #128 Q6 : or plein, état allumé ; décision #129 S9 : le texte sur or est en encre, plus en noir.
TEST(ZoneStyleTest, TheZoneInEvidenceIsFilledWithGoldAndItsTextIsInk)
{
    const ZoneStyle style = ZoneStyle::For(1, 1, NoZone, false);

    EXPECT_TRUE(style.filled);
    EXPECT_EQ(style.color, Palette::Gold);
    EXPECT_EQ(style.text, Palette::Ink);
    EXPECT_FALSE(style.wrongFrame);
}

// Décision #129 S4 : les autres zones sont estompées à 40 % (la valeur précalculée du blanc, `#977ee5`), cadre et texte.
TEST(ZoneStyleTest, TheOtherZonesAreDimmedWhenAZoneIsInEvidence)
{
    for (const size_t zone : {0u, 2u, 3u})
        ExpectPlain(ZoneStyle::For(zone, 1, NoZone, false), Palette::Dimmed(Palette::White));
}

// Décision #129 S2 : la réponse fausse du joueur garde son cadre et son texte blancs, non estompés, et porte le cadre rouge.
TEST(ZoneStyleTest, TheZoneOfTheWrongAnswerOfThePlayerIsWhiteWithTheRedFrameEvenWhenAnotherZoneIsInEvidence)
{
    const ZoneStyle style = ZoneStyle::For(2, 1, 2, false);

    EXPECT_FALSE(style.filled);
    EXPECT_EQ(style.color, Palette::White);
    EXPECT_EQ(style.text, Palette::White);
    EXPECT_TRUE(style.wrongFrame);
}

// Une zone à la fois en évidence et « du joueur » n'existe pas (le producteur ne marque que la réponse fausse) : l'évidence l'emporte, sans cadre rouge.
TEST(ZoneStyleTest, AZoneBothInEvidenceAndThePlayersIsGoldWithoutTheRedFrame)
{
    const ZoneStyle style = ZoneStyle::For(1, 1, 1, false);

    EXPECT_TRUE(style.filled);
    EXPECT_FALSE(style.wrongFrame);
}

// US-FW-015 CA-11 : à la coupure, tout est estompé à 40 % (le blanc devient `#977ee5`), la zone en évidence comprise (or et encre estompés) ; le cadre rouge n'est pas redessiné (décision #129 S2).
TEST(ZoneStyleTest, OnTheConnectionLostScreenEveryZoneIsDimmed)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlain(ZoneStyle::For(zone, NoZone, NoZone, true), 0x977EE5u);
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheZoneInEvidenceIsDimmedGoldAndDimmedInk)
{
    const ZoneStyle style = ZoneStyle::For(3, 3, NoZone, true);

    EXPECT_TRUE(style.filled);
    EXPECT_EQ(style.color, Palette::Dimmed(Palette::Gold));
    EXPECT_EQ(style.text, Palette::Dimmed(Palette::Ink));
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheOtherZonesStayDimmedOnceNotTwice)
{
    ExpectPlain(ZoneStyle::For(0, 3, NoZone, true), Palette::Dimmed(Palette::White));
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheRedFrameIsNotDrawn)
{
    EXPECT_FALSE(ZoneStyle::For(2, 1, 2, true).wrongFrame);
}

// Né vert (contrat, US-FW-015 CA-11, décision #129 S2) : même sans zone en évidence, l'écran de coupure ne redessine pas le cadre rouge. Muté : la clause `!dimmedScreen` du cadre rouge retirée.
TEST(ZoneStyleTest, OnTheConnectionLostScreenTheRedFrameIsNotDrawnEvenWithNoZoneInEvidence)
{
    EXPECT_FALSE(ZoneStyle::For(2, NoZone, 2, true).wrongFrame);
    EXPECT_TRUE(ZoneStyle::For(2, NoZone, 2, false).wrongFrame);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
