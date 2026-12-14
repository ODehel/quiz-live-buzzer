#include <gtest/gtest.h>
#include <optional>
#include "Palette.h"
#include "ZoneStyle.h"

namespace
{
constexpr std::optional<size_t> NoZone = std::nullopt;

// Les pastilles de la maquette (`--letter-a` à `--letter-d`), décision #129 S5.
constexpr uint32_t LetterColors[4] = {0x1EC3FFu, 0xFF5FAEu, 0xFF9A2Eu, 0x2FD68Au};

// Une carte blanche, texte et lettre en encre sur la pastille de la couleur de la lettre.
void ExpectPlainCard(const ZoneStyle &style, size_t zone, bool dimmed)
{
    EXPECT_EQ(style.card, Palette::DimmedIf(Palette::White, dimmed));
    EXPECT_EQ(style.text, Palette::DimmedIf(Palette::Ink, dimmed));
    EXPECT_EQ(style.badge, Palette::DimmedIf(LetterColors[zone], dimmed));
    EXPECT_EQ(style.badgeText, Palette::DimmedIf(Palette::Ink, dimmed));
    EXPECT_FALSE(style.wrongFrame);
}
}

// US-FW-008 CA-9, US-FW-011 CA-2 (décision #129 S5) : le préfixe « A : » est remplacé par la lettre de la pastille, qui vient de la position de la zone.
TEST(ZoneStyleTest, TheLetterOfTheBadgeComesFromThePositionOfTheZone)
{
    for (size_t zone = 0; zone < 4; ++zone)
        EXPECT_EQ(ZoneStyle::For(zone, NoZone, NoZone, false).letter, static_cast<char>('A' + zone));
}

TEST(ZoneStyleTest, TheBadgesAreColoredByLetter)
{
    EXPECT_EQ(Palette::LetterA, 0x1EC3FFu);
    EXPECT_EQ(Palette::LetterB, 0xFF5FAEu);
    EXPECT_EQ(Palette::LetterC, 0xFF9A2Eu);
    EXPECT_EQ(Palette::LetterD, 0x2FD68Au);
}

// Une question : aucune zone en évidence, les quatre sont des cartes blanches au texte en encre (décision #129 S9 : plus de noir), une pastille de couleur par lettre.
TEST(ZoneStyleTest, WithNoZoneInEvidenceEveryZoneIsAWhiteCardWithInkTextAndAColoredBadge)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlainCard(ZoneStyle::For(zone, NoZone, NoZone, false), zone, false);
}

// US-FW-016 CA-9, choix d'Olivier du 2026-12-14 : à la phase éteinte du clignotement, la zone en évidence est une carte blanche vive, comme une proposition d'une question ouverte,
// donc distincte de ses voisines estompées ; sans cadre rouge (la zone en évidence n'est jamais celle de la réponse fausse).
TEST(ZoneStyleTest, TheZoneInEvidenceInTheOffPhaseIsAPlainCardLikeAChoiceOfAnOpenQuestion)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlainCard(ZoneStyle::For(zone, zone, NoZone, false, BlinkPhase::Off), zone, false);
}

// La phase éteinte ne change que la zone en évidence : les autres restent estompées, la zone du joueur garde son cadre rouge.
TEST(ZoneStyleTest, TheOffPhaseLeavesTheOtherZonesDimmedAndTheRedFrameOfThePlayer)
{
    EXPECT_EQ(ZoneStyle::For(0, 1, NoZone, false, BlinkPhase::Off).card, Palette::DimmedIf(Palette::White, true));
    EXPECT_TRUE(ZoneStyle::For(2, 1, 2, false, BlinkPhase::Off).wrongFrame);
}

// US-FW-011 CA-10, décision #128 Q6 : or plein, état allumé, texte en encre (S9) ; la pastille s'inverse comme la maquette (`.card.hit .badge` : fond encre, lettre or), quelle que soit la lettre.
TEST(ZoneStyleTest, TheZoneInEvidenceIsAGoldCardWithAnInkBadgeAndAGoldLetter)
{
    for (size_t zone = 0; zone < 4; ++zone)
    {
        const ZoneStyle style = ZoneStyle::For(zone, zone, NoZone, false);

        EXPECT_EQ(style.card, Palette::Gold);
        EXPECT_EQ(style.text, Palette::Ink);
        EXPECT_EQ(style.badge, Palette::Ink);
        EXPECT_EQ(style.badgeText, Palette::Gold);
        EXPECT_FALSE(style.wrongFrame);
    }
}

// Décision #129 S4 : les autres zones sont estompées à 40 %, pastille comprise (la pastille s'estompe avec sa carte : toute la carte est à 0,4 sur la maquette, `.card.dim`).
TEST(ZoneStyleTest, TheOtherZonesAreDimmedWithTheirBadgeWhenAZoneIsInEvidence)
{
    for (const size_t zone : {0u, 2u, 3u})
        ExpectPlainCard(ZoneStyle::For(zone, 1, NoZone, false), zone, true);
}

// Décision #129 S2 : la réponse fausse du joueur garde sa carte, son texte et sa pastille, non estompés, et porte le cadre rouge.
TEST(ZoneStyleTest, TheZoneOfTheWrongAnswerOfThePlayerIsAnUndimmedCardWithTheRedFrameEvenWhenAnotherZoneIsInEvidence)
{
    const ZoneStyle style = ZoneStyle::For(2, 1, 2, false);

    EXPECT_EQ(style.card, Palette::White);
    EXPECT_EQ(style.text, Palette::Ink);
    EXPECT_EQ(style.badge, Palette::LetterC);
    EXPECT_TRUE(style.wrongFrame);
}

// Une zone à la fois en évidence et « du joueur » n'existe pas (le producteur ne marque que la réponse fausse) : l'évidence l'emporte, sans cadre rouge.
TEST(ZoneStyleTest, AZoneBothInEvidenceAndThePlayersIsGoldWithoutTheRedFrame)
{
    const ZoneStyle style = ZoneStyle::For(1, 1, 1, false);

    EXPECT_EQ(style.card, Palette::Gold);
    EXPECT_FALSE(style.wrongFrame);
}

// US-FW-015 CA-11 : à la coupure, tout est estompé à 40 % (le blanc devient `#977ee5`), pastilles comprises ; le cadre rouge n'est pas redessiné (décision #129 S2).
TEST(ZoneStyleTest, OnTheConnectionLostScreenEveryCardAndItsBadgeIsDimmed)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlainCard(ZoneStyle::For(zone, NoZone, NoZone, true), zone, true);
    EXPECT_EQ(ZoneStyle::For(0, NoZone, NoZone, true).card, 0x977EE5u);
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheZoneInEvidenceIsDimmedGoldWithDimmedInkAndABadgeToMatch)
{
    const ZoneStyle style = ZoneStyle::For(3, 3, NoZone, true);

    EXPECT_EQ(style.card, Palette::Dimmed(Palette::Gold));
    EXPECT_EQ(style.text, Palette::Dimmed(Palette::Ink));
    EXPECT_EQ(style.badge, Palette::Dimmed(Palette::Ink));
    EXPECT_EQ(style.badgeText, Palette::Dimmed(Palette::Gold));
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheOtherZonesStayDimmedOnceNotTwice)
{
    ExpectPlainCard(ZoneStyle::For(0, 3, NoZone, true), 0, true);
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
