#include <gtest/gtest.h>

#include <optional>
#include "../mocks/ConfigurationFakes.h"
#include "BluetoothIdentity.h"

TEST(BluetoothIdentityTest, WithoutASavedConfigurationTheAccountIsNull)
{
    EXPECT_EQ(BluetoothIdentity(std::nullopt), R"({"account":null})");
}
