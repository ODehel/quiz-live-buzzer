#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "../mocks/ScreenMocks.h"
#include "ScreenPresenter.h"
#include "TappableZonesScreen.h"
#include "TouchZoneReader.h"

using ::testing::NiceMock;

class TappableZonesScreenTest : public ::testing::Test
{
protected:
    NiceMock<MockScreen> inner;
    TappableZonesScreen screen{inner, 800, 480};
    TouchZoneReader reader{screen.Zones()};

    ButtonInput TouchedAt(int x, int y)
    {
        return reader.DeduceButton({x, y});
    }

    void ShowTheFourZones()
    {
        screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}});
    }
};

TEST_F(TappableZonesScreenTest, DisplayForwardsATextScreenToTheScreen)
{
    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{TextScreen{"Connecté"}}));

    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});
}

TEST_F(TappableZonesScreenTest, DisplayForwardsTheTopBarToTheScreen)
{
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), ScreenModel{TextScreen{"Connecté"}}));

    screen.Display(TopBar::ForPlayer("Camille"), TextScreen{"Connecté"});
}

TEST_F(TappableZonesScreenTest, DisplayForwardsTheTopBarWithAZonesScreenToTheScreen)
{
    const ScreenModel zones = ZonesScreen{{"un", "deux"}};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), zones));

    screen.Display(TopBar::ForPlayer("Camille"), zones);
}

TEST_F(TappableZonesScreenTest, DisplayForwardsAZonesScreenToTheScreen)
{
    const ScreenModel zones = ZonesScreen{{"un", "deux"}};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), zones));

    screen.Display(TopBar::ForPlayer(""), zones);
}

TEST_F(TappableZonesScreenTest, DisplayForwardsAnMcqResultScreenToTheScreen)
{
    const ScreenModel result = MarkedZonesScreen{"Bonne réponse : C · Votre réponse : A", {"un", "deux", "trois", "quatre"}, 2, 0, "Bonne réponse : C\nVotre réponse : A"};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), result));

    screen.Display(TopBar::ForPlayer(""), result);
}

TEST_F(TappableZonesScreenTest, DisplayForwardsAMarkedZonesScreenToTheScreen)
{
    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"", {}, 1}}));

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 1});
}

TEST_F(TappableZonesScreenTest, NoZoneIsTouchableBeforeAnyZoneIsShown)
{
    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, EachQuarterIsTouchableOnceTheFourZonesAreShown)
{
    ShowTheFourZones();

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::A);
    EXPECT_EQ(TouchedAt(600, 150), ButtonInput::B);
    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::C);
    EXPECT_EQ(TouchedAt(600, 400), ButtonInput::D);
}

TEST_F(TappableZonesScreenTest, OnlyTheShownZonesAreTouchable)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux"}});

    EXPECT_EQ(TouchedAt(600, 150), ButtonInput::B);
    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, ShowingZonesAgainReplacesThePreviousOnes)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux"}});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::A);
    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, NoMoreThanFourZonesAreTouchable)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{{"un", "deux", "trois", "quatre", "cinq"}});

    EXPECT_EQ(TouchedAt(100, 500), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, ATextScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), TextScreen{"12 s"});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

// US-FW-011 CA-9, US-FW-012 CA-12 : « Trop tard » désactive les zones tactiles.
TEST_F(TappableZonesScreenTest, TheTimeUpScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), TimeUpScreen{"Question 3"});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, TheQuestionTitleScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), QuestionTitleScreen{"Question 3", "Capitales"});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, TheWaitForTheGameMasterScreenOfAnAuthSuccessDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer("Camille"), ScreenPresenter{}.ScreenFor(HubMessage{"auth_success"}, ScreenContext{false, false, std::nullopt, "", ""}));

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, TheWaitForAQuestionScreenOfAGameResumedDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer("Camille"), ScreenPresenter{}.ScreenFor(HubMessage{"game_resumed"}, ScreenContext{false, false, std::nullopt, "", ""}));

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

// Né vert (contrat) : le modèle `WaitingScreen` lui-même, hors présenteur, désactive les zones (US-FW-010 CA-4, US-FW-019 CA-1).
TEST_F(TappableZonesScreenTest, AWaitingScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer("Camille"), WaitingScreen{"Titre", "Sous-titre", WaitingSymbol::Kind::Clock});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

// Le podium n'a aucune zone tactile (US-FW-018 CA-5) : les quatre zones d'une question qui le précède sont désactivées, partout sur la dalle.
TEST_F(TappableZonesScreenTest, AGameCompletedPodiumDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel podium = ScreenPresenter{}.ScreenFor(HubMessage{"game_completed"}.WithRanking({{1, "Camille", 195, 42000}, {2, "Louis", 120, 51000}}), ScreenContext{true, false, std::nullopt, "", ""});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), podium));
    screen.Display(TopBar::ForPlayer("Camille"), podium);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

// D5 n'a aucune zone tactile (US-FW-019 CA-6) : les quatre zones d'une question qui le précède sont désactivées, partout sur la dalle. Né vert (le repli générique).
TEST_F(TappableZonesScreenTest, AGameIntroDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel gameIntro = GameIntroScreen{"Culture générale saison 1", "12 questions"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), gameIntro));
    screen.Display(TopBar::ForPlayer("Camille"), gameIntro);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

// Le classement intermédiaire n'a aucune zone tactile (US-FW-017 CA-2) : les quatre zones d'une question qui le précède sont désactivées, partout sur la dalle. Né vert (le repli générique).
TEST_F(TappableZonesScreenTest, AnIntermediateRankingDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel ranking = RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}, RankingRow{5, "Emma", 10}};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), ranking));
    screen.Display(TopBar::ForPlayer("Camille"), ranking);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, AnOutOfGameScreenDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel outOfGame = OutOfGameScreen{"Hors jeu", "cause", "sortie"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), outOfGame));
    screen.Display(TopBar::ForPlayer("Camille"), outOfGame);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, ALoginRefusedScreenDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel loginRefused = LoginRefusedScreen{"Connexion refusée", "cause", "sortie"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), loginRefused));
    screen.Display(TopBar::ForPlayer("Camille"), loginRefused);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

// Né vert (contrat, US-FW-012 CA-14) : l'écran d'ouverture d'une question de rapidité n'a aucune zone tactile, un appui sur la dalle n'est pas un appui A à D.
TEST_F(TappableZonesScreenTest, AnOpeningScreenDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel opening = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), opening));
    screen.Display(TopBar::ForPlayer("Camille"), opening);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

// Né vert (contrat, US-FW-012 CA-14) : « Buzz envoyé » n'a aucune zone tactile non plus, le disque n'est pas un bouton.
TEST_F(TappableZonesScreenTest, ABuzzSentScreenDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel buzzSent = BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), buzzSent));
    screen.Display(TopBar::ForPlayer("Camille"), buzzSent);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

// Nés verts (contrat, US-FW-012 CA-14) : le bandeau d'état (« À toi ! », « X a buzzé ») n'a aucune zone tactile non plus.
TEST_F(TappableZonesScreenTest, AStatusBannerDeactivatesTheZonesAndForwardsItsTopBar)
{
    ShowTheFourZones();
    const ScreenModel yourTurn = StatusBannerScreen{"", "À toi !", "Quel est le plus long fleuve de France ?", "Réponds à voix haute"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), yourTurn));
    screen.Display(TopBar::ForPlayer("Camille"), yourTurn);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, TheBannerOfWhoBuzzedDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), StatusBannerScreen{"Julien", " a buzzé", "", ""});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(700, 400), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, AMarkedZonesScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 1});

    EXPECT_EQ(TouchedAt(600, 150), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, AnMcqResultScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : C · Votre réponse : A", {"un", "deux", "trois", "quatre"}, 2, 0, "Bonne réponse : C\nVotre réponse : A"});

    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
}

// Né vert (contrat, US-FW-013 CA-11, CA-12) : le résultat d'une question de rapidité n'a aucune zone tactile (ni bouton rouge, ni chrono).
TEST_F(TappableZonesScreenTest, ASpeedResultScreenDeactivatesTheZones)
{
    ShowTheFourZones();

    screen.Display(TopBar::ForPlayer(""), SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "Paris"});

    EXPECT_EQ(TouchedAt(100, 400), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(600, 150), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, AnUnchangedScreenTouchesNeitherTheScreenNorTheZones)
{
    ShowTheFourZones();
    EXPECT_CALL(inner, Display(testing::_, testing::_)).Times(0);

    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::A);
}


TEST_F(TappableZonesScreenTest, AConnectionLostScreenCarryingTheQuestionDeactivatesTheZonesAndForwardsItself)
{
    ShowTheFourZones();
    ConnectionLostScreen lost{"Connexion perdue", "Tentative 1/3", 1, 3};
    lost.dimmed.zoneTexts = {"un", "deux", "trois", "quatre"};
    const ScreenModel connectionLost = lost;
    const TopBar cutTopBar = TopBar::ForPlayer("Camille").WithLinkCut();
    EXPECT_CALL(inner, Display(cutTopBar, connectionLost)).Times(1);

    screen.Display(cutTopBar, connectionLost);

    EXPECT_EQ(TouchedAt(100, 150), ButtonInput::Unknown);
}

// Sous le bandeau du haut (60 px) et l'en-tête (60 px), les zones se découpent dans la dalle moins 120 px, comme leur dessin (US-FW-011 CA-4) :
// 800 × 360 px, soit 400 × 180 px par zone. Ni le bandeau ni l'en-tête ne sont tactiles.
// `TouchZoneReader` exclut les bords droit et bas : la ligne commune de deux zones voisines appartient à la seconde (x = 400 à B, y = 300 à C).
TEST_F(TappableZonesScreenTest, NoPointOfAVisibleTopBarIsTouchable)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}});

    EXPECT_EQ(TouchedAt(100, 0), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(100, 59), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(600, 59), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, NoPointOfTheHeaderUnderAVisibleTopBarIsTouchable)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}, "Question 3"});

    EXPECT_EQ(TouchedAt(100, 60), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(100, 100), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(600, 100), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(600, 119), ButtonInput::Unknown);
}

TEST_F(TappableZonesScreenTest, TheZonesStartRightUnderTheHeaderOfAVisibleTopBar)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}});

    EXPECT_EQ(TouchedAt(0, 120), ButtonInput::A);
    EXPECT_EQ(TouchedAt(799, 120), ButtonInput::B);
}

TEST_F(TappableZonesScreenTest, TheZonesShareTheHeightUnderTheHeaderInTwoRowsOf180Pixels)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}});

    EXPECT_EQ(TouchedAt(100, 299), ButtonInput::A);
    EXPECT_EQ(TouchedAt(600, 299), ButtonInput::B);
    EXPECT_EQ(TouchedAt(100, 301), ButtonInput::C);
    EXPECT_EQ(TouchedAt(600, 301), ButtonInput::D);
    EXPECT_EQ(TouchedAt(100, 479), ButtonInput::C);
}

TEST_F(TappableZonesScreenTest, TheZonesShareTheWidthUnderTheHeaderInTwoColumnsOf400Pixels)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}});

    EXPECT_EQ(TouchedAt(399, 150), ButtonInput::A);
    EXPECT_EQ(TouchedAt(401, 150), ButtonInput::B);
}

TEST_F(TappableZonesScreenTest, TheJunctionLinesBelongToTheZoneOnTheRightAndToTheOneBelow)
{
    screen.Display(TopBar::ForPlayer("Camille"), ZonesScreen{{"un", "deux", "trois", "quatre"}});

    EXPECT_EQ(TouchedAt(400, 150), ButtonInput::B);
    EXPECT_EQ(TouchedAt(400, 450), ButtonInput::D);
    EXPECT_EQ(TouchedAt(100, 300), ButtonInput::C);
    EXPECT_EQ(TouchedAt(600, 300), ButtonInput::D);
}

TEST_F(TappableZonesScreenTest, ACutLinkTopBarCoversTheSameHeightAsALinkedOne)
{
    screen.Display(TopBar::ForPlayer("Camille").WithLinkCut(), ZonesScreen{{"un", "deux", "trois", "quatre"}});

    EXPECT_EQ(TouchedAt(100, 119), ButtonInput::Unknown);
    EXPECT_EQ(TouchedAt(100, 120), ButtonInput::A);
}

// US-FW-016 CA-8 : le redessin de la zone en évidence passe la couture tel quel.
TEST_F(TappableZonesScreenTest, ForwardsTheRedrawOfTheZoneInEvidence)
{
    const MarkedZonesScreen shown{"Bonne réponse : B", {"un", "deux", "trois", "quatre"}, 1};
    EXPECT_CALL(inner, RedrawHighlightedZone(shown, BlinkPhase::Off)).Times(1);

    screen.RedrawHighlightedZone(shown, BlinkPhase::Off);
}

// US-FW-016 CA-4 : le clignotement est visuel seulement ; une zone en évidence est inactive aux deux phases, même redessinée sur les propositions encore actives.
TEST_F(TappableZonesScreenTest, TheRedrawOfTheZoneInEvidenceLeavesTheTouchZonesAsTheyAre)
{
    ShowTheFourZones();

    screen.RedrawHighlightedZone(MarkedZonesScreen{"Bonne réponse : B", {"un", "deux", "trois", "quatre"}, 1}, BlinkPhase::Off);

    EXPECT_EQ(4u, screen.Zones().size());
}

// US-FW-016 CA-8 : le redessin d'un bandeau (« À toi ! », « Validé ») passe la couture tel quel et laisse les zones tactiles comme elles sont.
TEST_F(TappableZonesScreenTest, ForwardsTheRedrawOfABanner)
{
    const StatusBannerScreen yourTurn{"", "À toi !", "Question", "Réponds à voix haute"};
    const SpeedResultScreen validated{"Validé · +10 pts", "Bonne réponse", "Paris", SpeedVerdict::Validated};
    ShowTheFourZones();
    EXPECT_CALL(inner, RedrawBanner(yourTurn, BlinkPhase::Off)).Times(1);
    EXPECT_CALL(inner, RedrawBanner(validated, BlinkPhase::Lit)).Times(1);

    screen.RedrawBanner(yourTurn, BlinkPhase::Off);
    screen.RedrawBanner(validated, BlinkPhase::Lit);

    EXPECT_EQ(4u, screen.Zones().size());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
