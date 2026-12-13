#include <gtest/gtest.h>
#include <vector>
#include "TouchZoneReader.h"
#include "ButtonInput.h"

TEST(TouchZoneReaderTest, PointInsideZoneDeducesItsButton)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({50, 50}), ButtonInput::A);
}

TEST(TouchZoneReaderTest, PointOutsideZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({200, 200}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointRightOfZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({150, 50}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointLeftOfZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({-2, 50}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointBelowOfZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({50, 250}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointAboveOfZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({50, -2}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, NoContactPointDeducesUnknown)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton(TouchPoint::NoContact()), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointOnLeftEdgeOfZoneDeducesItsButton)
{
    std::vector<TouchZone> zones{{10, 20, 110, 120, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({10, 70}), ButtonInput::A);
}

TEST(TouchZoneReaderTest, PointOnRightEdgeOfZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{10, 20, 110, 120, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({110, 70}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointJustInsideRightEdgeOfZoneDeducesItsButton)
{
    std::vector<TouchZone> zones{{10, 20, 110, 120, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({109, 70}), ButtonInput::A);
}

TEST(TouchZoneReaderTest, PointOnTopEdgeOfZoneDeducesItsButton)
{
    std::vector<TouchZone> zones{{10, 20, 110, 120, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({60, 20}), ButtonInput::A);
}

TEST(TouchZoneReaderTest, PointOnBottomEdgeOfZoneDeducesUnknown)
{
    std::vector<TouchZone> zones{{10, 20, 110, 120, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({60, 120}), ButtonInput::Unknown);
}

TEST(TouchZoneReaderTest, PointJustInsideBottomEdgeOfZoneDeducesItsButton)
{
    std::vector<TouchZone> zones{{10, 20, 110, 120, ButtonInput::A}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({60, 119}), ButtonInput::A);
}

TEST(TouchZoneReaderTest, PointOnTheEdgeSharedByTwoSideBySideZonesDeducesTheRightOne)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}, {100, 0, 200, 100, ButtonInput::B}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({100, 50}), ButtonInput::B);
}

TEST(TouchZoneReaderTest, PointOnTheEdgeSharedByTwoStackedZonesDeducesTheLowerOne)
{
    std::vector<TouchZone> zones{{0, 0, 100, 100, ButtonInput::A}, {0, 100, 100, 200, ButtonInput::C}};
    TouchZoneReader reader{zones};

    EXPECT_EQ(reader.DeduceButton({50, 100}), ButtonInput::C);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}