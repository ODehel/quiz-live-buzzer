#include <gtest/gtest.h>
#include "ScreenModel.h"

// La bande latérale partagée (podium et classement) : marge de 12 px de chaque côté d'une dalle de 800 px, soit 776 px utiles. Les trois littéraux sont ceux de la spec (US-FW-017 et US-FW-018, géométrie).
TEST(ContentBandTest, TheBandIs776PixelsWideBetweenTwoMarginsOf12PixelsOnAPanelOf800)
{
    EXPECT_EQ(800, ContentBand::PanelWidth);
    EXPECT_EQ(12, ContentBand::SideMargin);
    EXPECT_EQ(776, ContentBand::Width);
}

// Nés verts (contrat) : l'égalité de chaque modèle d'écran lit tous ses champs ; les tests du présentateur et de `RetainingScreen` comparent des modèles par `==`, donc un champ oublié les laisserait verts.
// Un test par champ, qui ne change que ce champ entre les deux modèles. Chacun a été muté (la clause du champ retirée de l'`operator==`).
TEST(SpeedResultScreenEqualityTest, TwoScreensWithTheSameThreeFieldsAreEqual)
{
    EXPECT_EQ((SpeedResultScreen{"Validé", "Bonne réponse", "Paris"}), (SpeedResultScreen{"Validé", "Bonne réponse", "Paris"}));
}

TEST(SpeedResultScreenEqualityTest, ScreensThatDifferByTheBannerTextAreNotEqual)
{
    EXPECT_FALSE((SpeedResultScreen{"Validé", "Bonne réponse", "Paris"}) == (SpeedResultScreen{"Raté", "Bonne réponse", "Paris"}));
}

TEST(SpeedResultScreenEqualityTest, ScreensThatDifferByTheAnswerLabelAreNotEqual)
{
    EXPECT_FALSE((SpeedResultScreen{"Validé", "Bonne réponse", "Paris"}) == (SpeedResultScreen{"Validé", "Réponse", "Paris"}));
}

TEST(SpeedResultScreenEqualityTest, ScreensThatDifferByTheAnswerAreNotEqual)
{
    EXPECT_FALSE((SpeedResultScreen{"Validé", "Bonne réponse", "Paris"}) == (SpeedResultScreen{"Validé", "Bonne réponse", "Lyon"}));
}

TEST(SpeedResultScreenEqualityTest, ScreensThatDifferByTheVerdictAreNotEqual)
{
    EXPECT_FALSE((SpeedResultScreen{"Raté", "Bonne réponse", "Paris", SpeedVerdict::Missed}) == (SpeedResultScreen{"Raté", "Bonne réponse", "Paris", SpeedVerdict::Over}));
}

TEST(TextScreenEqualityTest, ScreensThatDifferByTheTextAreNotEqual)
{
    EXPECT_FALSE((TextScreen{"Connecté"}) == (TextScreen{"Déconnecté"}));
}

TEST(ZonesScreenEqualityTest, ScreensThatDifferByTheZoneTextsAreNotEqual)
{
    EXPECT_FALSE((ZonesScreen{{"Paris", "Lyon"}, "Question 1"}) == (ZonesScreen{{"Paris", "Nice"}, "Question 1"}));
}

TEST(ZonesScreenEqualityTest, ScreensThatDifferByTheHeaderTextAreNotEqual)
{
    EXPECT_FALSE((ZonesScreen{{"Paris", "Lyon"}, "Question 1"}) == (ZonesScreen{{"Paris", "Lyon"}, "Question 2"}));
}

TEST(ZonesScreenEqualityTest, ScreensThatDifferByTheCountdownAreNotEqual)
{
    EXPECT_FALSE((ZonesScreen{{"Paris", "Lyon"}, "Question 1", Countdown{30, 30}}) == (ZonesScreen{{"Paris", "Lyon"}, "Question 1", Countdown{10, 30}}));
}

TEST(SpeedOpeningScreenEqualityTest, ScreensThatDifferByTheHeaderTextAreNotEqual)
{
    EXPECT_FALSE((SpeedOpeningScreen{"Question 1", "Capitale de la France ?", "Appuie !"}) == (SpeedOpeningScreen{"Question 2", "Capitale de la France ?", "Appuie !"}));
}

TEST(SpeedOpeningScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((SpeedOpeningScreen{"Question 1", "Capitale de la France ?", "Appuie !"}) == (SpeedOpeningScreen{"Question 1", "Capitale de l'Italie ?", "Appuie !"}));
}

TEST(SpeedOpeningScreenEqualityTest, ScreensThatDifferByTheFooterTextAreNotEqual)
{
    EXPECT_FALSE((SpeedOpeningScreen{"Question 1", "Capitale de la France ?", "Appuie !"}) == (SpeedOpeningScreen{"Question 1", "Capitale de la France ?", "Buzz !"}));
}

TEST(QuestionTitleScreenEqualityTest, ScreensThatDifferByTheLabelAreNotEqual)
{
    EXPECT_FALSE((QuestionTitleScreen{"Question 1", "Capitale de la France ?"}) == (QuestionTitleScreen{"Question 2", "Capitale de la France ?"}));
}

TEST(QuestionTitleScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((QuestionTitleScreen{"Question 1", "Capitale de la France ?"}) == (QuestionTitleScreen{"Question 1", "Capitale de l'Italie ?"}));
}

TEST(QuestionTitleScreenEqualityTest, IdenticalScreensAreEqual)
{
    EXPECT_TRUE((QuestionTitleScreen{"Question 1", "Capitale de la France ?"}) == (QuestionTitleScreen{"Question 1", "Capitale de la France ?"}));
}

TEST(BuzzSentScreenEqualityTest, ScreensThatDifferByTheHeaderTextAreNotEqual)
{
    EXPECT_FALSE((BuzzSentScreen{"Question 1", "En attente des autres"}) == (BuzzSentScreen{"Question 2", "En attente des autres"}));
}

TEST(BuzzSentScreenEqualityTest, ScreensThatDifferByTheWaitingTextAreNotEqual)
{
    EXPECT_FALSE((BuzzSentScreen{"Question 1", "En attente des autres"}) == (BuzzSentScreen{"Question 1", "Buzz envoyé"}));
}

TEST(StatusBannerScreenEqualityTest, ScreensThatDifferByTheNameAreNotEqual)
{
    EXPECT_FALSE((StatusBannerScreen{"Ana", " a buzzé", "Capitale de la France ?", "Appuie !"}) == (StatusBannerScreen{"Léa", " a buzzé", "Capitale de la France ?", "Appuie !"}));
}

TEST(StatusBannerScreenEqualityTest, ScreensThatDifferByTheTextAreNotEqual)
{
    EXPECT_FALSE((StatusBannerScreen{"Ana", " a buzzé", "Capitale de la France ?", "Appuie !"}) == (StatusBannerScreen{"Ana", " à toi", "Capitale de la France ?", "Appuie !"}));
}

TEST(StatusBannerScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((StatusBannerScreen{"Ana", " a buzzé", "Capitale de la France ?", "Appuie !"}) == (StatusBannerScreen{"Ana", " a buzzé", "Capitale de l'Italie ?", "Appuie !"}));
}

TEST(StatusBannerScreenEqualityTest, ScreensThatDifferByTheFooterTextAreNotEqual)
{
    EXPECT_FALSE((StatusBannerScreen{"Ana", " a buzzé", "Capitale de la France ?", "Appuie !"}) == (StatusBannerScreen{"Ana", " a buzzé", "Capitale de la France ?", ""}));
}

namespace
{
MarkedZonesScreen ReferenceMarkedZones()
{
    return MarkedZonesScreen{"Question 1", {"Paris", "Lyon", "Nice"}, 1, 0, "Paris"};
}
} // namespace

TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByTheCountdownAreNotEqual)
{
    MarkedZonesScreen thirtySeconds{"Question 1", {"Paris", "Lyon"}, 1};
    MarkedZonesScreen tenSeconds = thirtySeconds;
    thirtySeconds.countdown = Countdown{30, 30};
    tenSeconds.countdown = Countdown{10, 30};

    EXPECT_FALSE(thirtySeconds == tenSeconds);
}

TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByTheHeaderTextAreNotEqual)
{
    MarkedZonesScreen other = ReferenceMarkedZones();
    other.headerText = "Question 2";

    EXPECT_FALSE(ReferenceMarkedZones() == other);
}

TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByTheZoneTextsAreNotEqual)
{
    MarkedZonesScreen other = ReferenceMarkedZones();
    other.zoneTexts[2] = "Lille";

    EXPECT_FALSE(ReferenceMarkedZones() == other);
}

TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByTheHighlightedZoneAreNotEqual)
{
    MarkedZonesScreen withoutZone = ReferenceMarkedZones();
    withoutZone.highlightedZone = std::nullopt;
    MarkedZonesScreen otherZone = ReferenceMarkedZones();
    otherZone.highlightedZone = 2;

    EXPECT_FALSE(ReferenceMarkedZones() == withoutZone);
    EXPECT_FALSE(ReferenceMarkedZones() == otherZone);
}

// US-FW-011 CA-10 : au vote, la zone en évidence est le choix du joueur ; au résultat, la bonne réponse : deux écrans qui ne se distinguent que par là ne sont pas égaux.
TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByTheHighlightedZoneBeingTheChoiceAreNotEqual)
{
    MarkedZonesScreen other = ReferenceMarkedZones();
    other.highlightedIsChoice = !other.highlightedIsChoice;

    EXPECT_FALSE(ReferenceMarkedZones() == other);
}

// US-FW-009 CA-9 : la couleur du joueur, portée par le modèle pour le redessin d'une seule carte.
TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByThePlayerColourAreNotEqual)
{
    MarkedZonesScreen other = ReferenceMarkedZones();
    other.playerColor = 0x4DD4E8;
    MarkedZonesScreen another = other;
    another.playerColor = 0x5B8DEF;

    EXPECT_FALSE(ReferenceMarkedZones() == other);
    EXPECT_FALSE(other == another);
}

TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByThePlayerZoneAreNotEqual)
{
    MarkedZonesScreen withoutZone = ReferenceMarkedZones();
    withoutZone.playerZone = std::nullopt;
    MarkedZonesScreen otherZone = ReferenceMarkedZones();
    otherZone.playerZone = 2;

    EXPECT_FALSE(ReferenceMarkedZones() == withoutZone);
    EXPECT_FALSE(ReferenceMarkedZones() == otherZone);
}

TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByTheTextWithoutZonesAreNotEqual)
{
    MarkedZonesScreen other = ReferenceMarkedZones();
    other.textWithoutZones = "Lyon";

    EXPECT_FALSE(ReferenceMarkedZones() == other);
}

// US-FW-011 CA-12 : ce qui est à repeindre voyage dans le modèle ; deux écrans du même contenu, l'un entier, l'autre partiel, ne sont pas égaux.
TEST(MarkedZonesScreenEqualityTest, ScreensThatDifferByWhatIsRedrawnAreNotEqual)
{
    MarkedZonesScreen markOnly = ReferenceMarkedZones();
    markOnly.redraw = MarkedZonesRedraw::Mark;
    MarkedZonesScreen markAndHeader = ReferenceMarkedZones();
    markAndHeader.redraw = MarkedZonesRedraw::MarkAndHeader;

    EXPECT_FALSE(ReferenceMarkedZones() == markOnly);
    EXPECT_FALSE(markOnly == markAndHeader);
}

TEST(OutOfGameScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((OutOfGameScreen{"Hors jeu", "Trop de joueurs", "Préviens le maître du jeu"}) == (OutOfGameScreen{"Autre titre", "Trop de joueurs", "Préviens le maître du jeu"}));
}

TEST(OutOfGameScreenEqualityTest, ScreensThatDifferByTheCauseAreNotEqual)
{
    EXPECT_FALSE((OutOfGameScreen{"Hors jeu", "Trop de joueurs", "Préviens le maître du jeu"}) == (OutOfGameScreen{"Hors jeu", "Jeton expiré", "Préviens le maître du jeu"}));
}

TEST(OutOfGameScreenEqualityTest, ScreensThatDifferByTheWayOutAreNotEqual)
{
    EXPECT_FALSE((OutOfGameScreen{"Hors jeu", "Trop de joueurs", "Préviens le maître du jeu"}) == (OutOfGameScreen{"Hors jeu", "Trop de joueurs", "Redémarre le buzzer"}));
}

TEST(LoginRefusedScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((LoginRefusedScreen{"Connexion refusée", "Trop de joueurs", "Préviens le maître du jeu"}) == (LoginRefusedScreen{"Autre titre", "Trop de joueurs", "Préviens le maître du jeu"}));
}

TEST(LoginRefusedScreenEqualityTest, ScreensThatDifferByTheCauseAreNotEqual)
{
    EXPECT_FALSE((LoginRefusedScreen{"Connexion refusée", "Trop de joueurs", "Préviens le maître du jeu"}) == (LoginRefusedScreen{"Connexion refusée", "Jeton expiré", "Préviens le maître du jeu"}));
}

TEST(LoginRefusedScreenEqualityTest, ScreensThatDifferByTheWayOutAreNotEqual)
{
    EXPECT_FALSE((LoginRefusedScreen{"Connexion refusée", "Trop de joueurs", "Préviens le maître du jeu"}) == (LoginRefusedScreen{"Connexion refusée", "Trop de joueurs", "Redémarre le buzzer"}));
}

TEST(PairingScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((PairingScreen{"Appairage", "BuzzOLive-7A3F", "Buzzers > Ajouter"}) == (PairingScreen{"Autre titre", "BuzzOLive-7A3F", "Buzzers > Ajouter"}));
}

TEST(PairingScreenEqualityTest, ScreensThatDifferByTheBuzzerNameAreNotEqual)
{
    EXPECT_FALSE((PairingScreen{"Appairage", "BuzzOLive-7A3F", "Buzzers > Ajouter"}) == (PairingScreen{"Appairage", "BuzzOLive-0000", "Buzzers > Ajouter"}));
}

TEST(PairingScreenEqualityTest, ScreensThatDifferByTheInstructionAreNotEqual)
{
    EXPECT_FALSE((PairingScreen{"Appairage", "BuzzOLive-7A3F", "Buzzers > Ajouter"}) == (PairingScreen{"Appairage", "BuzzOLive-7A3F", "Autre consigne"}));
}

TEST(ConfigurationScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    EXPECT_FALSE((ConfigurationScreen{"Configuration", "WIFI:S:a;;"}) == (ConfigurationScreen{"Autre titre", "WIFI:S:a;;"}));
}

TEST(ConfigurationScreenEqualityTest, ScreensThatDifferByTheQrTextAreNotEqual)
{
    EXPECT_FALSE((ConfigurationScreen{"Configuration", "WIFI:S:a;;"}) == (ConfigurationScreen{"Configuration", std::nullopt}));
}

TEST(RankingRowEqualityTest, ScreensThatDifferByTheRankAreNotEqual)
{
    EXPECT_FALSE((RankingRow{1, "Ana", 30}) == (RankingRow{2, "Ana", 30}));
}

TEST(RankingRowEqualityTest, ScreensThatDifferByTheNameAreNotEqual)
{
    EXPECT_FALSE((RankingRow{1, "Ana", 30}) == (RankingRow{1, "Léa", 30}));
}

TEST(RankingRowEqualityTest, ScreensThatDifferByTheScoreAreNotEqual)
{
    EXPECT_FALSE((RankingRow{1, "Ana", 30}) == (RankingRow{1, "Ana", 25}));
}

namespace
{
PodiumScreen ReferencePodium()
{
    return PodiumScreen{"Classement final", {RankingRow{1, "Ana", 30}, RankingRow{2, "Léa", 20}}};
}
} // namespace

TEST(PodiumScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    PodiumScreen other = ReferencePodium();
    other.title = "Podium";

    EXPECT_FALSE(ReferencePodium() == other);
}

TEST(PodiumScreenEqualityTest, ScreensThatDifferByTheRowsAreNotEqual)
{
    PodiumScreen other = ReferencePodium();
    other.rows[1].score = 25; // une seule ligne diffère, et d'un seul champ

    EXPECT_FALSE(ReferencePodium() == other);
}

namespace
{
DimmedScreen ReferenceDimmed()
{
    DimmedScreen dimmed;
    dimmed.text = "Texte";
    dimmed.zoneTexts = {"Paris", "Lyon"};
    dimmed.highlightedZone = 1;
    dimmed.podium = {RankingRow{1, "Ana", 30}};
    dimmed.title = "Capitale de la France ?";
    dimmed.answer = "Paris";
    dimmed.waiting = WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
    dimmed.gameIntro = GameIntroScreen{"Culture générale saison 1", "12 questions"};
    dimmed.ranking = RankingScreen{"Classement provisoire", {{1, "Alice", 50}}, RankingRow{5, "Emma", 10}};
    return dimmed;
}
} // namespace

// `answer` est prouvé dans `test_retaining_screen` (`DimmedScreenEqualityTest.ScreensThatDifferByTheAnswerAreNotEqual`) ; les autres champs (dont `timeUp`) le sont ici.
TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheTextAreNotEqual)
{
    DimmedScreen other = ReferenceDimmed();
    other.text = "Autre texte";

    EXPECT_FALSE(ReferenceDimmed() == other);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheZoneTextsAreNotEqual)
{
    DimmedScreen other = ReferenceDimmed();
    other.zoneTexts[1] = "Nice";

    EXPECT_FALSE(ReferenceDimmed() == other);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheHighlightedZoneAreNotEqual)
{
    DimmedScreen withoutZone = ReferenceDimmed();
    withoutZone.highlightedZone = std::nullopt;
    DimmedScreen otherZone = ReferenceDimmed();
    otherZone.highlightedZone = 0;

    EXPECT_FALSE(ReferenceDimmed() == withoutZone);
    EXPECT_FALSE(ReferenceDimmed() == otherZone);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByThePodiumAreNotEqual)
{
    DimmedScreen other = ReferenceDimmed();
    other.podium[0].name = "Léa";

    EXPECT_FALSE(ReferenceDimmed() == other);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    DimmedScreen other = ReferenceDimmed();
    other.title = "Capitale de l'Italie ?";

    EXPECT_FALSE(ReferenceDimmed() == other);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheTimeUpFlagAreNotEqual)
{
    DimmedScreen other = ReferenceDimmed();
    other.timeUp = true;

    EXPECT_FALSE(ReferenceDimmed() == other);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheWaitingContentAreNotEqual)
{
    DimmedScreen withoutWaiting = ReferenceDimmed();
    withoutWaiting.waiting = std::nullopt;
    DimmedScreen otherSymbol = ReferenceDimmed();
    otherSymbol.waiting->symbol = WaitingSymbol::Kind::Play;

    EXPECT_FALSE(ReferenceDimmed() == withoutWaiting);
    EXPECT_FALSE(ReferenceDimmed() == otherSymbol);
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheGameIntroAreNotEqual)
{
    DimmedScreen withoutGameIntro = ReferenceDimmed();
    withoutGameIntro.gameIntro = std::nullopt;
    DimmedScreen otherName = ReferenceDimmed();
    otherName.gameIntro->quizName = "Autre quiz";

    EXPECT_FALSE(ReferenceDimmed() == withoutGameIntro);
    EXPECT_FALSE(ReferenceDimmed() == otherName);
}

TEST(GameIntroScreenEqualityTest, ScreensThatDifferByTheQuizNameOrByTheQuestionCountLabelAreNotEqual)
{
    const GameIntroScreen reference{"Culture générale saison 1", "12 questions"};

    EXPECT_TRUE(reference == (GameIntroScreen{"Culture générale saison 1", "12 questions"}));
    EXPECT_FALSE(reference == (GameIntroScreen{"Autre quiz", "12 questions"}));
    EXPECT_FALSE(reference == (GameIntroScreen{"Culture générale saison 1", "10 questions"}));
}

TEST(DimmedScreenEqualityTest, ScreensThatDifferByTheRankingAreNotEqual)
{
    DimmedScreen withoutRanking = ReferenceDimmed();
    withoutRanking.ranking = std::nullopt;
    DimmedScreen otherRow = ReferenceDimmed();
    otherRow.ranking->rows[0].name = "Autre";

    EXPECT_FALSE(ReferenceDimmed() == withoutRanking);
    EXPECT_FALSE(ReferenceDimmed() == otherRow);
}

TEST(RankingScreenEqualityTest, ScreensThatDifferByTheTitleTheRowsOrTheRowOfTheBuzzerAreNotEqual)
{
    const RankingScreen reference{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}}, RankingRow{5, "Emma", 10}};

    EXPECT_TRUE(reference == (RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}}, RankingRow{5, "Emma", 10}}));
    EXPECT_FALSE(reference == (RankingScreen{"Autre", {{1, "Alice", 50}, {2, "Bob", 40}}, RankingRow{5, "Emma", 10}}));
    EXPECT_FALSE(reference == (RankingScreen{"Classement provisoire", {{1, "Alice", 50}}, RankingRow{5, "Emma", 10}}));
    EXPECT_FALSE(reference == (RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}}}));
    EXPECT_FALSE(reference == (RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}}, RankingRow{6, "Emma", 10}}));
}

TEST(TimeUpScreenEqualityTest, ScreensThatDifferByTheTextAreNotEqual)
{
    TimeUpScreen other{"Question 3"};
    other.text = "Perdu";

    EXPECT_FALSE(TimeUpScreen{"Question 3"} == other);
}

namespace
{
ConnectionLostScreen ReferenceConnectionLost()
{
    return ConnectionLostScreen{"Connexion perdue", "Tentative 1/3", 1, 3, ReferenceDimmed(), false};
}
} // namespace

TEST(ConnectionLostScreenEqualityTest, ScreensThatDifferByTheTitleAreNotEqual)
{
    ConnectionLostScreen other = ReferenceConnectionLost();
    other.title = "Liaison coupée";

    EXPECT_FALSE(ReferenceConnectionLost() == other);
}

TEST(ConnectionLostScreenEqualityTest, ScreensThatDifferByTheAttemptLabelAreNotEqual)
{
    ConnectionLostScreen other = ReferenceConnectionLost();
    other.attemptLabel = "Tentative 2/3";

    EXPECT_FALSE(ReferenceConnectionLost() == other);
}

TEST(ConnectionLostScreenEqualityTest, ScreensThatDifferByTheAttemptAreNotEqual)
{
    ConnectionLostScreen other = ReferenceConnectionLost();
    other.attempt = 2;

    EXPECT_FALSE(ReferenceConnectionLost() == other);
}

TEST(ConnectionLostScreenEqualityTest, ScreensThatDifferByTheAttemptCountAreNotEqual)
{
    ConnectionLostScreen other = ReferenceConnectionLost();
    other.attemptCount = 5;

    EXPECT_FALSE(ReferenceConnectionLost() == other);
}

TEST(ConnectionLostScreenEqualityTest, ScreensThatDifferByTheDimmedAreNotEqual)
{
    ConnectionLostScreen other = ReferenceConnectionLost();
    other.dimmed.title = "Capitale de l'Italie ?"; // un seul champ du `DimmedScreen` diffère

    EXPECT_FALSE(ReferenceConnectionLost() == other);
}

TEST(ConnectionLostScreenEqualityTest, ScreensThatDifferByTheBannerOnlyAreNotEqual)
{
    ConnectionLostScreen other = ReferenceConnectionLost();
    other.bannerOnly = true;

    EXPECT_FALSE(ReferenceConnectionLost() == other);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
