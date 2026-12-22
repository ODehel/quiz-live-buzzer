#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "BoardController.h"
#include "BoardReadinessMessage.h"
#include "BoardWakeUp.h"
#include "I2cDevice.h"
#include "TouchInterruptLine.h"

namespace
{
using Events = std::vector<std::string>;

// Ce que l'attente a fait à la carte, daté sur l'horloge du test : l'ordre et les durées de la séquence d'Elecrow en font partie.
class Journal
{
public:
    explicit Journal(FakeClock &clock) : clock(clock) {}

    Events events;

    void Add(const std::string &event)
    {
        events.push_back(std::to_string(clock.NowMilliseconds()) + " ms: " + event);
    }

private:
    FakeClock &clock;
};

class JournalingBoardController : public BoardController
{
public:
    JournalingBoardController(Journal &journal, FakeClock &clock) : journal(journal), clock(clock) {}

    unsigned long sendMilliseconds = 0; // la durée d'un envoi : `Wire` attend 50 ms un bus bloqué

    bool Send(uint8_t command) override
    {
        journal.Add("command " + std::to_string(command));
        clock.Advance(sendMilliseconds);
        return false;
    }

private:
    Journal &journal;
    FakeClock &clock;
};

class JournalingTouchInterruptLine : public TouchInterruptLine
{
public:
    explicit JournalingTouchInterruptLine(Journal &journal) : journal(journal) {}

    void HoldLow() override
    {
        journal.Add("line low");
    }

    void Release() override
    {
        journal.Add("line released");
    }

private:
    Journal &journal;
};

constexpr unsigned long Never = std::numeric_limits<unsigned long>::max();

// Une puce du bus qui répond à partir de l'instant donné, sur l'horloge du test (0 : dès la mise sous tension). Lue plus de mille fois,
// elle lève une exception : une attente sans fin fait échouer le test au lieu de le bloquer.
class FakeI2cDevice : public I2cDevice
{
public:
    explicit FakeI2cDevice(FakeClock &clock) : clock(clock) {}

    unsigned long answersFrom = 0;

    bool Answers() override
    {
        if (++reads > 1000)
            throw std::runtime_error("the board is read without end");
        return clock.NowMilliseconds() >= answersFrom;
    }

private:
    FakeClock &clock;
    int reads = 0;
};

class BoardWakeUpTest : public ::testing::Test
{
protected:
    FakeClock clock;
    FakeI2cDevice controllerDevice{clock};
    FakeI2cDevice touchDevice{clock};
    Journal journal{clock};
    JournalingBoardController controller{journal, clock};
    JournalingTouchInterruptLine touchInterruptLine{journal};
    ClockAdvancingSleeper sleeper{clock};
    BoardWakeUp boardWakeUp{controllerDevice, touchDevice, controller, touchInterruptLine, clock, sleeper};
};
}

// Décision #249 : le contrôleur (0x30) et le tactile (0x5D) répondent dès la première lecture, le démarrage n'attend pas.
TEST_F(BoardWakeUpTest, ABoardThatAnswersAtOnceIsReadyWithoutWaiting)
{
    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_TRUE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 0u);
    EXPECT_EQ(journal.events, Events{});
}

// Décision #249, séquence d'Elecrow (V1.2 et V1.3, lesson-03 `BigInch_LVGL.ino`, commit 4c0866ff) quand une puce manque : commande 250 au contrôleur,
// ligne INT du tactile tenue basse 120 ms puis relâchée, 100 ms de pause, nouvelle lecture.
TEST_F(BoardWakeUpTest, ASilentBoardIsWokenUpThenReadAgain)
{
    controllerDevice.answersFrom = 220;
    touchDevice.answersFrom = 220;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_TRUE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 220u);
    EXPECT_EQ(journal.events, (Events{"0 ms: command 250", "0 ms: line low", "120 ms: line released"}));
}

// La séquence entière est rejouée à chaque tour, et une seule puce muette suffit à la lancer : ici le tactile, que la commande 250 réveille.
TEST_F(BoardWakeUpTest, TheWholeSequenceIsReplayedWhileTheTouchAloneIsSilent)
{
    touchDevice.answersFrom = 440;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_TRUE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 440u);
    EXPECT_EQ(journal.events, (Events{"0 ms: command 250", "0 ms: line low", "120 ms: line released",
                                      "220 ms: command 250", "220 ms: line low", "340 ms: line released"}));
}

// Décision #249 : l'attente dure 5 s au plus, tout juste ; au-delà le démarrage continue sans la carte.
TEST_F(BoardWakeUpTest, ASilentBoardIsGivenUpAfterFiveSeconds)
{
    controllerDevice.answersFrom = Never;
    touchDevice.answersFrom = Never;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_FALSE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 5000u);
}

// Un envoi qui franchit la fin du délai (bus bloqué) ne fait plus rien attendre : ni la ligne basse, ni la pause.
TEST_F(BoardWakeUpTest, ACommandThatEndsAfterTheTimeoutAddsNoWait)
{
    controllerDevice.answersFrom = Never;
    controller.sendMilliseconds = 5001;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_FALSE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 5001u);
}

// Les deux côtés de la borne : la dernière lecture tombe à 5 000 ms, une puce qui répond à cet instant compte, une milliseconde plus tard non.
TEST_F(BoardWakeUpTest, ABoardThatAnswersRightAtTheTimeoutIsReady)
{
    controllerDevice.answersFrom = 5000;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_TRUE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 5000u);
}

TEST_F(BoardWakeUpTest, ABoardThatAnswersJustAfterTheTimeoutIsNotReady)
{
    controllerDevice.answersFrom = 5001;

    EXPECT_FALSE(boardWakeUp.WaitUntilReady().IsReady());
}

// Il faut les deux puces : celle qui manque est nommée.
TEST_F(BoardWakeUpTest, ASilentTouchAloneKeepsTheBoardFromBeingReady)
{
    touchDevice.answersFrom = Never;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_FALSE(readiness.IsReady());
    EXPECT_TRUE(readiness.controllerAnswers);
    EXPECT_FALSE(readiness.touchAnswers);
}

TEST_F(BoardWakeUpTest, ASilentControllerAloneKeepsTheBoardFromBeingReady)
{
    controllerDevice.answersFrom = Never;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_FALSE(readiness.IsReady());
    EXPECT_FALSE(readiness.controllerAnswers);
    EXPECT_TRUE(readiness.touchAnswers);
}

// La ligne INT n'est jamais laissée basse : le GT911 doit pouvoir la reprendre, même après l'abandon.
TEST_F(BoardWakeUpTest, TheTouchLineIsReleasedWhenTheBoardIsGivenUp)
{
    touchDevice.answersFrom = Never;

    boardWakeUp.WaitUntilReady();

    ASSERT_FALSE(journal.events.empty());
    EXPECT_EQ(journal.events.back(), "4960 ms: line released");
}

// Le compteur de `millis()` peut déborder pendant l'attente : la durée est une différence.
TEST_F(BoardWakeUpTest, TheTimeoutSurvivesTheOverflowOfTheClock)
{
    clock.SetNow(std::numeric_limits<unsigned long>::max() - 99);
    controllerDevice.answersFrom = Never;

    EXPECT_EQ(boardWakeUp.WaitUntilReady().elapsedMilliseconds, 5000u);
}

// Décision #249 : une ligne sur le port série au démarrage, lue telle quelle par le smoke test.
TEST(BoardReadinessMessageTest, AReadyBoardTellsHowLongItTook)
{
    EXPECT_EQ(BoardReadinessMessage({true, true, 440}), "Board ready after 440 ms.");
}

// Le délai écrit est la constante, même si un bus bloqué a retardé la dernière lecture.
TEST(BoardReadinessMessageTest, ABoardGivenUpNamesTheMissingChips)
{
    EXPECT_EQ(BoardReadinessMessage({false, false, 5000}), "Board not ready after 5000 ms: controller missing, touch missing.");
    EXPECT_EQ(BoardReadinessMessage({true, false, 5000}), "Board not ready after 5000 ms: controller ok, touch missing.");
    EXPECT_EQ(BoardReadinessMessage({false, true, 5130}), "Board not ready after 5000 ms: controller missing, touch ok.");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
