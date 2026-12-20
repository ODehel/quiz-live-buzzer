#include <gtest/gtest.h>
#include <optional>
#include "Palette.h"
#include "ChoiceMark.h"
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
    EXPECT_FALSE(style.choiceMark.has_value());
}

// Les marques d'un écran : `highlighted` clignote ; au vote c'est le choix du joueur (`isChoice`), au résultat la bonne réponse, et `player` est alors la zone du joueur. Couleur du joueur : la deuxième.
constexpr uint32_t PlayerColor = Palette::PlayerColors[1];

ZoneMarks Vote(size_t zone)
{
    return {zone, true, NoZone, ChoiceMark::For(PlayerColor)};
}

ZoneMarks Result(std::optional<size_t> correct, std::optional<size_t> player)
{
    return {correct, false, player, ChoiceMark::For(PlayerColor)};
}

const ZoneMarks NothingMarked{};
}

// US-FW-008 CA-9, US-FW-011 CA-2 (décision #129 S5) : le préfixe « A : » est remplacé par la lettre de la pastille, qui vient de la position de la zone.
TEST(ZoneStyleTest, TheLetterOfTheBadgeComesFromThePositionOfTheZone)
{
    for (size_t zone = 0; zone < 4; ++zone)
        EXPECT_EQ(ZoneStyle::For(zone, NothingMarked).letter, static_cast<char>('A' + zone));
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
        ExpectPlainCard(ZoneStyle::For(zone, NothingMarked), zone, false);
}

// US-FW-011 CA-10, charte § 3 : le choix du joueur reste une carte BLANCHE (« mon choix » n'est plus en or), au cadre et à l'étiquette de la couleur du joueur.
TEST(ZoneStyleTest, TheChoiceOfThePlayerIsAWhiteCardWithTheMarkInTheColourOfThePlayer)
{
    for (size_t zone = 0; zone < 4; ++zone)
    {
        const ZoneStyle style = ZoneStyle::For(zone, Vote(zone));

        EXPECT_EQ(style.card, Palette::White);
        EXPECT_EQ(style.text, Palette::Ink);
        EXPECT_EQ(style.badge, LetterColors[zone]);
        ASSERT_TRUE(style.choiceMark.has_value());
        EXPECT_EQ(style.choiceMark->color, PlayerColor);
        EXPECT_EQ(style.choiceMark->ink, Palette::Ink);
    }
}

// Charte § 3 : « rien ne s'estompe tant que le temps court » : au vote, les trois autres cartes restent vives et sans marque.
TEST(ZoneStyleTest, DuringTheVoteTheOtherZonesAreNotDimmedAndHaveNoMark)
{
    for (const size_t zone : {0u, 2u, 3u})
        ExpectPlainCard(ZoneStyle::For(zone, Vote(1)), zone, false);
}

// US-FW-016 CA-9 réécrit, choix d'Olivier du 2026-12-19 : à la phase éteinte, la zone choisie est une carte blanche SANS cadre ni étiquette, comme si rien n'était choisi.
TEST(ZoneStyleTest, TheChoiceInTheOffPhaseIsAPlainCardWithoutTheMark)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlainCard(ZoneStyle::For(zone, Vote(zone), false, BlinkPhase::Off), zone, false);
}

// US-FW-011 CA-10 (état allumé) : la phase allumée est celle de l'écran statique.
TEST(ZoneStyleTest, TheLitPhaseIsTheStaticScreen)
{
    const ZoneStyle lit = ZoneStyle::For(1, Vote(1), false, BlinkPhase::Lit);
    const ZoneStyle fixed = ZoneStyle::For(1, Vote(1));

    EXPECT_EQ(lit.card, fixed.card);
    EXPECT_EQ(lit.choiceMark.has_value(), fixed.choiceMark.has_value());
}

// US-FW-013 CA-2 (décision #128 Q6) : la bonne réponse est en or plein, texte en encre ; la pastille s'inverse comme la maquette (`.card.hit .badge` : fond encre, lettre or), quelle que soit la lettre.
TEST(ZoneStyleTest, TheCorrectAnswerIsAGoldCardWithAnInkBadgeAndAGoldLetter)
{
    for (size_t zone = 0; zone < 4; ++zone)
    {
        const ZoneStyle style = ZoneStyle::For(zone, Result(zone, NoZone));

        EXPECT_EQ(style.card, Palette::Gold);
        EXPECT_EQ(style.text, Palette::Ink);
        EXPECT_EQ(style.badge, Palette::Ink);
        EXPECT_EQ(style.badgeText, Palette::Gold);
        EXPECT_FALSE(style.choiceMark.has_value());
    }
}

// Décision #129 S4 : au résultat, les autres zones sont estompées à 40 %, pastille comprise (la pastille s'estompe avec sa carte : toute la carte est à 0,4 sur la maquette, `.card.dim`).
TEST(ZoneStyleTest, TheOtherZonesAreDimmedWithTheirBadgeWhenTheCorrectAnswerIsInEvidence)
{
    for (const size_t zone : {0u, 2u, 3u})
        ExpectPlainCard(ZoneStyle::For(zone, Result(1, NoZone)), zone, true);
}

// US-FW-013 CA-4 réécrit : la zone du joueur, quand il s'est trompé, garde sa carte, son texte et sa pastille, non estompés, et porte le cadre et l'étiquette de sa couleur.
TEST(ZoneStyleTest, TheZoneOfAWrongAnswerIsAnUndimmedWhiteCardWithTheMarkOfThePlayer)
{
    const ZoneStyle style = ZoneStyle::For(2, Result(1, 2));

    EXPECT_EQ(style.card, Palette::White);
    EXPECT_EQ(style.text, Palette::Ink);
    EXPECT_EQ(style.badge, Palette::LetterC);
    ASSERT_TRUE(style.choiceMark.has_value());
    EXPECT_EQ(style.choiceMark->color, PlayerColor);
}

// US-FW-013 CA-4 réécrit : le joueur a juste, la carte or porte aussi le cadre et l'étiquette de sa couleur.
TEST(ZoneStyleTest, TheCorrectAnswerOfThePlayerIsAGoldCardWithTheMarkOfThePlayer)
{
    const ZoneStyle style = ZoneStyle::For(1, Result(1, 1));

    EXPECT_EQ(style.card, Palette::Gold);
    EXPECT_EQ(style.badge, Palette::Ink);
    ASSERT_TRUE(style.choiceMark.has_value());
    EXPECT_EQ(style.choiceMark->color, PlayerColor);
}

// US-FW-016 CA-9 : au résultat, seule la bonne réponse clignote ; éteinte, sa carte est blanche vive. Si c'est aussi la zone du joueur, son cadre et son étiquette restent fixes.
TEST(ZoneStyleTest, TheOffPhaseOfTheCorrectAnswerIsAPlainCardThatKeepsTheMarkOfThePlayerWhenItIsHis)
{
    ExpectPlainCard(ZoneStyle::For(1, Result(1, NoZone), false, BlinkPhase::Off), 1, false);
    EXPECT_FALSE(ZoneStyle::For(1, Result(1, NoZone), false, BlinkPhase::Off).choiceMark.has_value());
    const ZoneStyle right = ZoneStyle::For(1, Result(1, 1), false, BlinkPhase::Off);
    EXPECT_EQ(right.card, Palette::White);
    EXPECT_TRUE(right.choiceMark.has_value());
}

// La phase éteinte ne change que la zone qui clignote : les autres restent estompées, la zone du joueur garde son cadre et son étiquette.
TEST(ZoneStyleTest, TheOffPhaseLeavesTheOtherZonesDimmedAndTheMarkOfThePlayer)
{
    EXPECT_EQ(ZoneStyle::For(0, Result(1, NoZone), false, BlinkPhase::Off).card, Palette::DimmedIf(Palette::White, true));
    EXPECT_TRUE(ZoneStyle::For(2, Result(1, 2), false, BlinkPhase::Off).choiceMark.has_value());
}

// Sans réponse du joueur (qcm-08) : aucune zone n'est marquée, seule la bonne réponse est en or.
TEST(ZoneStyleTest, WithoutAnswerOfThePlayerNoZoneCarriesTheMark)
{
    for (size_t zone = 0; zone < 4; ++zone)
        EXPECT_FALSE(ZoneStyle::For(zone, Result(1, NoZone)).choiceMark.has_value());
}

// Charte § 3 : l'encre de l'étiquette est celle qui contraste le plus ; le style la porte telle que la marque la donne (blanc sur la couleur 10).
TEST(ZoneStyleTest, TheInkOfTheTagIsTheOneOfTheMarkOfThePlayer)
{
    const ZoneMarks tenth{2, true, NoZone, ChoiceMark::For(Palette::PlayerColors[9])};

    EXPECT_EQ(ZoneStyle::For(2, tenth).choiceMark->ink, Palette::White);
}

// US-FW-015 CA-11 : à la coupure, tout est estompé à 40 % (le blanc devient `#977ee5`), pastilles comprises ; la marque du choix n'est pas redessinée.
TEST(ZoneStyleTest, OnTheConnectionLostScreenEveryCardAndItsBadgeIsDimmed)
{
    for (size_t zone = 0; zone < 4; ++zone)
        ExpectPlainCard(ZoneStyle::For(zone, NothingMarked, true), zone, true);
    EXPECT_EQ(ZoneStyle::For(0, NothingMarked, true).card, 0x977EE5u);
}

// La coupure ne retient qu'une zone et la peint en or estompé, que ce soit le choix d'un vote ou la bonne réponse (dette : `DimmedScreen` ne dit pas laquelle).
TEST(ZoneStyleTest, OnTheConnectionLostScreenTheZoneInEvidenceIsDimmedGoldWithDimmedInkAndABadgeToMatch)
{
    const ZoneStyle style = ZoneStyle::For(3, Result(3, NoZone), true);

    EXPECT_EQ(style.card, Palette::Dimmed(Palette::Gold));
    EXPECT_EQ(style.text, Palette::Dimmed(Palette::Ink));
    EXPECT_EQ(style.badge, Palette::Dimmed(Palette::Ink));
    EXPECT_EQ(style.badgeText, Palette::Dimmed(Palette::Gold));
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheOtherZonesStayDimmedOnceNotTwice)
{
    ExpectPlainCard(ZoneStyle::For(0, Result(3, NoZone), true), 0, true);
}

TEST(ZoneStyleTest, OnTheConnectionLostScreenTheMarkIsNotDrawn)
{
    EXPECT_FALSE(ZoneStyle::For(2, Result(1, 2), true).choiceMark.has_value());
}

// Né vert (contrat, US-FW-015 CA-11, décision #129 S2) : même sans zone en évidence, l'écran de coupure ne redessine pas la marque. Muté : la clause `!dimmedScreen` de la marque retirée.
TEST(ZoneStyleTest, OnTheConnectionLostScreenTheMarkIsNotDrawnEvenWithNoZoneInEvidence)
{
    EXPECT_FALSE(ZoneStyle::For(2, Result(NoZone, 2), true).choiceMark.has_value());
    EXPECT_TRUE(ZoneStyle::For(2, Result(NoZone, 2), false).choiceMark.has_value());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
