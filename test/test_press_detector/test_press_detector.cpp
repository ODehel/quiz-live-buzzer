#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <vector>
#include <climits>
#include "../mocks/MockGpioPinReader.h"
#include "ButtonInput.h"
#include "PhysicalButtonReader.h"
#include "DebouncedButtonReader.h"
#include "../mocks/LoginFakes.h"
#include "ButtonPressDetector.h"
#include "TouchPoint.h"
#include "TouchPointReader.h"
#include "TouchZoneReader.h"
#include "TouchButtonReader.h"

class MockButtonPressTranslator : public ButtonPressTranslator
{
public:
    MOCK_METHOD(void, TranslateButtonPress, (ButtonInput), (override));
};

class MockTouchPointReader : public TouchPointReader
{
public:
    MOCK_METHOD(TouchPoint, Read, (), (override));
};

TEST(ButtonPressDetectorTest, PressedButtonTriggersAnswerOnce)
{
    MockButtonPressTranslator mockButtonPressTranslator;
    MockGpioPinReader mockGpioPinBuzzReader;
    PhysicalButtonReader physicalButtonReader{mockGpioPinBuzzReader};
    ButtonPressDetector buttonPressDetector{physicalButtonReader, mockButtonPressTranslator};

    EXPECT_CALL(mockGpioPinBuzzReader, Read()).WillRepeatedly(testing::Return(true));
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
}

TEST(ButtonPressDetectorTest, PressedThenReleasedDoesNotTriggerOnRelease)
{
    MockButtonPressTranslator mockButtonPressTranslator;
    MockGpioPinReader mockGpioPinBuzzReader;
    PhysicalButtonReader physicalButtonReader{mockGpioPinBuzzReader};
    ButtonPressDetector buttonPressDetector{physicalButtonReader, mockButtonPressTranslator};

    EXPECT_CALL(mockGpioPinBuzzReader, Read())
        .WillOnce(testing::Return(true))
        .WillOnce(testing::Return(false));
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Unknown)).Times(0);

    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
}

TEST(ButtonPressDetectorTest, ReleasedThenPressedAgainTriggersAnswerTwice)
{
    MockButtonPressTranslator mockButtonPressTranslator;
    MockGpioPinReader mockGpioPinBuzzReader;
    PhysicalButtonReader physicalButtonReader{mockGpioPinBuzzReader};
    ButtonPressDetector buttonPressDetector{physicalButtonReader, mockButtonPressTranslator};

    EXPECT_CALL(mockGpioPinBuzzReader, Read())
        .WillOnce(testing::Return(true))
        .WillOnce(testing::Return(false))
        .WillOnce(testing::Return(true));
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Buzz)).Times(2);
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Unknown)).Times(0);

    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
}

TEST(ButtonPressDetectorTest, HeldTouchTriggersAnswerOnce)
{
    MockButtonPressTranslator mockButtonPressTranslator;
    MockTouchPointReader mockTouchPointReader;
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}, {101, 0, 200, 100, ButtonInput::B}};
    TouchZoneReader touchZoneReader{zones};
    TouchButtonReader touchButtonReader{mockTouchPointReader, touchZoneReader};
    ButtonPressDetector buttonPressDetector{touchButtonReader, mockButtonPressTranslator};

    EXPECT_CALL(mockTouchPointReader, Read()).WillRepeatedly(testing::Return(TouchPoint{50, 50}));
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::A)).Times(1);

    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
}

TEST(ButtonPressDetectorTest, FingerSlidingFromZoneAToZoneBTriggersTwoPresses)
{
    MockButtonPressTranslator mockButtonPressTranslator;
    MockTouchPointReader mockTouchPointReader;
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}, {101, 0, 200, 100, ButtonInput::B}};
    TouchZoneReader touchZoneReader{zones};
    TouchButtonReader touchButtonReader{mockTouchPointReader, touchZoneReader};
    ButtonPressDetector buttonPressDetector{touchButtonReader, mockButtonPressTranslator};

    EXPECT_CALL(mockTouchPointReader, Read())
        .WillOnce(testing::Return(TouchPoint{50, 50}))
        .WillOnce(testing::Return(TouchPoint{150, 50}));
    {
        testing::InSequence inOrder;
        EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::A)).Times(1);
        EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::B)).Times(1);
    }

    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
}

TEST(ButtonPressDetectorTest, FingerLeavingZoneAForNoZoneAndComingBackTriggersTwoPresses)
{
    MockButtonPressTranslator mockButtonPressTranslator;
    MockTouchPointReader mockTouchPointReader;
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}, {101, 0, 200, 100, ButtonInput::B}};
    TouchZoneReader touchZoneReader{zones};
    TouchButtonReader touchButtonReader{mockTouchPointReader, touchZoneReader};
    ButtonPressDetector buttonPressDetector{touchButtonReader, mockButtonPressTranslator};

    EXPECT_CALL(mockTouchPointReader, Read())
        .WillOnce(testing::Return(TouchPoint{50, 50}))
        .WillOnce(testing::Return(TouchPoint{300, 300}))
        .WillOnce(testing::Return(TouchPoint{50, 50}));
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::A)).Times(2);
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::B)).Times(0);
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Unknown)).Times(0);

    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
    buttonPressDetector.Poll();
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

// US-FW-001 CA-9 : anti-rebond du bouton rouge, horloge factice.
class DebouncedButtonFixture : public testing::Test
{
protected:
    MockButtonPressTranslator translator;
    MockGpioPinReader pin;
    PhysicalButtonReader physicalReader{pin};
    FakeClock clock;
    DebouncedButtonReader debouncedReader{physicalReader, clock};
    ButtonPressDetector detector{debouncedReader, translator};

    // Une lecture de la broche à l'instant donné, puis un tour du détecteur.
    void PollAt(unsigned long milliseconds, bool pressed)
    {
        clock.SetNow(milliseconds);
        EXPECT_CALL(pin, Read()).WillOnce(testing::Return(pressed)).RetiresOnSaturation();
        detector.Poll();
    }
};

TEST_F(DebouncedButtonFixture, PressIsTakenImmediatelyAndItsBouncesAreIgnored)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    PollAt(1000, true);
    PollAt(1005, false);
    PollAt(1010, true);
    PollAt(1015, false);
    PollAt(1029, true);
}

TEST_F(DebouncedButtonFixture, BouncesOnReleaseAddNoPress)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    PollAt(1000, true);
    PollAt(1100, false);
    PollAt(1105, true);
    PollAt(1110, false);
    PollAt(1115, true);
    PollAt(1200, false);
}

TEST_F(DebouncedButtonFixture, HeldPressCountsOnceWhateverTheWindow)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    PollAt(1000, true);
    PollAt(1030, true);
    PollAt(5000, true);
}

TEST_F(DebouncedButtonFixture, NewPressAfterTheWindowCountsAgain)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(2);

    PollAt(1000, true);
    PollAt(1100, false);
    PollAt(1130, true);
}

TEST_F(DebouncedButtonFixture, ChangeOneMillisecondBeforeTheWindowEndsIsRefused)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    PollAt(1000, true);
    PollAt(1100, false);
    PollAt(1129, true);
}

TEST_F(DebouncedButtonFixture, PressStillHeldWhenTheWindowEndsIsCountedAtItsEnd)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(2);

    PollAt(1000, true);
    PollAt(1100, false);
    PollAt(1110, true);
    PollAt(1120, true);
    PollAt(1130, true);
}

TEST_F(DebouncedButtonFixture, BounceJustBeforeClockOverflowIsIgnored)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    PollAt(ULONG_MAX - 10, true);
    PollAt(ULONG_MAX - 5, false);
    PollAt(ULONG_MAX - 2, true);
}

TEST_F(DebouncedButtonFixture, WindowIsMeasuredAcrossClockOverflow)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(2);

    PollAt(ULONG_MAX - 10, true);
    PollAt(ULONG_MAX - 5, false);
    PollAt(10, false);
    PollAt(25, false);
    PollAt(70, true);
}

TEST_F(DebouncedButtonFixture, FirstPressRightAfterPowerOnIsTakenWithoutWaiting)
{
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);

    PollAt(5, true);
}

TEST(TouchPressDetectorTest, TouchIsNotDebounced)
{
    MockButtonPressTranslator translator;
    MockTouchPointReader touchPointReader;
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader touchZoneReader{zones};
    TouchButtonReader touchButtonReader{touchPointReader, touchZoneReader};
    ButtonPressDetector detector{touchButtonReader, translator};

    EXPECT_CALL(touchPointReader, Read())
        .WillOnce(testing::Return(TouchPoint{10, 10}))
        .WillOnce(testing::Return(TouchPoint::NoContact()))
        .WillOnce(testing::Return(TouchPoint{10, 10}));
    EXPECT_CALL(translator, TranslateButtonPress(ButtonInput::A)).Times(2);

    detector.Poll();
    detector.Poll();
    detector.Poll();
}
