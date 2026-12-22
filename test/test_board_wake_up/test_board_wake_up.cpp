#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "BoardController.h"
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

// Une puce du bus qui répond à partir de l'instant donné, sur l'horloge du test (0 : dès la mise sous tension). Lue encore après une minute simulée,
// elle lève une exception : une attente sans fin fait échouer le test au lieu de le bloquer.
class FakeI2cDevice : public I2cDevice
{
public:
    explicit FakeI2cDevice(FakeClock &clock) : clock(clock) {}

    unsigned long answersFrom = 0;

    bool Answers() override
    {
        if (clock.NowMilliseconds() > 60000)
            throw std::runtime_error("the board is still read after one minute");
        return clock.NowMilliseconds() >= answersFrom;
    }

private:
    FakeClock &clock;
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

// Décision #249 : l'attente dure 5 s au plus, tout juste ; au-delà le démarrage continue sans la carte.
TEST_F(BoardWakeUpTest, ASilentBoardIsGivenUpAfterFiveSeconds)
{
    controllerDevice.answersFrom = Never;
    touchDevice.answersFrom = Never;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_FALSE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 5000u);
}

// Un envoi qui franchit la fin du délai (bus bloqué) ne fait plus rien attendre : aucune durée négative, qui déborderait en semaines.
TEST_F(BoardWakeUpTest, ACommandThatEndsAfterTheTimeoutAddsNoWait)
{
    controllerDevice.answersFrom = Never;
    controller.sendMilliseconds = 5001;

    const BoardReadiness readiness = boardWakeUp.WaitUntilReady();

    EXPECT_FALSE(readiness.IsReady());
    EXPECT_EQ(readiness.elapsedMilliseconds, 5001u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
