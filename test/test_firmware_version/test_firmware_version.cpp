#include <gtest/gtest.h>

#include <regex>
#include <string>
#include "FirmwareVersion.h"

TEST(FirmwareVersion, IsASemanticVersion)
{
    EXPECT_TRUE(std::regex_match(FirmwareVersion, std::regex(R"((0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(-[0-9A-Za-z.-]+)?)")));
}

TEST(FirmwareVersion, StartupLineNamesTheVersion)
{
    EXPECT_EQ(std::string("Firmware version ") + FirmwareVersion + ".", FirmwareVersionMessage());
}
