#include <gtest/gtest.h>

#include <regex>
#include <string>
#include "FirmwareVersion.h"

namespace
{
const std::regex SemVer(R"((0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(-[0-9A-Za-z.-]+)?)");
}

TEST(FirmwareVersion, IsASemanticVersion)
{
    EXPECT_TRUE(std::regex_match(FirmwareVersion, SemVer));
}

// Le format n'est vert que s'il refuse ce qui n'est pas SemVer : sans ces cas, une regex qui accepte tout passerait.
TEST(FirmwareVersion, SemanticVersionFormatRefusesWhatIsNot)
{
    for (const char *notSemVer : {"", "1", "1.2", "1.2.3.4", "01.2.3", "v1.2.3", "1.2.x"})
        EXPECT_FALSE(std::regex_match(notSemVer, SemVer)) << notSemVer;
}

// La forme complète est fixée, pas recopiée : libellé, une espace, la version, un point final (la version change à chaque release).
TEST(FirmwareVersion, StartupLineIsTheLabelThenTheVersionThenAFullStop)
{
    const std::string line = FirmwareVersionMessage();

    EXPECT_TRUE(std::regex_match(line, std::regex(R"(Firmware version (\d+\.\d+\.\d+(-[0-9A-Za-z.-]+)?)\.)"))) << line;
    EXPECT_NE(std::string::npos, line.find(std::string(" ") + FirmwareVersion + "."));
}
