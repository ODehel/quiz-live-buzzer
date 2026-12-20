#include <gtest/gtest.h>

#include <optional>
#include "../mocks/ConfigurationFakes.h"
#include "BluetoothIdentity.h"

TEST(BluetoothIdentityTest, WithoutASavedConfigurationTheAccountIsNull)
{
    EXPECT_EQ(BluetoothIdentity(std::nullopt), R"({"account":null})");
}

TEST(BluetoothIdentityTest, WithAValidSavedAccountGivesItsName)
{
    EXPECT_EQ(BluetoothIdentity(ValidConfiguration()), R"({"account":"quiz_buzzer_01"})");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
