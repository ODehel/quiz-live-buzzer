#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ScreenLocalFeedback.h"
#include "../mocks/ScreenMocks.h"

using ChosenLetterCase = std::pair<char, size_t>;

class AcknowledgeAnswerTest : public ::testing::TestWithParam<ChosenLetterCase>
{
};

TEST_P(AcknowledgeAnswerTest, AcknowledgeAnswerHighlightsTheChosenZoneWithoutText)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    visibleTopBar.Set(TopBar::ForPlayer("Camille"));
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("Camille"), ScreenModel{MarkedZonesScreen{"", {}, GetParam().second, std::nullopt, "", true}})).Times(1);

    screenLocalFeedback.AcknowledgeAnswer(GetParam().first);
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    AcknowledgeAnswerTest,
    ::testing::Values(ChosenLetterCase{'A', 0}, ChosenLetterCase{'B', 1}, ChosenLetterCase{'C', 2}, ChosenLetterCase{'D', 3}));

TEST(ScreenLocalFeedbackTest, AcknowledgeAnswerWithAnUnknownLetterLeavesTheScreenUnchanged)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    screenLocalFeedback.AcknowledgeAnswer('Z');
}

TEST(ScreenLocalFeedbackTest, AcknowledgeBuzzShowsBuzzEnvoyeOnScreen)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    visibleTopBar.Set(TopBar::ForPlayer("Camille"));
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("Camille"), ScreenModel{BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}})).Times(1);

    screenLocalFeedback.AcknowledgeBuzz();
}

TEST(ScreenLocalFeedbackTest, AcknowledgeBuzzRecordsThatTheBuzzerBuzzed)
{
    testing::NiceMock<MockScreen> mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    screenLocalFeedback.AcknowledgeBuzz();

    EXPECT_TRUE(buzzedState.HasBuzzed());
}

TEST(ScreenLocalFeedbackTest, AcknowledgeAnswerDoesNotRecordABuzz)
{
    testing::NiceMock<MockScreen> mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    screenLocalFeedback.AcknowledgeAnswer('C');

    EXPECT_FALSE(buzzedState.HasBuzzed());
}

TEST(ScreenLocalFeedbackTest, AcknowledgeBuzzKeepsTheCutLinkOfTheVisibleTopBar)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    visibleTopBar.Set(TopBar::ForPlayer("Camille").WithLinkCut());
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("Camille").WithLinkCut(), ScreenModel{BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}})).Times(1);

    screenLocalFeedback.AcknowledgeBuzz();
}

TEST(ScreenLocalFeedbackTest, TheTopBarBeforeAnyAuthSuccessIsTheInitTopBar)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}})).Times(1);

    screenLocalFeedback.AcknowledgeBuzz();
}

TEST(ScreenLocalFeedbackTest, ATopBarChangedAfterConstructionIsTheOneShownByTheNextFeedback)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};
    visibleTopBar.Set(TopBar::ForPlayer("Camille"));

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("Camille"), ScreenModel{MarkedZonesScreen{"", {}, 0, std::nullopt, "", true}})).Times(1);

    screenLocalFeedback.AcknowledgeAnswer('A');
}

TEST(ScreenLocalFeedbackTest, RestoreScreenBeforePressShowsTheQuestionZonesAgainAfterAnAnswerPress)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    visibleTopBar.Set(TopBar::ForPlayer("Camille"));
    const ScreenModel zones = ZonesScreen{{"un", "deux", "trois", "quatre"}};
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};
    lastScreen.Set(zones);

    screenLocalFeedback.AcknowledgeAnswer('C');
    lastScreen.Set(MarkedZonesScreen{"", {"un", "deux", "trois", "quatre"}, 2});

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("Camille"), zones)).Times(1);

    screenLocalFeedback.RestoreScreenBeforePress();
}

TEST(ScreenLocalFeedbackTest, RestoreScreenBeforePressShowsTheOpenQuestionAgainAfterABuzzPress)
{
    MockScreen mockScreen;
    VisibleTopBar visibleTopBar;
    visibleTopBar.Set(TopBar::ForPlayer("Camille"));
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};
    lastScreen.Set(TextScreen{"Quel est le plus long fleuve ?"});

    screenLocalFeedback.AcknowledgeBuzz();
    lastScreen.Set(BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"});

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("Camille"), ScreenModel{TextScreen{"Quel est le plus long fleuve ?"}})).Times(1);

    screenLocalFeedback.RestoreScreenBeforePress();
}

TEST(ScreenLocalFeedbackTest, RestoreScreenBeforePressForgetsTheBuzzThatWasNotSent)
{
    testing::NiceMock<MockScreen> mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    screenLocalFeedback.AcknowledgeBuzz();
    screenLocalFeedback.RestoreScreenBeforePress();

    EXPECT_FALSE(buzzedState.HasBuzzed());
}

TEST(ScreenLocalFeedbackTest, RestoreScreenBeforePressKeepsAnEarlierBuzzThatWasSent)
{
    testing::NiceMock<MockScreen> mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    screenLocalFeedback.AcknowledgeBuzz();
    screenLocalFeedback.AcknowledgeBuzz();
    screenLocalFeedback.RestoreScreenBeforePress();

    EXPECT_TRUE(buzzedState.HasBuzzed());
}

TEST(ScreenLocalFeedbackTest, RestoreScreenBeforePressAfterAnAnswerKeepsTheBuzzThatWasSent)
{
    testing::NiceMock<MockScreen> mockScreen;
    VisibleTopBar visibleTopBar;
    FakeLastScreen lastScreen;
    BuzzedState buzzedState;
    ScreenLocalFeedback screenLocalFeedback{mockScreen, visibleTopBar, lastScreen, buzzedState};

    screenLocalFeedback.AcknowledgeBuzz();
    screenLocalFeedback.AcknowledgeAnswer('C');
    screenLocalFeedback.RestoreScreenBeforePress();

    EXPECT_TRUE(buzzedState.HasBuzzed());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
