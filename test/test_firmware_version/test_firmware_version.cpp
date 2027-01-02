#include <gtest/gtest.h>

#include <regex>
#include <string>
#include "FirmwareVersion.h"

namespace
{
const std::string SemVerPattern = R"((0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(-[0-9A-Za-z.-]+)?)";
const std::regex SemVer(SemVerPattern);
}

TEST(FirmwareVersion, IsASemanticVersion)
{
    EXPECT_TRUE(std::regex_match(FirmwareVersion, SemVer));
}

// Le format n'est vert que s'il refuse ce qui n'est pas SemVer : sans ces cas, une regex qui accepte tout passerait. Un cas par valeur, pour qu'un échec soit isolé.
class NotSemVer : public testing::TestWithParam<const char *>
{
};

TEST_P(NotSemVer, IsRefused)
{
    EXPECT_FALSE(std::regex_match(GetParam(), SemVer));
}

INSTANTIATE_TEST_SUITE_P(FirmwareVersion, NotSemVer, testing::Values("", "1", "1.2", "1.2.3.4", "01.2.3", "v1.2.3", "1.2.x"));

// La forme complète est fixée, pas recopiée : libellé, une espace, la version, un point final (la version change à chaque release).
TEST(FirmwareVersion, StartupLineIsTheLabelThenTheVersionThenAFullStop)
{
    const std::string line = FirmwareVersionMessage();

    EXPECT_TRUE(std::regex_match(line, std::regex("Firmware version " + SemVerPattern + R"(\.)"))) << line;
    EXPECT_NE(std::string::npos, line.find(std::string(" ") + FirmwareVersion + "."));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
