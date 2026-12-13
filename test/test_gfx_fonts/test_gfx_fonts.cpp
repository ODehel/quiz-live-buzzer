#include <gtest/gtest.h>
#include "GfxFonts.h"
#include "../mocks/RealFonts.h"

// L'indice nommé désigne Oswald 30 px parmi les trois polices de `GfxScreen` : même interligne et mêmes largeurs que la police seule, et plus petite que les deux autres.
TEST(GfxFontsTest, TheNamedIndexIsOswald30InTheThreeFontsOfGfxScreen)
{
    const ProportionalTextMeasurer three = RealFonts::Three();
    const ProportionalTextMeasurer alone({RealFonts::Oswald30()});
    const std::string sample = "Question 3 : À toi ! Buzz’O’Live a buzzé";

    EXPECT_EQ(three.LineHeight(GfxFonts::Oswald30), alone.LineHeight(0));
    EXPECT_EQ(three.Width(sample, GfxFonts::Oswald30), alone.Width(sample, 0));
}

TEST(GfxFontsTest, TheNamedIndexIsNotOneOfTheTwoLargerFonts)
{
    const ProportionalTextMeasurer three = RealFonts::Three();
    const std::string sample = "Question 3 : À toi ! Buzz’O’Live a buzzé";

    EXPECT_LT(three.Width(sample, GfxFonts::Oswald30), three.Width(sample, 1));
    EXPECT_LT(three.Width(sample, 1), three.Width(sample, 0));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
