#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "../mocks/ScreenMocks.h"
#include "RetainingScreen.h"

using ::testing::_;
using ::testing::An;
using ::testing::NiceMock;

namespace
{
const std::vector<std::string> FourZones{"un", "deux", "trois", "quatre"};
const TopBar CutTopBar = TopBar::ForPlayer("Camille").WithLinkCut();

ConnectionLostScreen LostScreen(int attempt)
{
    return ConnectionLostScreen{"Connexion perdue", "Tentative " + std::to_string(attempt) + "/3", attempt, 3};
}

ConnectionLostScreen LostScreenDimming(int attempt, DimmedScreen dimmed, bool bannerOnly = false)
{
    ConnectionLostScreen screen = LostScreen(attempt);
    screen.dimmed = dimmed;
    screen.bannerOnly = bannerOnly;
    return screen;
}
} // namespace

class RetainingScreenTest : public ::testing::Test
{
protected:
    NiceMock<MockScreen> inner;
    NiceMock<MockRegionRedrawer> redrawer;
    RetainingScreen screen{inner, redrawer};
};

TEST_F(RetainingScreenTest, ForwardsAScreenWithItsTopBarAsItIs)
{
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), ScreenModel{TextScreen{"Connecté"}})).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), TextScreen{"Connecté"});
}

TEST_F(RetainingScreenTest, ForwardsTheOutOfGameScreenAsItIs)
{
    const ScreenModel outOfGame = OutOfGameScreen{"Hors jeu", "cause", "sortie"};
    EXPECT_CALL(inner, Display(CutTopBar, outOfGame)).Times(1);

    screen.Display(CutTopBar, outOfGame);
}

TEST_F(RetainingScreenTest, ForwardsTheLoginRefusedScreenAsItIs)
{
    const ScreenModel loginRefused = LoginRefusedScreen{"Connexion refusée", "cause", "sortie"};
    EXPECT_CALL(inner, Display(CutTopBar, loginRefused)).Times(1);

    screen.Display(CutTopBar, loginRefused);
}

TEST_F(RetainingScreenTest, ForwardsThePairingScreenAsItIs)
{
    const ScreenModel pairing = PairingScreen{"Appairage", "BuzzOLive-7A3F", "Dans Buzz’O’Live sur le PC : Buzzers > Ajouter"};
    EXPECT_CALL(inner, Display(CutTopBar, pairing)).Times(1);

    screen.Display(CutTopBar, pairing);
}

TEST_F(RetainingScreenTest, ForwardsTheConfigurationScreenAsItIs)
{
    const ScreenModel configuration = ConfigurationScreen{"Configuration", "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;"};
    EXPECT_CALL(inner, Display(CutTopBar, configuration)).Times(1);

    screen.Display(CutTopBar, configuration);
}

TEST_F(RetainingScreenTest, AnUnchangedScreenIsNotForwarded)
{
    EXPECT_CALL(inner, Display(_, _)).Times(0);

    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheLastTextScreen)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedScreen{"Connecté", {}, std::nullopt})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// Choix de réalisation (décision #131) : la coupure atténue l'écran du titre comme avant la pastille, en texte plein écran « Question N : titre » ; US-FW-015 CA-2 ne dit rien de la pastille.
TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheQuestionTitleAsOneFullScreenText)
{
    screen.Display(TopBar::ForPlayer(""), QuestionTitleScreen{"Question 3", "Capitales"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedScreen{"Question 3 : Capitales", {}, std::nullopt})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// US-FW-015 CA-2 (amendé, décision #135) : à la coupure, D3 et D4 gardent l'anneau or, son symbole, le titre et le sous-titre, estompés ; le modèle retient l'écran d'attente tel quel, sans texte plein écran.
namespace
{
DimmedScreen DimmedWaiting(const WaitingScreen &waiting)
{
    DimmedScreen dimmed;
    dimmed.waiting = waiting;
    return dimmed;
}
} // namespace

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheRingTheClockTheTitleAndTheSubtitleOfTheAuthSuccessWaitingScreen)
{
    const WaitingScreen waiting{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
    screen.Display(TopBar::ForPlayer("Camille"), waiting);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedWaiting(waiting))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheRingThePlayTriangleTheTitleAndTheSubtitleOfTheResumedGameWaitingScreen)
{
    const WaitingScreen waiting{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play};
    screen.Display(TopBar::ForPlayer("Camille"), waiting);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedWaiting(waiting))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheWaitingScreenReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    const WaitingScreen waiting{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer("Camille"), waiting);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedWaiting(waiting))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// US-FW-015 CA-2 (huitième contenu de `DimmedScreen`, US-FW-019 CA-5) : à la coupure, D5 garde le nom du quiz et « N questions », estompés, à leur place de l'écran vivant ; le modèle retient D5 tel quel.
namespace
{
DimmedScreen DimmedGameIntro(const GameIntroScreen &gameIntro)
{
    DimmedScreen dimmed;
    dimmed.gameIntro = gameIntro;
    return dimmed;
}
} // namespace

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheQuizNameAndTheQuestionCountOfTheGameIntro)
{
    const GameIntroScreen gameIntro{"Culture générale saison 1", "12 questions"};
    screen.Display(TopBar::ForPlayer("Camille"), gameIntro);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedGameIntro(gameIntro))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheGameIntroReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    const GameIntroScreen gameIntro{"Quiz", "10 questions"};
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer("Camille"), gameIntro);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedGameIntro(gameIntro))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// US-FW-015 CA-2 (neuvième contenu de `DimmedScreen`, US-FW-017 CA-10) : à la coupure, le classement garde ses lignes et celle du buzzer, estompées, à leur place de l'écran vivant ; le modèle retient le classement tel quel.
namespace
{
DimmedScreen DimmedRanking(const RankingScreen &ranking)
{
    DimmedScreen dimmed;
    dimmed.ranking = ranking;
    return dimmed;
}
} // namespace

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheRowsOfTheIntermediateRankingTheRowOfTheBuzzerIncluded)
{
    const RankingScreen ranking{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}, RankingRow{5, "Emma", 10}};
    screen.Display(TopBar::ForPlayer("Emma"), ranking);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedRanking(ranking))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheIntermediateRankingReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    const RankingScreen ranking{"Classement provisoire", {{1, "Alice", 50}}};
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer("Camille"), ranking);

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedRanking(ranking))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheNextScreenReplacesTheIntermediateRankingToDim)
{
    screen.Display(TopBar::ForPlayer("Camille"), RankingScreen{"Classement provisoire", {{1, "Alice", 50}}});
    screen.Display(TopBar::ForPlayer("Camille"), GameIntroScreen{"Quiz", "10 questions"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedGameIntro(GameIntroScreen{"Quiz", "10 questions"}))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, ForwardsTheIntermediateRankingWithItsTopBarAsItIs)
{
    const ScreenModel ranking = RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}}, RankingRow{5, "Emma", 10}};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), ranking)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), ranking);
    EXPECT_EQ(ranking, screen.LastScreen());
}

TEST_F(RetainingScreenTest, ForwardsTheWaitingScreenWithItsTopBarAsItIs)
{
    const ScreenModel waiting = WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), waiting)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), waiting);
}

// Né vert (contrat) : D5 part tel quel, avec son bandeau du haut.
TEST_F(RetainingScreenTest, ForwardsTheGameIntroWithItsTopBarAsItIs)
{
    const ScreenModel gameIntro = GameIntroScreen{"Quiz", "10 questions"};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), gameIntro)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), gameIntro);
}

TEST_F(RetainingScreenTest, TheQuestionTitleScreenIsForwardedAsItIs)
{
    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{QuestionTitleScreen{"Question 3", "Capitales"}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), QuestionTitleScreen{"Question 3", "Capitales"});
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheLastScreenWhoeverProducedIt)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 3});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"", FourZones, 3})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// US-FW-015 CA-2, décision #118 (Q2) : sous la coupure, « Buzz envoyé » n'atténue rien (ni en-tête, ni disque, ni libellé : le bouton est inactif), pas même le titre de l'écran d'ouverture d'avant.
TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsNothingOfTheBuzzSentScreen)
{
    screen.Display(TopBar::ForPlayer(""), SpeedOpeningScreen{"Question 3", "Quel fleuve ?", "Appuie sur le bouton rouge"});
    screen.Display(TopBar::ForPlayer(""), BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// Né vert (contrat) : l'écran « Buzz envoyé » et son bandeau du haut sont transmis tels quels.
TEST_F(RetainingScreenTest, ForwardsTheBuzzSentScreenWithItsTopBarAsItIs)
{
    const ScreenModel buzzSent = BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), buzzSent)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), buzzSent);
}

// Le résultat d'une question de rapidité (US-FW-013 CA-7 à CA-11) : transmis tel quel, avec son bandeau du haut.
TEST_F(RetainingScreenTest, ForwardsTheSpeedResultScreenWithItsTopBarAsItIs)
{
    const ScreenModel speedResult = SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "Paris"};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), speedResult)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), speedResult);
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheQuestionZones)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(2, DimmedScreen{"", FourZones, std::nullopt})})).Times(1);

    screen.Display(CutTopBar, LostScreen(2));
}

TEST_F(RetainingScreenTest, AnUnchangedScreenDoesNotReplaceTheRetainedScreen)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});
    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"Connecté", {}, std::nullopt})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, ThereIsNothingToDimBeforeAnyScreen)
{
    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedScreen{})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// La coupure atténue le podium (US-FW-018 CA-7, US-FW-015 CA-11) : ses lignes, sans l'en-tête que le bandeau rouge remplace.
TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsThePodiumWithoutItsTitle)
{
    screen.Display(TopBar::ForPlayer("Camille"), PodiumScreen{"Classement final", {{1, "Camille", 195}, {2, "Louis", 120}}});
    DimmedScreen dimmed;
    dimmed.podium = {{1, "Camille", 195}, {2, "Louis", 120}};

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, dimmed)})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// Le podium est retenu comme tout écran (US-FW-018 CA-7, US-FW-015 CA-2) : transmis tel quel avec son bandeau du haut, et c'est le dernier écran affiché.
TEST_F(RetainingScreenTest, ForwardsThePodiumAsItIsAndRetainsItAsTheLastScreen)
{
    const LastScreenReader &reader = screen;
    const ScreenModel podium = PodiumScreen{"Classement final", {{1, "Camille", 195}}};
    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), podium)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), podium);

    EXPECT_EQ(reader.LastScreen(), podium);
}

// Tout message qui produit un écran remplace le podium (US-FW-018 CA-7) : ce qui est atténué ensuite n'est plus le podium.
TEST_F(RetainingScreenTest, ATextScreenAfterThePodiumReplacesItInTheConnectionLostScreen)
{
    screen.Display(TopBar::ForPlayer(""), PodiumScreen{"Classement final", {{1, "Camille", 195}}});
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"Connecté", {}, std::nullopt})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, AnAcknowledgmentIsDimmedAsTheZonesWithTheChosenZoneHighlighted)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 2});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"", FourZones, 2})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, AMarkedZonesScreenIsForwardedWithTheLastZonesAndTheirHeader)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Question 3", FourZones, 2}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 2});
}

TEST_F(RetainingScreenTest, AMarkedZonesScreenIsForwardedWithTheHeaderOfTheLastZonesNotOfTheQuestionBefore)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 4"});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Question 4", FourZones, 1}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 1});
}

TEST_F(RetainingScreenTest, AnAcknowledgmentIsForwardedWithTheLastZonesAndTheChosenZone)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 0});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", FourZones, 0}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
}

// US-FW-011 CA-10 à CA-12 : la zone choisie par un appui est le CHOIX du joueur, pas la bonne réponse ; l'accusé le garde, avec la zone.
TEST_F(RetainingScreenTest, AnAcknowledgmentKeepsThatTheChosenZoneIsTheChoiceOfThePlayer)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 0, std::nullopt, "", true});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", FourZones, 0, std::nullopt, "", true, std::nullopt, std::nullopt, MarkedZonesRedraw::MarkAndHeader}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
}

// US-FW-013 CA-2 : au résultat, la zone en évidence est la bonne réponse : le choix du vote d'avant n'en fait pas un choix.
TEST_F(RetainingScreenTest, AnMcqResultAfterAVoteHighlightsTheCorrectAnswerAndNotTheChoice)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 0, std::nullopt, "", true});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Bonne réponse : B", FourZones, 1, 0, "Bonne réponse : B", false}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B", {}, 1, 0, "Bonne réponse : B"});
}

// US-FW-009 CA-9 : `RegionRedrawer` ne reçoit pas le bandeau du haut ; la couleur du joueur lui vient du modèle, remplie ici depuis le bandeau. Le compte `quiz_buzzer_03` donne la couleur 3.
TEST_F(RetainingScreenTest, AMarkedZonesScreenIsForwardedWithTheColourOfThePlayerOfTheTopBar)
{
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_03");
    screen.Display(topBar, ZonesScreen{FourZones, "Question 3"});

    EXPECT_CALL(inner, Display(topBar, ScreenModel{MarkedZonesScreen{"Question 3", FourZones, 2, std::nullopt, "", false, Palette::PlayerColors[2]}})).Times(1);

    screen.Display(topBar, MarkedZonesScreen{"", {}, 2});
}

// Un compte hors de `quiz_buzzer_01` à `10` n'a pas de couleur : le modèle n'en porte pas (la marque est alors blanche, `ChoiceMark`).
TEST_F(RetainingScreenTest, AMarkedZonesScreenOfAnAccountWithoutColourCarriesNone)
{
    const TopBar topBar = TopBar::ForAccount("Léa");
    screen.Display(topBar, ZonesScreen{FourZones, "Question 3"});

    EXPECT_CALL(inner, Display(topBar, ScreenModel{MarkedZonesScreen{"Question 3", FourZones, 2}})).Times(1);

    screen.Display(topBar, MarkedZonesScreen{"", {}, 2});
}

TEST_F(RetainingScreenTest, AnAcknowledgmentWithoutAChosenZoneIsForwardedWithoutOne)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", FourZones, std::nullopt, std::nullopt, "", false, std::nullopt, std::nullopt, MarkedZonesRedraw::MarkAndHeader}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
}

TEST_F(RetainingScreenTest, NewZonesForgetTheChosenZoneOfTheQuestionBefore)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 0});
    const std::vector<std::string> nextZones{"x", "y", "z", "w"};
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{nextZones});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", nextZones, std::nullopt, std::nullopt, "", false, std::nullopt, std::nullopt, MarkedZonesRedraw::MarkAndHeader}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
}

TEST_F(RetainingScreenTest, TheTimeUpScreenBetweenTheZonesAndTheResultDoesNotForgetTheZones)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), TimeUpScreen{"Question 3"});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Bonne réponse : D", FourZones, 3, std::nullopt, "Bonne réponse : D"}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : D", {}, 3, std::nullopt, "Bonne réponse : D"});
}

// Le résultat MCQ (US-FW-013 CA-2 à CA-5) : l'en-tête est le sien, les zones sont les dernières propositions rendues, la bonne réponse et la zone du joueur viennent du producteur.
TEST_F(RetainingScreenTest, AnMcqResultIsForwardedWithTheLastZonesUnderItsOwnHeaderWithThePlayerZone)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Bonne réponse : B · Votre réponse : C", FourZones, 1, 2, "Bonne réponse : B\nVotre réponse : C"}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B · Votre réponse : C", {}, 1, 2, "Bonne réponse : B\nVotre réponse : C"});
}

// US-FW-013 CA-6 : sans propositions retenues, le résultat MCQ n'affiche aucune zone : son texte en deux lignes, plein écran.
TEST_F(RetainingScreenTest, AnMcqResultWithoutRetainedZonesIsForwardedAsItsFullScreenText)
{
    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{TextScreen{"Bonne réponse : B\nVotre réponse : C"}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B · Votre réponse : C", {}, 1, 2, "Bonne réponse : B\nVotre réponse : C"});
}

// Le repli est un écran de texte comme un autre : à la coupure, c'est ce texte qui est atténué (US-FW-015 CA-2).
TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheFullScreenTextOfAnMcqResultWithoutRetainedZones)
{
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B · Votre réponse : C", {}, 1, 2, "Bonne réponse : B\nVotre réponse : C"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"Bonne réponse : B\nVotre réponse : C", {}, std::nullopt})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// US-FW-013 CA-6 : une fois effacées (`auth_success`, `question_open`), les propositions ne reviennent jamais sous un résultat : celui-ci n'a plus de zones et prend le repli plein écran.
TEST_F(RetainingScreenTest, AnMcqResultAfterTheRetainedZonesWereErasedIsForwardedAsItsFullScreenText)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.EraseRetainedZones();

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{TextScreen{"Bonne réponse : B\nVotre réponse : C"}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B · Votre réponse : C", {}, 1, 2, "Bonne réponse : B\nVotre réponse : C"});
}

// La zone choisie est celle des propositions effacées : un accusé reçu ensuite ne la remet pas en évidence.
TEST_F(RetainingScreenTest, AnAcknowledgmentAfterTheRetainedZonesWereErasedHasNeitherZonesNorHighlightedZone)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 2});
    screen.EraseRetainedZones();

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", {}, std::nullopt}})).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
}

// Né vert (contrat, US-FW-015 CA-2, décision #118) : à la coupure, un résultat MCQ est atténué comme les quatre zones et la zone de la bonne réponse en évidence, sans le cadre rouge de la zone du joueur
// (`DimmedScreen` ne le porte pas) et sans le texte d'en-tête.
TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsAnMcqResultAsTheZonesWithTheRightAnswerHighlightedWithoutTheRedFrame)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B · Votre réponse : C", {}, 1, 2, "Bonne réponse : B\nVotre réponse : C"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"", FourZones, 1})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheNextConnectionLostScreenOnlyRepaintsTheBannerAndKeepsTheDimmedScreenOfBeforeTheLoss)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(CutTopBar, LostScreen(1));

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(2, DimmedScreen{"", FourZones, std::nullopt}, true)})).Times(1);

    screen.Display(CutTopBar, LostScreen(2));
}

TEST_F(RetainingScreenTest, TheFirstConnectionLostScreenRepaintsEverything)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"Connecté", {}, std::nullopt}, false)})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, ALossAfterTheRecoveryRepaintsEverythingAgain)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});
    screen.Display(CutTopBar, LostScreen(1));
    screen.Display(CutTopBar, LostScreen(2));
    screen.Display(TopBar::ForPlayer("Camille"), TextScreen{"Connecté"});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(1, DimmedScreen{"Connecté", {}, std::nullopt}, false)})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, AnUnchangedScreenBetweenTwoConnectionLostScreensStillRepaintsOnlyTheBanner)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});
    screen.Display(CutTopBar, LostScreen(1));
    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});

    EXPECT_CALL(inner, Display(_, ScreenModel{LostScreenDimming(2, DimmedScreen{"Connecté", {}, std::nullopt}, true)})).Times(1);

    screen.Display(CutTopBar, LostScreen(2));
}

TEST_F(RetainingScreenTest, TheOutOfGameScreenAfterTheConnectionLostScreenIsDrawnInFull)
{
    screen.Display(TopBar::ForPlayer(""), TextScreen{"Connecté"});
    screen.Display(CutTopBar, LostScreen(1));

    const ScreenModel outOfGame = OutOfGameScreen{"Hors jeu", "cause", "sortie"};
    EXPECT_CALL(inner, Display(CutTopBar, outOfGame)).Times(1);

    screen.Display(CutTopBar, outOfGame);
}

TEST_F(RetainingScreenTest, TheLastScreenIsTheLastOneDisplayedWhoeverProducedIt)
{
    const LastScreenReader &reader = screen;

    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), TimeUpScreen{"Question 3"});

    EXPECT_EQ(reader.LastScreen(), ScreenModel{TimeUpScreen{"Question 3"}});
}

TEST_F(RetainingScreenTest, AnUnchangedScreenDoesNotReplaceTheLastScreen)
{
    const LastScreenReader &reader = screen;

    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones});
    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});

    EXPECT_EQ(reader.LastScreen(), ScreenModel{ZonesScreen{FourZones}});
}

TEST_F(RetainingScreenTest, TheLastScreenCarriesTheZonesTheHeaderAndTheChosenZoneItWasForwardedWith)
{
    const LastScreenReader &reader = screen;

    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 2});

    const ScreenModel chosen = MarkedZonesScreen{"Question 3", FourZones, 2};
    EXPECT_EQ(reader.LastScreen(), chosen);
}

TEST_F(RetainingScreenTest, TheZonesScreenIsForwardedAndRetainedWithItsHeader)
{
    const LastScreenReader &reader = screen;
    const ScreenModel zonesWithHeader = ZonesScreen{FourZones, "Question 3"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer(""), zonesWithHeader)).Times(1);

    screen.Display(TopBar::ForPlayer(""), zonesWithHeader);

    EXPECT_EQ(reader.LastScreen(), zonesWithHeader);
}

// L'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1) : transmis tel quel, il est le dernier écran retenu (US-FW-012 CA-6, restitué après un appui non parti).
TEST_F(RetainingScreenTest, TheOpeningScreenIsForwardedAndRetainedAsItIs)
{
    const LastScreenReader &reader = screen;
    const ScreenModel opening = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), opening)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), opening);

    EXPECT_EQ(reader.LastScreen(), opening);
}

// Les écrans de rapidité (US-FW-015 CA-2, US-FW-012 CA-1, CA-8, CA-9 ; décision #115) : sous le bandeau rouge, qui prend la place de l'en-tête ou du bandeau d'état, seul le titre
// retenu est atténué, dans la même zone de 800 x 280 px que l'écran vivant ; le pied n'est pas redessiné.
namespace
{
const char *const FleuveTitle = "Quel est le plus long fleuve de France ?";

DimmedScreen DimmedTitle(const std::string &title)
{
    DimmedScreen dimmed;
    dimmed.title = title;
    return dimmed;
}
} // namespace

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheOpeningScreenAsItsTitleAlone)
{
    screen.Display(TopBar::ForPlayer(""), SpeedOpeningScreen{"Question 3", FleuveTitle, "Appuie sur le bouton rouge"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedTitle(FleuveTitle))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheBannerOfYourTurnAsItsTitleAlone)
{
    screen.Display(TopBar::ForPlayer(""), StatusBannerScreen{"", "À toi !", FleuveTitle, "Réponds à voix haute"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedTitle(FleuveTitle))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheBannerOfWhoBuzzedAsItsTitleAlone)
{
    screen.Display(TopBar::ForPlayer(""), StatusBannerScreen{"Julien", " a buzzé", FleuveTitle, ""});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedTitle(FleuveTitle))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsNothingWhenTheBannerHasNoRetainedTitle)
{
    screen.Display(TopBar::ForPlayer(""), StatusBannerScreen{"", "À toi !", "", "Réponds à voix haute"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedScreen{})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheOpeningScreenReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 2"});
    screen.Display(TopBar::ForPlayer(""), SpeedOpeningScreen{"Question 3", FleuveTitle, "Appuie sur le bouton rouge"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedTitle(FleuveTitle))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheBannerReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), StatusBannerScreen{"", "À toi !", "", "Réponds à voix haute"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedScreen{})})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheBannerOfWhoBuzzedIsForwardedAsItIsAndIsTheLastScreen)
{
    const LastScreenReader &reader = screen;
    const ScreenModel whoBuzzed = StatusBannerScreen{"Julien", " a buzzé", FleuveTitle, ""};

    EXPECT_CALL(inner, Display(TopBar::ForPlayer("Camille"), whoBuzzed)).Times(1);

    screen.Display(TopBar::ForPlayer("Camille"), whoBuzzed);

    EXPECT_EQ(reader.LastScreen(), whoBuzzed);
}

// Le résultat d'une question de rapidité (US-FW-015 CA-2, US-FW-013 CA-7 à CA-11, décision #118 Q2) : sous le bandeau rouge, seule la réponse attendue est atténuée, à sa place de l'écran vivant ;
// ni le bandeau d'état, ni « Bonne réponse » ne sont redessinés.
namespace
{
DimmedScreen DimmedAnswer(const std::string &answer)
{
    DimmedScreen dimmed;
    dimmed.answer = answer;
    return dimmed;
}
} // namespace

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheExpectedAnswerOfASpeedResultAlone)
{
    screen.Display(TopBar::ForPlayer(""), SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "Paris"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedAnswer("Paris"))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheSpeedResultReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 2"});
    screen.Display(TopBar::ForPlayer(""), SpeedResultScreen{"Raté", "Bonne réponse", "Paris"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedAnswer("Paris"))})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// « Trop tard » (US-FW-015 CA-2, décision #128 Q3, #118 Q2) : sous le bandeau rouge, seuls l'anneau vide et le libellé sont atténués, à leur place de l'écran vivant ; l'en-tête est remplacé par le bandeau.
namespace
{
DimmedScreen DimmedTimeUp(const std::string &text = "Trop tard")
{
    DimmedScreen dimmed;
    dimmed.text = text;
    dimmed.timeUp = true;
    return dimmed;
}
} // namespace

TEST_F(RetainingScreenTest, TheConnectionLostScreenDimsTheRingAndTheLabelOfTheTimeUpScreen)
{
    screen.Display(TopBar::ForPlayer(""), TimeUpScreen{"Question 3"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedTimeUp())})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

TEST_F(RetainingScreenTest, TheTimeUpScreenReplacesWhatTheScreenBeforeWouldHaveDimmed)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), TimeUpScreen{"Question 3"});

    EXPECT_CALL(inner, Display(CutTopBar, ScreenModel{LostScreenDimming(1, DimmedTimeUp())})).Times(1);

    screen.Display(CutTopBar, LostScreen(1));
}

// Contrat : les attentes de la coupure comparent des `DimmedScreen` par `==` ; l'anneau (`timeUp`) compte, le libellé de « Trop tard » aussi.
TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheTimeUpRingAreNotEqual)
{
    DimmedScreen textOnly;
    textOnly.text = "Trop tard";
    EXPECT_FALSE(DimmedTimeUp() == textOnly);
    EXPECT_EQ(DimmedTimeUp(), DimmedTimeUp());
}
// Né vert (contrat) : l'égalité de `DimmedScreen` lit `answer` ; les attentes de la coupure comparent des `DimmedScreen` par `==`.
TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheAnswerAreNotEqual)
{
    EXPECT_FALSE(DimmedAnswer("Paris") == DimmedAnswer("Lyon"));
    EXPECT_FALSE(DimmedAnswer("Paris") == DimmedScreen{});
    EXPECT_EQ(DimmedAnswer("Paris"), DimmedAnswer("Paris"));
}


// US-FW-016 : le clignotement de la zone en évidence. `RetainingScreen` est l'animateur (CA-3) : `Animate` reçoit l'heure du tour, lue une fois par `BuzzerLoop` (CA-1, CA-2).
class BlinkingZoneTest : public RetainingScreenTest
{
protected:
    static constexpr unsigned long Start = 10000;
    // Le résultat MCQ tel qu'il part vers l'écran : les propositions retenues, la bonne réponse (B) en évidence.
    const MarkedZonesScreen shownResult{"Bonne réponse : B", FourZones, 1};

    // L'affichage dessine l'écran allumé : le tour où il est affiché ne redessine rien (CA-3).
    void ShowTheResultAt(unsigned long now)
    {
        screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
        screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B", {}, 1});
        AnimateExpecting(now, std::nullopt);
    }

    // Un tour à l'heure `now` : un seul redessin de la zone dans la phase `redrawn`, ou aucun.
    void AnimateExpecting(unsigned long now, std::optional<BlinkPhase> redrawn)
    {
        if (redrawn)
            EXPECT_CALL(redrawer, RedrawHighlightedZone(shownResult, *redrawn)).Times(1);
        else
            EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);
        screen.Animate(now);
        ::testing::Mock::VerifyAndClearExpectations(&redrawer);
    }
};

// CA-4 : 500 ms allumé (l'écran tel qu'il vient d'être dessiné), puis 500 ms éteint, en boucle ; CA-2 : rien n'est redessiné tant que la phase ne change pas.
TEST_F(BlinkingZoneTest, TheZoneInEvidenceGoesOffAfter500MillisecondsAndLitAgainAfter1000)
{
    ShowTheResultAt(Start);

    AnimateExpecting(Start + 499, std::nullopt);
    AnimateExpecting(Start + 500, BlinkPhase::Off);
    AnimateExpecting(Start + 999, std::nullopt);
    AnimateExpecting(Start + 1000, BlinkPhase::Lit);
}

// CA-2 : un second tour à la même heure ne redessine rien de plus.
TEST_F(BlinkingZoneTest, ASecondTurnAtTheSameTimeRedrawsNothingMore)
{
    ShowTheResultAt(Start);
    AnimateExpecting(Start + 500, BlinkPhase::Off);

    AnimateExpecting(Start + 500, std::nullopt);
}

// CA-4 : la phase se calcule sur l'heure ; un tour long saute une phase au lieu de décaler les suivantes.
TEST_F(BlinkingZoneTest, ALongTurnSkipsAPhaseInsteadOfShiftingTheNextOnes)
{
    ShowTheResultAt(Start);

    AnimateExpecting(Start + 1600, BlinkPhase::Off);
    AnimateExpecting(Start + 1999, std::nullopt);
    AnimateExpecting(Start + 2000, BlinkPhase::Lit);
}

// CA-1 : une durée se calcule par différence non signée, exacte quand le compteur déborde (32 bits sur l'ESP32, la largeur d'`unsigned long` ici).
TEST_F(BlinkingZoneTest, TheBlinkKeepsItsPaceWhenTheMillisecondCounterOverflows)
{
    const unsigned long beforeOverflow = std::numeric_limits<unsigned long>::max() - 99;
    ShowTheResultAt(beforeOverflow);

    AnimateExpecting(beforeOverflow + 499, std::nullopt);
    AnimateExpecting(beforeOverflow + 500, BlinkPhase::Off);
}

// CA-4 : le clignotement dure jusqu'au prochain écran affiché, qui le remplace ; CA-5 : une question sans zone en évidence ne clignote pas.
TEST_F(BlinkingZoneTest, TheNextScreenEndsTheBlink)
{
    ShowTheResultAt(Start);
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 4"});
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);

    screen.Animate(Start + 500);
    screen.Animate(Start + 1000);
}

// CA-6 : une coupure affichée sur un écran qui clignote fige l'écran atténué : plus aucun redessin de phase, même après 5000 ms.
TEST_F(BlinkingZoneTest, TheConnectionLostScreenStopsTheBlink)
{
    ShowTheResultAt(Start);
    screen.Display(CutTopBar, LostScreen(1));
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);

    for (unsigned long elapsed = 0; elapsed <= 5000; elapsed += 250)
        screen.Animate(Start + elapsed);
}

// US-FW-022 CA-1 : D6 est statique ; affiché sur un écran qui clignote, il en arrête le clignotement, même après 5000 ms.
TEST_F(BlinkingZoneTest, TheConfigurationScreenStopsTheBlink)
{
    ShowTheResultAt(Start);
    screen.Display(CutTopBar, ConfigurationScreen{"Configuration", "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;"});
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);

    for (unsigned long elapsed = 0; elapsed <= 5000; elapsed += 250)
        screen.Animate(Start + elapsed);
}

// CA-5 : seule une zone en évidence clignote ; un accusé sans zone choisie retenue (aucun appui avant lui) n'en a pas.
TEST_F(BlinkingZoneTest, AnAcknowledgmentWithoutAChosenZoneDoesNotBlink)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
    screen.Animate(Start);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);

    screen.Animate(Start + 500);
}

// CA-6 : un résultat MCQ sans propositions retenues est un texte plein écran (US-FW-013 CA-6), sans zone en évidence : il ne clignote pas.
TEST_F(BlinkingZoneTest, AResultShownAsAFullScreenTextDoesNotBlink)
{
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B", {}, 1, std::nullopt, "Bonne réponse : B"});
    screen.Animate(Start);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);

    screen.Animate(Start + 500);
}

// CA-3, CA-4 : un `ScreenUnchanged` ne remplace ni l'écran retenu ni la phase.
TEST_F(BlinkingZoneTest, AnUnchangedScreenNeitherRestartsNorEndsTheBlink)
{
    ShowTheResultAt(Start);
    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});
    screen.Animate(Start + 400);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(shownResult, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 500);
}

// CA-3, CA-4 : un nouvel écran qui clignote part allumé, avec pour départ l'heure de son tour (exemple de CA-4 : un nouvel écran à 1700 ms).
TEST_F(BlinkingZoneTest, ANewBlinkingScreenStartsLitFromTheTimeOfItsTurn)
{
    ShowTheResultAt(Start);
    screen.Animate(Start + 1500);
    // Le nouvel écran est dessiné allumé par son affichage : aucun redessin allumé n'est dû avant sa phase éteinte.
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, BlinkPhase::Lit)).Times(0);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(shownResult, BlinkPhase::Off)).Times(1);

    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B", {}, 1});
    screen.Animate(Start + 1700);
    screen.Animate(Start + 2199);
    screen.Animate(Start + 2200);
}

// CA-5 : la zone choisie à l'appui local continue de clignoter sur l'écran de `answer_received`, sous son en-tête « Réponse enregistrée ».
TEST_F(BlinkingZoneTest, TheChosenZoneKeepsBlinkingOnTheAcknowledgment)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"", {}, 2});
    screen.Animate(Start);
    screen.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Réponse enregistrée"});
    screen.Animate(Start + 300);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(MarkedZonesScreen{"Réponse enregistrée", FourZones, 2}, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 800);
}

// US-FW-016 CA-8, US-FW-009 CA-9 : le redessin d'une seule carte reçoit la couleur du joueur et le vote (`RedrawHighlightedZone` n'a pas le bandeau du haut).
TEST_F(BlinkingZoneTest, TheRedrawOfTheChosenZoneCarriesTheColourOfThePlayerAndThatItIsTheChoice)
{
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_10");
    screen.Display(topBar, ZonesScreen{FourZones, "Question 3"});
    screen.Display(topBar, MarkedZonesScreen{"", {}, 3, std::nullopt, "", true});
    screen.Animate(Start);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(MarkedZonesScreen{"Question 3", FourZones, 3, std::nullopt, "", true, Palette::PlayerColors[9], std::nullopt, MarkedZonesRedraw::Mark}, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 500);
}

// US-FW-011 CA-7, CA-15, US-FW-016 CA-7 : le chrono de l'en-tête vit sans message du hub ; sa seule région est redessinée, au seul changement de la seconde affichée.
class CountdownRetainingTest : public RetainingScreenTest
{
protected:
    static constexpr unsigned long Start = 10000;
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_02");

    // La question telle qu'elle part vers l'écran, son chrono de 30 s à l'heure `Start + elapsed` d'un tour (départ à `Start`).
    static Countdown ThirtySecondsAfter(unsigned long elapsed)
    {
        return Countdown{30, 30}.At(Start).At(Start + elapsed);
    }

    static ZonesScreen QuestionWith(const std::optional<Countdown> &countdown)
    {
        return ZonesScreen{FourZones, "Question 3", countdown};
    }

    void AskTheQuestionAtStart()
    {
        screen.Display(topBar, QuestionWith(Countdown{30, 30}));
        screen.Animate(Start);
    }
};

TEST_F(CountdownRetainingTest, TheCountdownIsRedrawnWhenItsSecondChanges)
{
    AskTheQuestionAtStart();
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(ThirtySecondsAfter(1000)))).Times(1);

    screen.Animate(Start + 1000);
}

TEST_F(CountdownRetainingTest, NothingIsRedrawnWhileTheSecondShownStaysTheSame)
{
    EXPECT_CALL(redrawer, RedrawCountdown(An<const ZonesScreen &>())).Times(0);

    AskTheQuestionAtStart();
    screen.Animate(Start + 999);
}

// Un second tour dans la même seconde ne redessine rien de plus, et l'horloge ne repart pas à chaque redessin.
TEST_F(CountdownRetainingTest, EachSecondIsRedrawnOnce)
{
    AskTheQuestionAtStart();
    ::testing::InSequence inSequence;
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(ThirtySecondsAfter(1400)))).Times(1);
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(ThirtySecondsAfter(2000)))).Times(1);

    screen.Animate(Start + 1400);
    screen.Animate(Start + 1999);
    screen.Animate(Start + 2000);
}

// Un tour très long (un appel réseau) saute des secondes : un seul redessin, à la valeur du tour.
TEST_F(CountdownRetainingTest, ALongTurnRedrawsOnlyTheLastSecond)
{
    AskTheQuestionAtStart();
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(ThirtySecondsAfter(4700)))).Times(1);

    screen.Animate(Start + 4700);
}

// Après la réponse (US-FW-011 CA-10 à CA-12) : le même décompte continue, sur l'écran de l'appui puis sur « Réponse enregistrée ».
class CountdownAfterTheAnswerTest : public CountdownRetainingTest
{
protected:
    // L'appui du joueur sur B, puis l'accusé du hub, tels que leurs producteurs les donnent : sans chrono.
    const MarkedZonesScreen tapOnB{"", {}, 1, std::nullopt, "", true};
    const MarkedZonesScreen acknowledgment{"Réponse enregistrée"};
    const MarkedZonesScreen resultB{"Bonne réponse : B", {}, 1, 1, "Bonne réponse : B"};

    // L'écran complété sous l'en-tête `header`, B choisie, et son chrono ; après un appui sur la question affichée, seule la marque est repeinte.
    MarkedZonesScreen AnsweredWith(const std::string &header, const std::optional<Countdown> &countdown, MarkedZonesRedraw redraw = MarkedZonesRedraw::Mark) const
    {
        return MarkedZonesScreen{header, FourZones, 1, std::nullopt, "", true, topBar.playerColor, countdown, redraw};
    }
};

// L'écran de l'appui porte déjà la seconde que le joueur lisait, pas la valeur de départ : aucun saut.
TEST_F(CountdownAfterTheAnswerTest, TheScreenOfTheTapShowsTheCurrentSecond)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 7000);
    EXPECT_CALL(inner, Display(topBar, ScreenModel{AnsweredWith("Question 3", ThirtySecondsAfter(7000))})).Times(1);

    screen.Display(topBar, tapOnB);
}

TEST_F(CountdownAfterTheAnswerTest, TheAcknowledgmentShowsTheCurrentSecond)
{
    AskTheQuestionAtStart();
    screen.Display(topBar, tapOnB);
    screen.Animate(Start + 9000);
    EXPECT_CALL(inner, Display(topBar, ScreenModel{AnsweredWith("Réponse enregistrée", ThirtySecondsAfter(9000), MarkedZonesRedraw::MarkAndHeader)})).Times(1);

    screen.Display(topBar, acknowledgment);
}

// Le départ reste celui de la question : 7,4 s après elle, l'appui ne décale pas la seconde suivante.
TEST_F(CountdownAfterTheAnswerTest, TheCountdownGoesOnAfterTheTapWithoutShifting)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 7400);
    screen.Display(topBar, tapOnB);
    screen.Animate(Start + 7400);
    EXPECT_CALL(redrawer, RedrawCountdown(AnsweredWith("Question 3", ThirtySecondsAfter(8000)), _)).Times(1);

    screen.Animate(Start + 7999);
    screen.Animate(Start + 8000);
}

// US-FW-013 CA-5 : le résultat, dessiné par le même écran, n'a pas de chrono ; rien ne le décompte.
TEST_F(CountdownAfterTheAnswerTest, TheResultHasNoCountdown)
{
    AskTheQuestionAtStart();
    screen.Display(topBar, tapOnB);
    const MarkedZonesScreen shownResult{"Bonne réponse : B", FourZones, 1, 1, "Bonne réponse : B", false, topBar.playerColor};
    EXPECT_CALL(inner, Display(topBar, ScreenModel{shownResult})).Times(1);
    EXPECT_CALL(redrawer, RedrawCountdown(_, _)).Times(0);

    screen.Display(topBar, resultB);
    screen.Animate(Start + 3000);
}

// US-FW-016 CA-8 : l'étiquette « Ton choix » de la carte B passe devant le chrono, sauf à la phase éteinte : le redessin du chrono reçoit la phase affichée.
TEST_F(CountdownAfterTheAnswerTest, TheCountdownIsRedrawnInThePhaseOfTheBlink)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 300);
    screen.Display(topBar, tapOnB);
    screen.Animate(Start + 300);
    screen.Animate(Start + 800); // éteint 500 ms après l'appui, jusqu'à `Start + 1300`
    EXPECT_CALL(redrawer, RedrawCountdown(AnsweredWith("Question 3", ThirtySecondsAfter(1000)), BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 1000);
}

// US-FW-016 CA-8 : le redessin de la carte repeint aussi le bas du chrono : il reçoit la seconde courante, jamais celle de l'affichage.
TEST_F(CountdownAfterTheAnswerTest, TheBlinkIsRedrawnWithTheCurrentSecond)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 300);
    screen.Display(topBar, tapOnB);
    screen.Animate(Start + 300);
    screen.Animate(Start + 1200);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(AnsweredWith("Question 3", ThirtySecondsAfter(1200)), BlinkPhase::Lit)).Times(1);

    screen.Animate(Start + 1300);
}

// Au même tour, la seconde et la phase changent : chaque redessin reçoit la seconde ET la phase du tour.
TEST_F(CountdownAfterTheAnswerTest, ASecondAndAPhaseThatChangeInTheSameTurnAreBothRedrawnWithTheirNewValues)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 500);
    screen.Display(topBar, tapOnB);
    screen.Animate(Start + 500);
    const MarkedZonesScreen shown = AnsweredWith("Question 3", ThirtySecondsAfter(1000));
    EXPECT_CALL(redrawer, RedrawCountdown(shown, BlinkPhase::Off)).Times(1);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(shown, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 1000);
}

// Nés verts (contrat), chacun muté.
// US-FW-002 CA-10 : l'appui qui n'est pas parti rend la question d'avant ; son chrono a continué, il ne repart pas de sa valeur de départ.
TEST_F(CountdownAfterTheAnswerTest, TheQuestionRestoredAfterAnUnsentTapContinuesItsCountdown)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 7400);
    const ScreenModel beforeTheTap = screen.LastScreen();
    screen.Display(topBar, tapOnB);
    EXPECT_CALL(inner, Display(topBar, ScreenModel{QuestionWith(ThirtySecondsAfter(7400))})).Times(1);
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(ThirtySecondsAfter(8000)))).Times(1);

    screen.Display(topBar, beforeTheTap);
    screen.Animate(Start + 7400);
    screen.Animate(Start + 8000);
}

// US-FW-016 CA-7 : une seconde du chrono ne décale pas la phase du clignotement.
TEST_F(CountdownAfterTheAnswerTest, TheSecondsOfTheCountdownDoNotShiftTheBlink)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 700);
    screen.Display(topBar, tapOnB);
    screen.Animate(Start + 700);
    screen.Animate(Start + 1000);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 1199);
    screen.Animate(Start + 1200);
}

// Le chrono de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-3, décision #246) : même modèle, même horloge que celui des propositions.
class SpeedCountdownRetainingTest : public CountdownRetainingTest
{
protected:
    static SpeedOpeningScreen OpeningWith(const std::optional<Countdown> &countdown)
    {
        return SpeedOpeningScreen{"Question 3", "Quel fleuve ?", "Appuie sur le bouton rouge", countdown};
    }

    // « Buzz envoyé » tel que son producteur le donne : sans chrono, `RetainingScreen` y met celui de l'ouverture.
    const BuzzSentScreen buzzSent{"Buzz envoyé", "En attente de confirmation"};
    // Ce que `RetainingScreen` en fait 7,4 s après le départ de 30 s : le chrono tenu à 23 s sur 30.
    const BuzzSentScreen heldBuzzSent{"Buzz envoyé", "En attente de confirmation", Countdown{23, 30}};

    void OpenTheQuestionAtStart()
    {
        screen.Display(topBar, OpeningWith(Countdown{30, 30}));
        screen.Animate(Start);
    }
};

TEST_F(SpeedCountdownRetainingTest, TheCountdownOfTheOpeningIsRedrawnWhenItsSecondChanges)
{
    OpenTheQuestionAtStart();
    EXPECT_CALL(redrawer, RedrawCountdown(OpeningWith(ThirtySecondsAfter(1000)))).Times(1);

    screen.Animate(Start + 1000);
}

TEST_F(SpeedCountdownRetainingTest, NothingIsRedrawnWhileTheSecondShownStaysTheSame)
{
    EXPECT_CALL(redrawer, RedrawCountdown(An<const SpeedOpeningScreen &>())).Times(0);

    OpenTheQuestionAtStart();
    screen.Animate(Start + 999);
}

TEST_F(SpeedCountdownRetainingTest, AnOpeningWithoutACountdownRedrawsNothing)
{
    screen.Display(topBar, OpeningWith(std::nullopt));
    EXPECT_CALL(redrawer, RedrawCountdown(An<const SpeedOpeningScreen &>())).Times(0);

    screen.Animate(Start);
    screen.Animate(Start + 5000);
}

// Le chrono d'un buzzer qui se reconnecte (rejeu avec `remaining_seconds`) ou rouvert par `buzz_unlocked` part de sa valeur à l'heure du tour où l'écran est affiché.
TEST_F(SpeedCountdownRetainingTest, AReopenedOpeningCountsDownFromItsOwnStartingSecond)
{
    OpenTheQuestionAtStart();
    screen.Animate(Start + 9000);
    screen.Display(topBar, OpeningWith(Countdown{12, 30}));
    screen.Animate(Start + 9000);
    EXPECT_CALL(redrawer, RedrawCountdown(OpeningWith(Countdown{12, 30}.At(Start + 9000).At(Start + 10000)))).Times(1);

    screen.Animate(Start + 10000);
}

// « Buzz envoyé » montre le chrono figé à la seconde que le joueur lisait à l'appui (US-FW-012 CA-6).
TEST_F(SpeedCountdownRetainingTest, TheBuzzSentScreenShowsTheSecondTheOpeningShowedHeldWithItsTotalTime)
{
    OpenTheQuestionAtStart();
    screen.Animate(Start + 7400);
    EXPECT_CALL(inner, Display(topBar, ScreenModel{heldBuzzSent})).Times(1);

    screen.Display(topBar, buzzSent);
}

TEST_F(SpeedCountdownRetainingTest, TheBuzzSentScreenIsRetainedWithItsHeldCountdown)
{
    OpenTheQuestionAtStart();
    screen.Animate(Start + 7400);

    screen.Display(topBar, buzzSent);

    EXPECT_EQ(screen.LastScreen(), ScreenModel{heldBuzzSent});
}

TEST_F(SpeedCountdownRetainingTest, TheHeldCountdownNeverMovesAgain)
{
    OpenTheQuestionAtStart();
    screen.Animate(Start + 7400);
    screen.Display(topBar, buzzSent);
    EXPECT_CALL(redrawer, RedrawCountdown(An<const SpeedOpeningScreen &>())).Times(0);
    EXPECT_CALL(redrawer, RedrawCountdown(An<const ZonesScreen &>())).Times(0);
    EXPECT_CALL(redrawer, RedrawCountdown(An<const MarkedZonesScreen &>(), _)).Times(0);

    for (unsigned long elapsed = 7400; elapsed <= 40000; elapsed += 1000)
        screen.Animate(Start + elapsed);

    EXPECT_EQ(screen.LastScreen(), ScreenModel{heldBuzzSent});
}

// Une ouverture sans chrono donne un « Buzz envoyé » sans chrono, et un `timer_tick` ne lui en pose pas : il est figé, rien ne le recale.
TEST_F(SpeedCountdownRetainingTest, TheBuzzSentScreenOfAnOpeningWithoutACountdownHasNoneAndIgnoresAnAdjustment)
{
    screen.Display(topBar, OpeningWith(std::nullopt));
    screen.Display(topBar, buzzSent);
    EXPECT_CALL(redrawer, RedrawCountdown(An<const SpeedOpeningScreen &>())).Times(0);

    screen.AdjustCountdown(10);

    EXPECT_EQ(screen.LastScreen(), ScreenModel{buzzSent});
}

TEST_F(SpeedCountdownRetainingTest, AnAdjustmentLeavesTheHeldCountdownOfTheBuzzSentScreenAsItIs)
{
    OpenTheQuestionAtStart();
    screen.Animate(Start + 7400);
    screen.Display(topBar, buzzSent);

    screen.AdjustCountdown(10);

    EXPECT_EQ(screen.LastScreen(), ScreenModel{heldBuzzSent});
}

// « X a buzzé » porte le temps tenu que son producteur lui donne : transmis tel quel, jamais redessiné ni recalé.
TEST_F(SpeedCountdownRetainingTest, TheBannerOfWhoBuzzedKeepsItsHeldCountdownWhateverTheTime)
{
    OpenTheQuestionAtStart();
    const StatusBannerScreen whoBuzzed{"Julien", " a buzzé", "Quel fleuve ?", "", Countdown{14, 30}};
    EXPECT_CALL(inner, Display(topBar, ScreenModel{whoBuzzed})).Times(1);
    EXPECT_CALL(redrawer, RedrawCountdown(An<const SpeedOpeningScreen &>())).Times(0);
    screen.Display(topBar, whoBuzzed);

    screen.AdjustCountdown(5);
    for (unsigned long elapsed = 0; elapsed <= 20000; elapsed += 1000)
        screen.Animate(Start + elapsed);

    EXPECT_EQ(screen.LastScreen(), ScreenModel{whoBuzzed});
}

// US-FW-011 CA-8 (décision #259 : le hub émet `timer_tick`), reprise par US-FW-012 CA-4 : un recalage montre tout de suite la nouvelle valeur de l'ouverture.
TEST_F(SpeedCountdownRetainingTest, AnAdjustmentRedrawsTheCountdownOfTheOpeningAtTheNewValue)
{
    OpenTheQuestionAtStart();
    EXPECT_CALL(redrawer, RedrawCountdown(OpeningWith(Countdown{10, 30}))).Times(1);

    screen.AdjustCountdown(10);
}

// À « 0 s », plus rien n'est redessiné ; l'écran reste, son chrono avec (US-FW-011 CA-7).
TEST_F(CountdownRetainingTest, TheCountdownStaysAtZeroWithoutBeingRedrawn)
{
    AskTheQuestionAtStart();
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(ThirtySecondsAfter(30000)))).Times(1);

    for (unsigned long elapsed = 30000; elapsed <= 40000; elapsed += 250)
        screen.Animate(Start + elapsed);
}

// Une question sans durée n'a pas de chrono, ni maintenant ni après la réponse.
TEST_F(CountdownAfterTheAnswerTest, AQuestionWithoutACountdownHasNoneAfterTheTap)
{
    screen.Display(topBar, QuestionWith(std::nullopt));
    EXPECT_CALL(inner, Display(topBar, ScreenModel{AnsweredWith("Question 3", std::nullopt)})).Times(1);
    EXPECT_CALL(redrawer, RedrawCountdown(_, _)).Times(0);

    screen.Display(topBar, tapOnB);
    screen.Animate(Start);
    screen.Animate(Start + 5000);
}

// US-FW-011 CA-7, US-FW-015 CA-1 : l'écran qui remplace la question emporte son chrono : plus aucun redessin, et l'accusé reçu ensuite n'en reprend pas.
class ScreenThatEndsTheCountdownTest : public CountdownAfterTheAnswerTest, public ::testing::WithParamInterface<ScreenModel>
{
};

TEST_P(ScreenThatEndsTheCountdownTest, NothingIsCountedAnymore)
{
    AskTheQuestionAtStart();
    screen.Display(topBar, GetParam());
    EXPECT_CALL(redrawer, RedrawCountdown(An<const ZonesScreen &>())).Times(0);
    EXPECT_CALL(redrawer, RedrawCountdown(_, _)).Times(0);
    EXPECT_CALL(inner, Display(topBar, ScreenModel{MarkedZonesScreen{"Réponse enregistrée", FourZones, std::nullopt, std::nullopt, "", false, topBar.playerColor}})).Times(1);

    for (unsigned long elapsed = 0; elapsed <= 5000; elapsed += 250)
        screen.Animate(Start + elapsed);
    screen.Display(topBar, acknowledgment);
    screen.Animate(Start + 6000);
}

INSTANTIATE_TEST_SUITE_P(ScreensWithoutACountdown, ScreenThatEndsTheCountdownTest,
                         ::testing::Values(ScreenModel{QuestionTitleScreen{"Question 4", "Capitales"}}, ScreenModel{TimeUpScreen{"Question 3"}}, ScreenModel{LostScreen(1)},
                                           ScreenModel{OutOfGameScreen{"Hors jeu", "cause", "sortie"}}, ScreenModel{WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play}}));

// US-FW-011 CA-7, US-FW-015 CA-7 : un seul chrono à la fois ; la question suivante, ou la même rejouée à la reconnexion, remplace le chrono et prend pour départ l'heure de son tour.
TEST_F(CountdownRetainingTest, AReplayedQuestionStartsItsOwnCountdown)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 5000);
    screen.Display(CutTopBar, LostScreen(1));
    const Countdown replayed = Countdown{10, 30};
    screen.Display(topBar, QuestionWith(replayed));
    screen.Animate(Start + 20300);
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(replayed.At(Start + 20300).At(Start + 21300)))).Times(1);

    screen.Animate(Start + 21299);
    screen.Animate(Start + 21300);
}

// US-FW-011 CA-8 (décisions #246 et #259 : le hub émet `timer_tick`) : le chrono passe à la valeur du hub et reprend son décompte ; l'écran n'est pas remplacé.
// L'anneau reste la part du temps total de la question.
TEST_F(CountdownRetainingTest, AnAdjustedCountdownIsRedrawnAloneAndGoesOnFromTheNewValue)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 7000);
    const Countdown adjusted = Countdown{15, 30};
    ::testing::InSequence inSequence;
    EXPECT_CALL(inner, Display(_, _)).Times(0);
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(adjusted))).Times(1);
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(adjusted.At(Start + 7200).At(Start + 8200)))).Times(1);

    screen.AdjustCountdown(15);
    screen.Animate(Start + 7200);
    screen.Animate(Start + 8199);
    screen.Animate(Start + 8200);
}

TEST_F(CountdownRetainingTest, ACountdownAdjustedToTheSecondItShowsIsNotRedrawn)
{
    AskTheQuestionAtStart();
    screen.Animate(Start + 7000);
    EXPECT_CALL(redrawer, RedrawCountdown(An<const ZonesScreen &>())).Times(0);

    screen.AdjustCountdown(23);
    screen.Animate(Start + 7500);
}

// US-FW-011 CA-7 : une question affichée sans chrono (ni `remaining_seconds` ni `time_limit`) l'est jusqu'au premier `timer_tick`, dont la valeur est alors le temps total.
TEST_F(CountdownRetainingTest, AQuestionWithoutACountdownGetsOneFromTheAdjustment)
{
    screen.Display(topBar, QuestionWith(std::nullopt));
    screen.Animate(Start);
    EXPECT_CALL(redrawer, RedrawCountdown(QuestionWith(Countdown{25, 25}))).Times(1);

    screen.AdjustCountdown(25);
}

TEST_F(CountdownAfterTheAnswerTest, AnAdjustmentAfterTheTapDoesNotShiftTheBlink)
{
    AskTheQuestionAtStart();
    screen.Display(topBar, tapOnB);
    screen.Animate(Start);
    screen.Animate(Start + 500);
    ::testing::MockFunction<void()> endOfThePhase;
    ::testing::InSequence inSequence;
    EXPECT_CALL(redrawer, RedrawCountdown(AnsweredWith("Question 3", Countdown{12, 30}), BlinkPhase::Off)).Times(1);
    EXPECT_CALL(endOfThePhase, Call()).Times(1);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(AnsweredWith("Question 3", Countdown{12, 30}.At(Start + 700).At(Start + 1000)), BlinkPhase::Lit)).Times(1);

    screen.AdjustCountdown(12);
    screen.Animate(Start + 700);
    endOfThePhase.Call();
    screen.Animate(Start + 1000);
}

// US-FW-011 CA-8 : sur tout autre écran, le recalage ne fait rien ; le résultat d'une question à choix multiples (US-FW-013 CA-5) en est un.
TEST_P(ScreenThatEndsTheCountdownTest, AnAdjustmentIsIgnored)
{
    AskTheQuestionAtStart();
    screen.Display(topBar, GetParam());
    const ScreenModel shown = screen.LastScreen();
    EXPECT_CALL(redrawer, RedrawCountdown(An<const ZonesScreen &>())).Times(0);
    EXPECT_CALL(redrawer, RedrawCountdown(_, _)).Times(0);

    screen.AdjustCountdown(25);
    screen.Animate(Start + 1000);

    EXPECT_EQ(screen.LastScreen(), shown);
}

TEST_F(CountdownAfterTheAnswerTest, AnAdjustmentIsIgnoredOnTheResult)
{
    AskTheQuestionAtStart();
    screen.Display(topBar, resultB);
    EXPECT_CALL(redrawer, RedrawCountdown(_, _)).Times(0);

    screen.AdjustCountdown(25);

    EXPECT_EQ(std::get<MarkedZonesScreen>(screen.LastScreen()).countdown, std::nullopt);
}

// US-FW-016 CA-8 : l'animateur redessine par le `RegionRedrawer` qu'on lui donne, jamais par le `Screen` (décision du 2026-12-16).
TEST(RetainingScreenRedrawTest, AnimateRedrawsThroughTheRegionRedrawerAndNotThroughTheScreen)
{
    ::testing::StrictMock<MockScreen> strictScreen;
    ::testing::StrictMock<MockRegionRedrawer> strictRedrawer;
    RetainingScreen retaining{strictScreen, strictRedrawer};
    const MarkedZonesScreen shown{"Bonne réponse : B", FourZones, 1};
    EXPECT_CALL(strictScreen, Display(_, _)).Times(2);
    retaining.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    retaining.Display(TopBar::ForPlayer(""), MarkedZonesScreen{"Bonne réponse : B", {}, 1});
    retaining.Animate(10000);
    EXPECT_CALL(strictRedrawer, RedrawHighlightedZone(shown, BlinkPhase::Off)).Times(1);

    retaining.Animate(10500);
}

// US-FW-016 : le clignotement des bandeaux « À toi ! » et « Validé » (CA-5, CA-9), même mécanisme que la zone (CA-3, CA-4).
class BlinkingBannerTest : public RetainingScreenTest
{
protected:
    static constexpr unsigned long Start = 10000;
    const StatusBannerScreen yourTurn{"", "À toi !", "Quel est le plus long fleuve ?", "Réponds à voix haute"};
    const StatusBannerScreen someoneBuzzed{"Julien", " a buzzé", "Quel est le plus long fleuve ?", ""};
    const SpeedResultScreen validated{"Validé · +10 pts", "Bonne réponse", "La Loire", SpeedVerdict::Validated};

    void ShowAt(const ScreenModel &model, unsigned long now)
    {
        screen.Display(TopBar::ForPlayer(""), model);
        screen.Animate(now);
    }
};

TEST_F(BlinkingBannerTest, TheYourTurnBannerGoesOffAfter500MillisecondsAndLitAgainAfter1000)
{
    ShowAt(yourTurn, Start);
    EXPECT_CALL(redrawer, RedrawBanner(yourTurn, BlinkPhase::Off)).Times(1);
    EXPECT_CALL(redrawer, RedrawBanner(yourTurn, BlinkPhase::Lit)).Times(1);

    screen.Animate(Start + 499);
    screen.Animate(Start + 500);
    screen.Animate(Start + 999);
    screen.Animate(Start + 1000);
}

TEST_F(BlinkingBannerTest, TheValidatedBannerBlinksLikeTheYourTurnBanner)
{
    ShowAt(validated, Start);
    EXPECT_CALL(redrawer, RedrawBanner(validated, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 499);
    screen.Animate(Start + 500);
    screen.Animate(Start + 500);
}

TEST_F(BlinkingBannerTest, TheBannersThatAreNotInEvidenceDoNotBlink)
{
    EXPECT_CALL(redrawer, RedrawBanner(An<const StatusBannerScreen &>(), _)).Times(0);
    EXPECT_CALL(redrawer, RedrawBanner(An<const SpeedResultScreen &>(), _)).Times(0);

    ShowAt(someoneBuzzed, Start);
    screen.Animate(Start + 500);
    ShowAt(SpeedResultScreen{"Raté", "Bonne réponse", "La Loire", SpeedVerdict::Missed}, Start + 600);
    screen.Animate(Start + 1100);
    ShowAt(SpeedResultScreen{"Question terminée", "Bonne réponse", "La Loire", SpeedVerdict::Over}, Start + 1200);
    screen.Animate(Start + 1700);
}

TEST_F(BlinkingBannerTest, TheNextScreenEndsTheBannerBlink)
{
    ShowAt(yourTurn, Start);
    screen.Display(TopBar::ForPlayer(""), someoneBuzzed);
    EXPECT_CALL(redrawer, RedrawBanner(An<const StatusBannerScreen &>(), _)).Times(0);

    screen.Animate(Start + 500);
}

TEST_F(BlinkingBannerTest, TheConnectionLostScreenStopsTheBannerBlink)
{
    ShowAt(yourTurn, Start);
    screen.Display(CutTopBar, LostScreen(1));
    EXPECT_CALL(redrawer, RedrawBanner(An<const StatusBannerScreen &>(), _)).Times(0);

    for (unsigned long elapsed = 0; elapsed <= 5000; elapsed += 250)
        screen.Animate(Start + elapsed);
}

TEST_F(BlinkingBannerTest, ANewBannerStartsLitFromTheTimeOfItsTurn)
{
    ShowAt(yourTurn, Start);
    screen.Animate(Start + 1500);
    EXPECT_CALL(redrawer, RedrawBanner(validated, BlinkPhase::Off)).Times(1);

    ShowAt(validated, Start + 1700);
    screen.Animate(Start + 2199);
    screen.Animate(Start + 2200);
}

TEST_F(BlinkingBannerTest, ABannerReplacesTheBlinkOfTheZoneBeforeIt)
{
    screen.Display(TopBar::ForPlayer(""), ZonesScreen{FourZones, "Question 3"});
    ShowAt(MarkedZonesScreen{"Bonne réponse : B", {}, 1}, Start);
    ShowAt(yourTurn, Start + 100);
    EXPECT_CALL(redrawer, RedrawHighlightedZone(_, _)).Times(0);

    screen.Animate(Start + 600);
}

TEST_F(BlinkingBannerTest, AnUnchangedScreenNeitherRestartsNorEndsTheBannerBlink)
{
    ShowAt(yourTurn, Start);
    screen.Display(TopBar::ForPlayer(""), ScreenUnchanged{});
    EXPECT_CALL(redrawer, RedrawBanner(yourTurn, BlinkPhase::Off)).Times(1);

    screen.Animate(Start + 500);
}

// US-FW-011 CA-10 à CA-12, US-FW-016 CA-8 (décision #252) : à l'appui et à l'accusé, la question est déjà à l'écran ; seul ce qui change est repeint. Tout doute rend l'écran entier.
class VoteRedrawTest : public RetainingScreenTest
{
protected:
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_02");
    const ZonesScreen question{FourZones, "Question 3"};
    const MarkedZonesScreen tapOnB{"", {}, 1, std::nullopt, "", true};
    const MarkedZonesScreen acknowledgment{"Réponse enregistrée"};

    MarkedZonesRedraw RedrawOf(const TopBar &shownTopBar, const MarkedZonesScreen &screenModel)
    {
        screen.Display(shownTopBar, screenModel);
        return std::get<MarkedZonesScreen>(screen.LastScreen()).redraw;
    }
};

TEST_F(VoteRedrawTest, TheTapOnTheQuestionRedrawsOnlyTheMark)
{
    screen.Display(topBar, question);

    EXPECT_EQ(RedrawOf(topBar, tapOnB), MarkedZonesRedraw::Mark);
}

TEST_F(VoteRedrawTest, TheAcknowledgmentAfterTheTapRedrawsTheMarkAndTheHeader)
{
    screen.Display(topBar, question);
    screen.Display(topBar, tapOnB);

    EXPECT_EQ(RedrawOf(topBar, acknowledgment), MarkedZonesRedraw::MarkAndHeader);
}

// Sans appui préalable (US-FW-011 CA-11), aucune zone n'est en évidence : l'en-tête seul change.
TEST_F(VoteRedrawTest, TheAcknowledgmentWithoutATapRedrawsTheHeader)
{
    screen.Display(topBar, question);

    EXPECT_EQ(RedrawOf(topBar, acknowledgment), MarkedZonesRedraw::MarkAndHeader);
}

// Un accusé répété a le même en-tête : il n'est pas repeint ; la marque l'est, car elle pouvait être éteinte et l'affichage repart allumé (US-FW-016 CA-4).
TEST_F(VoteRedrawTest, ARepeatedAcknowledgmentRedrawsOnlyTheMark)
{
    screen.Display(topBar, question);
    screen.Display(topBar, tapOnB);
    screen.Display(topBar, acknowledgment);

    EXPECT_EQ(RedrawOf(topBar, acknowledgment), MarkedZonesRedraw::Mark);
}

// Le bandeau du haut n'est pas repeint par un redessin partiel : s'il a changé (nom, liaison ou couleur), l'écran est repeint en entier.
TEST_F(VoteRedrawTest, AnotherTopBarRedrawsTheWholeScreen)
{
    screen.Display(topBar, question);
    EXPECT_EQ(RedrawOf(topBar.WithLinkCut(), tapOnB), MarkedZonesRedraw::WholeScreen);

    EXPECT_EQ(RedrawOf(topBar, acknowledgment), MarkedZonesRedraw::WholeScreen);
}

// US-FW-013 CA-6 : les propositions effacées sont encore à l'écran ; l'accusé qui n'en a plus doit les faire disparaître.
TEST_F(VoteRedrawTest, TheAcknowledgmentAfterTheZonesWereErasedRedrawsTheWholeScreen)
{
    screen.Display(topBar, question);
    screen.EraseRetainedZones();

    EXPECT_EQ(RedrawOf(topBar, acknowledgment), MarkedZonesRedraw::WholeScreen);
}

// La marque de la zone d'avant resterait à l'écran. Aucun producteur ne le fait (le tactile est désactivé au premier appui), le repli est là pour l'écran, pas pour lui.
TEST_F(VoteRedrawTest, AnotherChosenZoneRedrawsTheWholeScreen)
{
    screen.Display(topBar, question);
    screen.Display(topBar, tapOnB);

    EXPECT_EQ(RedrawOf(topBar, MarkedZonesScreen{"", {}, 2, std::nullopt, "", true}), MarkedZonesRedraw::WholeScreen);
}

// Nés verts (contrat), chacun muté.
// US-FW-013 CA-5 : le résultat change les quatre cartes ; il reste un écran entier (décision #252).
TEST_F(VoteRedrawTest, TheResultRedrawsTheWholeScreen)
{
    const MarkedZonesScreen resultB{"Bonne réponse : B", {}, 1, 1, "Bonne réponse : B"};
    screen.Display(topBar, question);
    screen.Display(topBar, tapOnB);

    EXPECT_EQ(RedrawOf(topBar, resultB), MarkedZonesRedraw::WholeScreen);
}

// Après un résultat, les cartes ne sont plus celles de la question (or, estompées) : un accusé tardif les repeint toutes.
TEST_F(VoteRedrawTest, TheAcknowledgmentAfterAResultRedrawsTheWholeScreen)
{
    screen.Display(topBar, question);
    screen.Display(topBar, MarkedZonesScreen{"Bonne réponse : B", {}, 1, 1, "Bonne réponse : B"});

    EXPECT_EQ(RedrawOf(topBar, tapOnB), MarkedZonesRedraw::WholeScreen);
}

// US-FW-015 CA-2 : la coupure a remplacé la question à l'écran ; l'accusé qui la suit la ramène entière, même sous le même bandeau du haut.
TEST_F(VoteRedrawTest, TheAcknowledgmentAfterAConnectionLossRedrawsTheWholeScreen)
{
    screen.Display(topBar, question);
    screen.Display(topBar, tapOnB);
    screen.Display(topBar, LostScreen(1));

    EXPECT_EQ(RedrawOf(topBar, acknowledgment), MarkedZonesRedraw::WholeScreen);
}

// Un message sans effet à l'écran ne change ni l'écran affiché ni son bandeau du haut.
TEST_F(VoteRedrawTest, AnUnchangedScreenBetweenTheQuestionAndTheTapDoesNotRedrawTheWholeScreen)
{
    screen.Display(topBar, question);
    screen.Display(topBar.WithLinkCut(), ScreenUnchanged{});

    EXPECT_EQ(RedrawOf(topBar, tapOnB), MarkedZonesRedraw::Mark);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
